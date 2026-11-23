#ifndef CGIMANAGER_HPP
#define CGIMANAGER_HPP

#include <string>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include "shared/CgiTypes.hpp"

class CgiManager
{
    private:
        static bool setNonBlocking(int fd);
        static bool setCloseOnExec(int fd);
        static void closeFd(int &fd);

    public:
        bool spawn(const CgiTask &task, CgiProcess &process, std::string &error);

        void onStdinWritable(CgiProcess &process, const CgiTask &task);

        void onStdoutReadable(CgiProcess &process);

        bool tryReap(CgiProcess &process, int &status);

        bool signalChild(CgiProcess &process, int signalNumber);

        void cleanup(CgiProcess &process);
};

#endif
