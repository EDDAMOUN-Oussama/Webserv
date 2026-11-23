#include "cgi/CgiManager.hpp"

bool CgiManager::setNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL);

    return (flags >= 0 && fcntl(fd, F_SETFL, flags | O_NONBLOCK) >= 0);
}

bool CgiManager::setCloseOnExec(int fd)
{
    int flags = fcntl(fd, F_GETFD);

    return (flags >= 0 && fcntl(fd, F_SETFD, flags | FD_CLOEXEC) >= 0);
}

void CgiManager::closeFd(int &fd)
{
    if (fd >= 0)
    {
        close(fd);
        fd = -1;
    }
}

bool CgiManager::spawn(const CgiTask &task, CgiProcess &process,
                       std::string &error)
{
    error.clear();

    if (process.pid > 0 || process.stdinFd >= 0 || process.stdoutFd >= 0)
    {
        error = "CGI process is already active";
        return (false);
    }

    if (task.interpreter.empty() || task.scriptPath.empty() ||
        task.interpreter[0] != '/' || task.scriptPath[0] != '/' ||
        task.interpreter.find('\0') != std::string::npos ||
        task.scriptPath.find('\0') != std::string::npos ||
        task.workingDirectory.find('\0') != std::string::npos)
    {
        error = "CGI requires absolute interpreter/script paths without NUL";
        return (false);
    }

    std::vector<char *> envp;

    for (std::size_t i = 0; i < task.environment.size(); ++i)
    {
        if (task.environment[i].find('\0') != std::string::npos)
        {
            error = "CGI environment contains NUL";
            return (false);
        }

        envp.push_back(const_cast<char *>(task.environment[i].c_str()));
    }

    envp.push_back(NULL);

    char *argv[3];

    argv[0] = const_cast<char *>(task.interpreter.c_str());
    argv[1] = const_cast<char *>(task.scriptPath.c_str());
    argv[2] = NULL;

    int stdinPipe[2] = {-1, -1};
    int stdoutPipe[2] = {-1, -1};

    if (pipe(stdinPipe) < 0)
    {
        error = std::string("pipe(stdin): ") + std::strerror(errno);
        return (false);
    }

    if (pipe(stdoutPipe) < 0)
    {
        int saved = errno;

        closeFd(stdinPipe[0]);
        closeFd(stdinPipe[1]);

        error = std::string("pipe(stdout): ") + std::strerror(saved);
        return (false);
    }

    if (!setNonBlocking(stdinPipe[1]) ||
        !setNonBlocking(stdoutPipe[0]) ||
        !setCloseOnExec(stdinPipe[1]) ||
        !setCloseOnExec(stdoutPipe[0]))
    {
        int saved = errno;

        closeFd(stdinPipe[0]);
        closeFd(stdinPipe[1]);
        closeFd(stdoutPipe[0]);
        closeFd(stdoutPipe[1]);

        error = std::string("fcntl(CGI pipe): ") + std::strerror(saved);
        return (false);
    }

    pid_t pid = fork();

    if (pid < 0)
    {
        int saved = errno;

        closeFd(stdinPipe[0]);
        closeFd(stdinPipe[1]);
        closeFd(stdoutPipe[0]);
        closeFd(stdoutPipe[1]);

        error = std::string("fork(): ") + std::strerror(saved);
        return (false);
    }

    if (pid == 0)
    {
        close(stdinPipe[1]);
        close(stdoutPipe[0]);

        int childIn = stdinPipe[0];
        int childOut = stdoutPipe[1];

        if (childIn < 3)
        {
            int copied = fcntl(childIn, F_DUPFD, 3);

            if (copied < 0)
                _exit(126);

            close(childIn);
            childIn = copied;
        }

        if (childOut < 3)
        {
            int copied = fcntl(childOut, F_DUPFD, 3);

            if (copied < 0)
                _exit(126);

            close(childOut);
            childOut = copied;
        }

        if (dup2(childIn, STDIN_FILENO) < 0 ||
            dup2(childOut, STDOUT_FILENO) < 0)
            _exit(126);

        close(childIn);
        close(childOut);

        if (!task.workingDirectory.empty() && chdir(task.workingDirectory.c_str()) < 0)
            _exit(126);

        signal(SIGPIPE, SIG_DFL);

        execve(task.interpreter.c_str(), argv, &envp[0]);

        _exit(127);
    }

    closeFd(stdinPipe[0]);
    closeFd(stdoutPipe[1]);
    process.pid = pid;
    process.stdinFd = stdinPipe[1];
    process.stdoutFd = stdoutPipe[0];
    process.writtenToChild = 0;
    process.output.clear();
    process.stdinClosed = false;
    process.stdoutClosed = false;
    if (task.stdinBody.empty())
    {
        closeFd(process.stdinFd);
        process.stdinClosed = true;
    }
    return (true);
}

void CgiManager::onStdinWritable(CgiProcess &process, const CgiTask &task)
{
    if (process.stdinClosed || process.stdinFd < 0)
        return;

    if (process.writtenToChild >= task.stdinBody.size())
    {
        closeFd(process.stdinFd);
        process.stdinClosed = true;
        return;
    }
    const std::size_t remaining = task.stdinBody.size() - process.writtenToChild;
    const std::size_t chunkSize = remaining > 16384 ? 16384 : remaining;
    while (true)
    {
        ssize_t count = write(process.stdinFd, task.stdinBody.data() + process.writtenToChild, chunkSize);
        if (count > 0)
        {
            process.writtenToChild += static_cast<std::size_t>(count);
            if (process.writtenToChild == task.stdinBody.size())
            {
                closeFd(process.stdinFd);
                process.stdinClosed = true;
            }
            return;
        }
        if (count < 0 && errno == EINTR)
            continue;

        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            return;
        closeFd(process.stdinFd);
        process.stdinClosed = true;
        return;
    }
}

void CgiManager::onStdoutReadable(CgiProcess &process)
{
    if (process.stdoutClosed || process.stdoutFd < 0)
        return;

    char buffer[8192];

    for (int i = 0; i < 8; ++i)
    {
        ssize_t count = read(process.stdoutFd, buffer, sizeof(buffer));
        if (count > 0)
        {
            process.output.append(buffer, static_cast<std::size_t>(count));
            continue;
        }
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
            return;
        closeFd(process.stdoutFd);
        process.stdoutClosed = true;
        return;
    }
}

bool CgiManager::tryReap(CgiProcess &process, int &status)
{
    pid_t result;
    status = 0;

    if (process.pid <= 0)
        return (false);
    do
    {
        result = waitpid(process.pid, &status, WNOHANG);
    }
    while (result < 0 && errno == EINTR);

    if (result == process.pid)
    {
        process.pid = -1;
        return (true);
    }
    if (result < 0 && errno == ECHILD)
        process.pid = -1;
    return (false);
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
    closeFd(process.stdinFd);
    closeFd(process.stdoutFd);

    process.stdinClosed = true;
    process.stdoutClosed = true;

    int status = 0;
    tryReap(process, status);
}
