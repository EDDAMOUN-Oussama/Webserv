#ifndef CGIMANAGER_HPP
#define CGIMANAGER_HPP

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cstddef>
#include <string>
#include <vector>
#include "shared/CgiTypes.hpp"

enum CgiIoStatus
{
    CGI_IO_PENDING,
    CGI_IO_PROGRESS,
    CGI_IO_CLOSED,
    CGI_IO_ERROR
};

enum CgiWaitStatus
{
    CGI_WAIT_RUNNING,
    CGI_WAIT_REAPED,
    CGI_WAIT_ERROR
};

class CgiManager
{
    private:
        static bool setNonBlocking(int fd);
        static void closeFd(int &fd);
        static bool validateTask(const CgiTask &task, std::string &error);
        static bool createPipes(int input[2], int output[2], std::string &error);
        static bool preparePipes(int input[2], int output[2], std::string &error);
        static void closePipes(int input[2], int output[2]);
        static int duplicateAboveStdio(int fd);
        static void executeChild(const CgiTask &task, int input[2], int output[2], char *const argv[], char *const envp[]);

    public:
        bool spawn(const CgiTask &task, CgiProcess &process, std::string &error);
        CgiIoStatus onStdinWritable(CgiProcess &process, const CgiTask &task);
        CgiIoStatus onStdoutReadable(CgiProcess &process, std::size_t maxOutput);
        CgiWaitStatus tryReap(CgiProcess &process, int &status);
        bool signalChild(CgiProcess &process, int signalNumber);
        void closeStdin(CgiProcess &process);
        void closeStdout(CgiProcess &process);
        void cleanup(CgiProcess &process);
};

#endif
