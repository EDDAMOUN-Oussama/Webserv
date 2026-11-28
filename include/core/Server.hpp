#pragma once

#include "Client.hpp"
#include <map>
#include <vector>
#include <poll.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>
#include <stdio.h>
#include "../../src/http/httpResponse.hpp"
#include "../../src/http/requestparser.hpp"

class Server {
    private:
        std::vector<int> _ports;
        std::vector<int> _listners;
        std::vector<pollfd> _fds;
        std::map<int, Client> _clients;
        Server(const Server&);
        Server& operator=(const Server&);

        int createListner(int port);
        bool isListner(int fd) const;
        void closeClient(size_t i);
        void acceptClient(int listnerFd);
        bool handleWrite(size_t i);
        bool handleRead(size_t i);
        void checkTimeouts();
        std::string buildResponse(const Client& c);
    public:
        Server(const std::vector<int>& ports);
        ~Server();
        bool init();
        void run();
};
