#pragma once

#include "Client.hpp"
#include <map>
/*this is the first of changed*/
#include <set>
#include <deque>
#include <algorithm>
/*this is the end of changed*/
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
#include <sys/time.h>
#include "../cgi/CgiHandler.hpp"
#include "../cgi/CgiResponseParser.hpp"
#include "../cgi/CgiTaskBuilder.hpp"
#include "../session/session.hpp"


class Server {
    private:
        std::map<int, size_t> _listnerToServer;
        std::vector<ServerConfig> _servers;
        std::vector<int> _ports;
        std::vector<std::string> _hosts;
        std::vector<int> _listners;
        std::vector<pollfd> _fds;
        std::map<int, Client> _clients;
        std::map<int, CgiHandler*> _cgiJobs;
        /*this is the first of changed*/
        std::vector<CgiHandler*> _cancelled;
        SessionManager _sessions;
        std::set<int> _largeRequests;
        std::deque<int> _waiting;
        /*this is the end of changed*/
        Server(const Server&);
        Server& operator=(const Server&);
        bool startFakeCgi(int clientFd); // temporary to test binma hassan salla
        bool startCgi(int clientFd, const CgiTask &task);
        /*this is the first of changed*/
        void processCgi(size_t slot);
        /*this is the end of changed*/
        int createListner(int k);
        bool isListner(int fd) const;
        void closeClient(size_t i);
        void acceptClient(int listnerFd);
        bool handleWrite(size_t i);
        bool handleRead(size_t i);
        void checkTimeouts();
    public:
        Server(const std::vector<ServerConfig>& servers);
        ~Server();
        bool init();
        void run();
};
