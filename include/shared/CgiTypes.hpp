
#ifndef CGITYPES_HPP
#define CGITYPES_HPP

#include <cstddef>
#include <string>
#include <vector>
#include <sys/types.h>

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
