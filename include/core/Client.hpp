#pragma once

/*this is the first of changed*/
#include "../http/requestparser.hpp"
/*this is the end of changed*/
#include <ctime>
#include <string>
#include <cstddef>
#include <sys/socket.h>

class Client {
    private:
        int _fd;
        int _listnerFd;
        std::string _inbuf;
        std::string _outbuf;
        size_t _sent;
        time_t _lastActivity;
        std::string _remoteAddress;
        unsigned short _remotePort;
    public:
/*this is the first of changed*/
        ChunkProgress chunkProgress;
/*this is the end of changed*/
        Client();
        explicit Client(int fd, int listnerFd);
        int getFd() const;
        int getListnerFd() const;

        bool sendData();
        bool recvData();

        void setOutput(const std::string& res);
/*this is the first of changed*/
        std::string& getInput();
/*this is the end of changed*/

        bool hasFullReq() const;
        bool isDoneSending() const;

        bool isTimedOut(time_t now) const;
        void updateActivity();
        
        void setRemote(const std::string& addr, unsigned short port);
        const std::string& getRemoteAdd() const;
        unsigned short getRemotePort() const;
        ~Client();
};
