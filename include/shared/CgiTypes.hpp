#ifndef WS_SHARED_CGITYPES_HPP
#define WS_SHARED_CGITYPES_HPP

// SHARED CONTRACT -- CGI owner: Oussama.
// Hassan creates a CgiTask if the selected route invokes a CGI program.
// Oussama prepares env/pipe/fork/execve, Redouane watches pipes via ONE poll.
// IMPORTANT: Redouane must call CGI read/write callbacks only after readiness.

#include <cstddef>
#include <string>
#include <vector>
#include <sys/types.h>

namespace ws {

struct CgiTask {
    std::string interpreter;          // Example: /usr/bin/python3.
    std::string scriptPath;           // Real validated path on disk.
    std::string workingDirectory;     // CGI relative-path working directory.
    std::vector<std::string> environment; // "KEY=VALUE" entries.
    std::string stdinBody;            // Already dechunked by HTTP parser.
};

struct CgiProcess {
    pid_t pid;
    int stdinFd;                     // Non-blocking pipe to child stdin.
    int stdoutFd;                    // Non-blocking pipe from child stdout.
    std::size_t writtenToChild;
    std::string output;
    bool stdinClosed;
    bool stdoutClosed;

    CgiProcess()
        : pid(-1), stdinFd(-1), stdoutFd(-1), writtenToChild(0),
          stdinClosed(false), stdoutClosed(false) {}
};

} // namespace ws
#endif
