
#ifndef CGITYPES_HPP
#define CGITYPES_HPP

#include <cstddef>
#include <string>
#include <vector>
#include <sys/types.h>

/*
** SHARED CONTRACT: CGI
**
** OWNER: Oussama (Config + CGI)
**
** HASSAN (HTTP):
** - Creates CgiTask when a request requires CGI.
** - Resolves and validates the script path.
** - Provides the request body and CGI environment.
** - Converts CGI output into an HTTP response.
**
** OUSSAMA (CGI):
** - Receives CgiTask from the HTTP handler.
** - Creates pipes and starts the child process.
** - Uses fork(), dup2() and execve().
** - Manages CGI execution and process cleanup.
**
** REDOUANE (CORE):
** - Registers CGI pipe FDs in the single EventLoop.
** - Monitors POLLIN and POLLOUT readiness.
** - Calls CGI callbacks only after poll readiness.
** - Coordinates timeouts and client disconnections.
**
** IMPORTANT:
** - CGI pipes must be non-blocking.
** - No blocking wait for CGI execution.
** - CgiManager owns process and FD cleanup.
** - Changes to these classes require team review.
*/

class CgiTask
{
    public:
        std::string interpreter;
        std::string scriptPath;
        std::string workingDirectory;
        std::vector<std::string> environment;
        std::string stdinBody;
};

class CgiProcess
{
    public:
        pid_t pid;
        int stdinFd;
        int stdoutFd;
        std::size_t writtenToChild;
        std::string output;
        bool stdinClosed;
        bool stdoutClosed;

        CgiProcess();
};

#endif
