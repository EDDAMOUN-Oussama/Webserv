#pragma once

#include "Client.hpp"
#include <map>
#include <set>
#include <deque>
#include <algorithm>
#include <csignal>
#include <netdb.h>
#include <vector>
#include <poll.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>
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
        std::vector<CgiHandler*> _cancelled;
        SessionManager _sessions;
        std::set<int> _largeRequests;
        std::deque<int> _waiting;
        Server(const Server&);
        Server& operator=(const Server&);
        bool startCgi(int clientFd, const CgiTask &task);
        void processCgi(size_t slot);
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
