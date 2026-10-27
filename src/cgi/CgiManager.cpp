#include "cgi/CgiManager.hpp"

namespace ws {
bool CgiManager::spawn(const CgiTask &task, CgiProcess &process,
                       std::string &error)
{
    // OUSSAMA TODO: pipe/fork/dup2/execve, env, cwd and non-blocking pipes.
    // Only fork for CGI. Never wait synchronously for the child here.
    (void)task;
    (void)process;
    error = "scaffold only: CGI execution is not implemented";
    return false;
}

void CgiManager::onStdinWritable(CgiProcess &process, const CgiTask &task)
{
    // OUSSAMA TODO: write remaining body bytes only after POLLOUT for pipe.
    (void)process;
    (void)task;
}

void CgiManager::onStdoutReadable(CgiProcess &process)
{
    // OUSSAMA TODO: read only after POLLIN for pipe; EOF completes CGI output.
    (void)process;
}

void CgiManager::cleanup(CgiProcess &process)
{
    // OUSSAMA TODO: close registered descriptors, reap/terminate child safely.
    (void)process;
}
} // namespace ws
