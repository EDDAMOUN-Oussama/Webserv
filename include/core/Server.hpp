#pragma once

#include "Client.hpp"
#include "cgi/CgiHandler.hpp"
#include <map>
#include <vector>
#include <poll.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>
#include <stdio.h>
#include "../http/httpResponse.hpp"
#include "../http/requestparser.hpp"
#include "../shared/ConfigTypes.hpp"

class Server {
    private:
        std::map<int, size_t> _listnerToServer;
        std::vector<ServerConfig> _servers;
        std::vector<int> _ports;
        std::vector<std::string> _hosts;
        std::vector<int> _listners;
        std::vector<pollfd> _fds;
        std::map<int, Client> _clients;
        Server(const Server&);
        Server& operator=(const Server&);

        int createListner(int k);
        bool isListner(int fd) const;
        void closeClient(size_t i);
        void acceptClient(int listnerFd);
        bool handleWrite(size_t i);
        bool handleRead(size_t i);
        void checkTimeouts();
        std::map<int, CgiHandler*> _jobs;
        std::vector<CgiHandler*> _cancelled;
        void advanceJobs(const std::map<int, short> &events);
    public:
        Server(std::vector<ServerConfig> servers);
        ~Server();
        bool init();
        void run();
};

