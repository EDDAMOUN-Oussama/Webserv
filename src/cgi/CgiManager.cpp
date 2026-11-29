#include "cgi/CgiManager.hpp"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

bool CgiManager::setNonBlocking(int fd)
{
    // Pipes created by pipe() start in blocking mode; no flag query is needed.
    // The macOS Subject permits F_SETFL and O_NONBLOCK.
    return (fcntl(fd, F_SETFL, O_NONBLOCK) >= 0);
}

void CgiManager::closeFd(int &fd)
{
    if (fd >= 0)
    {
        close(fd);
        fd = -1;
    }
}

void CgiManager::closePipes(int input[2], int output[2])
{
    closeFd(input[0]);
    closeFd(input[1]);
    closeFd(output[0]);
    closeFd(output[1]);
}

bool CgiManager::validateTask(const CgiTask &task, std::string &error)
{
    if (task.interpreter.empty() || task.scriptPath.empty() ||
        task.interpreter[0] != '/' || task.scriptPath[0] != '/' ||
        task.interpreter.find('\0') != std::string::npos ||
        task.scriptPath.find('\0') != std::string::npos ||
        task.workingDirectory.find('\0') != std::string::npos)
    {
        error = "CGI requires absolute interpreter/script paths without NUL";
        return (false);
    }
    for (std::size_t i = 0; i < task.environment.size(); ++i)
    {
        const std::string &entry = task.environment[i];
        const std::size_t equal = entry.find('=');
        if (equal == std::string::npos || equal == 0 ||
            entry.find('\0') != std::string::npos)
        {
            error = "CGI environment must contain valid KEY=VALUE entries";
            return (false);
        }
    }
    return (true);
}

bool CgiManager::createPipes(int input[2], int output[2], std::string &error)
{
    if (pipe(input) < 0)
    {
        error = std::string("pipe(stdin): ") + std::strerror(errno);
        return (false);
    }
    if (pipe(output) < 0)
    {
        const int saved = errno;
        closePipes(input, output);
        error = std::string("pipe(stdout): ") + std::strerror(saved);
        return (false);
    }
    return (true);
}

bool CgiManager::preparePipes(int input[2], int output[2], std::string &error)
{
    // Both parent pipe descriptors are explicitly closed in the child before
    // execve(), so marking them FD_CLOEXEC is unnecessary.
    if (setNonBlocking(input[1]) && setNonBlocking(output[0]))
        return (true);

    const int saved = errno;
    closePipes(input, output);
    error = std::string("fcntl(CGI pipes): ") + std::strerror(saved);
    return (false);
}

int CgiManager::duplicateAboveStdio(int fd)
{
    // dup() is Subject-allowed and avoids restricted fcntl commands.
    // Keep temporary low
    // descriptors open until dup() returns >= 3.
    int held[4] = {-1, -1, -1, -1};
    int count = 0;
    int result = -1;

    while (count < 4)
    {
        const int copy = dup(fd);
        if (copy < 0)
            break;
        held[count++] = copy;
        if (copy >= 3)
        {
            result = copy;
            break;
        }
    }
    for (int i = 0; i < count; ++i)
        if (held[i] != result)
            close(held[i]);
    return (result);
}

void CgiManager::executeChild(const CgiTask &task, int input[2], int output[2],
                              char *const argv[], char *const envp[])
{
    close(input[1]);
    close(output[0]);

    const int childIn = duplicateAboveStdio(input[0]);
    const int childOut = duplicateAboveStdio(output[1]);
    if (childIn < 0 || childOut < 0)
        std::exit(126);

    close(input[0]);
    close(output[1]);

    if (dup2(childIn, STDIN_FILENO) < 0 ||
        dup2(childOut, STDOUT_FILENO) < 0)
        std::exit(126);

    close(childIn);
    close(childOut);

    if (!task.workingDirectory.empty() &&
        chdir(task.workingDirectory.c_str()) < 0)
        std::exit(126);

    signal(SIGPIPE, SIG_DFL);
    execve(task.interpreter.c_str(), argv, envp);
    std::exit(127);
}

bool CgiManager::spawn(const CgiTask &task, CgiProcess &process,
                       std::string &error)
{
    error.clear();
    if (process.pid > 0 || process.stdinFd >= 0 || process.stdoutFd >= 0)
    {
        error = "CGI process already active";
        return (false);
    }
    if (!validateTask(task, error))
        return (false);

    std::vector<char *> environment;
    for (std::size_t i = 0; i < task.environment.size(); ++i)
        environment.push_back(const_cast<char *>(task.environment[i].c_str()));
    environment.push_back(NULL);

    char *argv[3];
    argv[0] = const_cast<char *>(task.interpreter.c_str());
    argv[1] = const_cast<char *>(task.scriptPath.c_str());
    argv[2] = NULL;

    int input[2] = {-1, -1};
    int output[2] = {-1, -1};
    if (!createPipes(input, output, error) ||
        !preparePipes(input, output, error))
        return (false);

    const pid_t pid = fork();
    if (pid < 0)
    {
        const int saved = errno;
        closePipes(input, output);
        error = std::string("fork: ") + std::strerror(saved);
        return (false);
    }
    if (pid == 0)
        executeChild(task, input, output, argv, &environment[0]);

    closeFd(input[0]);
    closeFd(output[1]);

    process.pid = pid;
    process.stdinFd = input[1];
    process.stdoutFd = output[0];
    process.writtenToChild = 0;
    process.output.clear();
    process.stdinClosed = false;
    process.stdoutClosed = false;

    if (task.stdinBody.empty())
        closeStdin(process);
    return (true);
}

void CgiManager::closeStdin(CgiProcess &process)
{
    closeFd(process.stdinFd);
    process.stdinClosed = true;
}

void CgiManager::closeStdout(CgiProcess &process)
{
    closeFd(process.stdoutFd);
    process.stdoutClosed = true;
}

CgiIoStatus CgiManager::onStdinWritable(CgiProcess &process,
                                        const CgiTask &task)
{
    if (process.stdinClosed || process.stdinFd < 0)
        return (CGI_IO_CLOSED);
    if (process.writtenToChild >= task.stdinBody.size())
    {
        closeStdin(process);
        return (CGI_IO_CLOSED);
    }

    const std::size_t remaining = task.stdinBody.size() - process.writtenToChild;
    std::size_t amount = remaining;
    if (amount > 16384)
        amount = 16384;

    // Exactly one write per matching POLLOUT notification.
    const ssize_t count = write(process.stdinFd,
                                task.stdinBody.data() + process.writtenToChild,
                                amount);
    if (count > 0)
    {
        process.writtenToChild += static_cast<std::size_t>(count);
        if (process.writtenToChild == task.stdinBody.size())
        {
            closeStdin(process);
            return (CGI_IO_CLOSED);
        }
        return (CGI_IO_PROGRESS);
    }

    // No errno inspection after write(): retry only after a NEW poll event.
    return (CGI_IO_PENDING);
}

CgiIoStatus CgiManager::onStdoutReadable(CgiProcess &process,
                                         std::size_t maxOutput)
{
    if (process.stdoutClosed || process.stdoutFd < 0)
        return (CGI_IO_CLOSED);

    char buffer[8192];
    // Exactly one read per matching POLLIN/POLLHUP notification.
    const ssize_t count = read(process.stdoutFd, buffer, sizeof(buffer));
    if (count > 0)
    {
        const std::size_t received = static_cast<std::size_t>(count);
        if (process.output.size() > maxOutput ||
            received > maxOutput - process.output.size())
            return (CGI_IO_ERROR);
        process.output.append(buffer, received);
        return (CGI_IO_PROGRESS);
    }
    if (count == 0)
    {
        closeStdout(process);
        return (CGI_IO_CLOSED);
    }

    // No errno inspection after read(): await new readiness or timeout.
    return (CGI_IO_PENDING);
}

CgiWaitStatus CgiManager::tryReap(CgiProcess &process, int &status)
{
    status = 0;
    if (process.pid <= 0)
        return (CGI_WAIT_ERROR);

    pid_t result;
    do
    {
        result = waitpid(process.pid, &status, WNOHANG);
    } while (result < 0 && errno == EINTR);

    if (result == process.pid)
    {
        process.pid = -1;
        return (CGI_WAIT_REAPED);
    }
    if (result < 0)
    {
        process.pid = -1;
        return (CGI_WAIT_ERROR);
    }
    return (CGI_WAIT_RUNNING);
}

bool CgiManager::signalChild(CgiProcess &process, int signalNumber)
{
    if (process.pid <= 0)
        return (false);
    if (kill(process.pid, signalNumber) == 0)
        return (true);
    return (errno == ESRCH);
}

void CgiManager::cleanup(CgiProcess &process)
{
    closeStdin(process);
    closeStdout(process);
    // Caller must keep the job alive until tryReap() reports completion.
}
