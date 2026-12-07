#include "../../include/core/Server.hpp"

/*this is the first of changed*/
#include <csignal>
#include <netdb.h>
static volatile sig_atomic_t stopping = 0;
static void stopServer(int) { stopping = 1; }

static bool setNonBlocking(int fd)
/*this is the end of changed*/
{
/*this is the first of changed*/
	return fcntl(fd, F_SETFL, O_NONBLOCK) != -1 && fcntl(fd, F_SETFD, FD_CLOEXEC) != -1;
/*this is the end of changed*/
}

static unsigned long nowMs()
{
/*this is the first of changed*/
    return static_cast<unsigned long>(std::time(NULL)) * 1000UL;
/*this is the end of changed*/
}

int Server::createListner(int k)
{
	int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (socket_fd == -1)
	{
		std::cerr << "socket error!\n";
		return -1;
	}

	int enabled = 1;
	if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR,
				   &enabled, sizeof(enabled)) == -1)
	{
		std::cerr << "setsockopt error!\n";
		close(socket_fd);
		return -1;
	}

	struct sockaddr_in address = {};
	address.sin_family = AF_INET;
	if (_hosts[k].empty() || _hosts[k] == "0.0.0.0")
		address.sin_addr.s_addr = htonl(INADDR_ANY);
/*this is the first of changed*/
    else
    {
        struct addrinfo hints = {};
        hints.ai_family = AF_INET;
        hints.ai_flags = AI_NUMERICHOST;
        struct addrinfo *result = NULL;
        if (getaddrinfo(_hosts[k].c_str(), NULL, &hints, &result) != 0)
        {
            close(socket_fd);
            return -1;
        }
        address.sin_addr = reinterpret_cast<sockaddr_in*>(result->ai_addr)->sin_addr;
        freeaddrinfo(result);
    }
/*this is the end of changed*/
	address.sin_port = htons(_ports[k]);

	if (bind(socket_fd, (sockaddr *)&address, sizeof(address)) < 0)
	{
		std::cerr << "binding error!\n";
		close(socket_fd);
		return -1;
	}
	if (listen(socket_fd, SOMAXCONN) < 0)
	{
		std::cerr << "listen error!\n";
		close(socket_fd);
		return -1;
	}
/*this is the first of changed*/
	if (!setNonBlocking(socket_fd)) { close(socket_fd); return -1; }
/*this is the end of changed*/
	std::cout << "server listening on " << _hosts[k] << ':' << _ports[k] << "..." << std::endl;
	return socket_fd;
}

bool Server::isListner(int fd) const
{
	for (size_t i = 0; i < _listners.size(); i++)
		if (fd == _listners[i])
			return true;
	return false;
}

void Server::closeClient(size_t i)
{
	int fd = _fds[i].fd;
/*this is the first of changed*/
    if (_cgiJobs.count(fd))
    {
        CgiHandler *job = _cgiJobs[fd];
        job->cancel(nowMs());
        _cancelled.push_back(job);
        _cgiJobs.erase(fd);
    }
/*this is the end of changed*/
	close(fd);
/*this is the first of changed*/
    _largeRequests.erase(fd);
    _waiting.erase(std::remove(_waiting.begin(), _waiting.end(), fd), _waiting.end());
/*this is the end of changed*/
	_clients.erase(fd);
	_fds.erase(_fds.begin() + i);
}

void Server::acceptClient(int listnerFd)
{
	struct sockaddr_in addr;
	socklen_t len = sizeof(addr);
	int client_fd = accept(listnerFd, (struct sockaddr *)&addr, &len);
	if (client_fd < 0)
	{
		perror("accept!");
		return;
	}
/*this is the first of changed*/
	if (!setNonBlocking(client_fd)) { close(client_fd); return; }
    unsigned long host = ntohl(addr.sin_addr.s_addr);
    std::ostringstream ip;
    ip << (host >> 24) << '.' << ((host >> 16) & 255) << '.'
       << ((host >> 8) & 255) << '.' << (host & 255);
    _clients[client_fd] = Client(client_fd, listnerFd);
    _clients[client_fd].setRemote(ip.str(), ntohs(addr.sin_port));
/*this is the end of changed*/
	pollfd np;
	np.fd = client_fd;
	np.events = POLLIN;
	np.revents = 0;
	_fds.push_back(np);
}

bool Server::handleRead(size_t i)
{
	Client &c = _clients[_fds[i].fd];
	if (!c.recvData())
	{
		printf("client fd=%d is disconnected\n", _fds[i].fd);
		closeClient(i);
		return true;
	}
/*this is the first of changed*/
	std::string &rawReq = c.getInput();
/*this is the end of changed*/
	HttpRequest req;
	Httpresponse res;
	size_t pos = 0;
	CgiTask task;
	RequestParser parser;
	CgiRequestContext cont;
	cont.remoteAddress = c.getRemoteAdd();
	cont.remotePort = c.getRemotePort();
	LocationConfig specifLoc;
	CgiTaskBuilder build;
	size_t idx = _listnerToServer[c.getListnerFd()];
/*this is the first of changed*/
	int rc = parser.ParseRequest(rawReq, req, pos,_servers[idx], &c.chunkProgress);
    if (rc == 0)
    {
        // Apply back pressure to large transfers while small requests still run.
        if (rawReq.size() >= 131072 && !_largeRequests.count(c.getFd()))
        {
            if (_largeRequests.size() < 4)
                _largeRequests.insert(c.getFd());
            else
            {
                _waiting.push_back(c.getFd());
                _fds[i].events = 0;
            }
        }
        return false;
    }
	std::string().swap(rawReq);
/*this is the end of changed*/
	std::string error;
	if (rc == 1 && prepareCgi(req, _servers[idx], cont, specifLoc))
	{
		if (!build.build(req, _servers[idx], specifLoc, cont, task, error))
		{
			std::cerr << "cgi build error: " << error << std::endl;
			res = BuildErrorResponse(500, _servers[idx]);
		}
		else if (!startCgi(_fds[i].fd, task))
			res = BuildErrorResponse(502, _servers[idx]);
		else
		{
			_fds[i].events = 0;
			return false;
		}
		c.setOutput(BuildResponse(res));
		_fds[i].events = POLLOUT;
		return false;
	}
	//zdt session
	res = handleResponse(rc, req, _servers[idx],_sessions);
	c.setOutput(BuildResponse(res));
	_fds[i].events = POLLOUT;
	return false;
}

bool Server::handleWrite(size_t i)
{
	Client &c = _clients[_fds[i].fd];
	if (!c.sendData() || c.isDoneSending())
	{
		closeClient(i);
		return true;
	}
	return false;
}

void Server::checkTimeouts()
{
	time_t now = time(NULL);
	for (size_t j = _fds.size(); j-- > _listners.size();)
	{
/*this is the first of changed*/
		if (_cgiJobs.count(_fds[j].fd) || _fds[j].events == 0)
/*this is the end of changed*/
			continue;
		if (_clients[_fds[j].fd].isTimedOut(now))
		{
			std::cout << "client fd=" << _fds[j].fd << "timedout\n";
			closeClient(j);
		}
	}
	//zdt hada tahowa
	_sessions.Cleanup();
}

Server::~Server()
{
/*this is the first of changed*/
    for (std::map<int,CgiHandler*>::iterator it = _cgiJobs.begin(); it != _cgiJobs.end(); ++it)
        delete it->second;
    for (size_t i = 0; i < _cancelled.size(); ++i)
        delete _cancelled[i];
    for (size_t l = 0; l < _fds.size(); l++)
/*this is the end of changed*/
		close(_fds[l].fd);
}

bool Server::init()
{
	pollfd p;

	for (size_t k = 0; k < _ports.size(); k++)
	{
		int fd = createListner(k);
		if (fd < 0)
			return false;
		_listners.push_back(fd);
		_listnerToServer[fd] = k;
		p.fd = fd;
		p.events = POLLIN;
		p.revents = 0;
		_fds.push_back(p);
	}
	return true;
}

void Server::run()
{
/*this is the first of changed*/
    signal(SIGPIPE, SIG_IGN);
    signal(SIGINT, stopServer);
    signal(SIGTERM, stopServer);
	while (!stopping)
/*this is the end of changed*/
	{
/*this is the first of changed*/
        while (!_waiting.empty() && _largeRequests.size() < 4)
        {
            int fd = _waiting.front();
            _waiting.pop_front();
            _largeRequests.insert(fd);
            _clients.find(fd)->second.updateActivity();
            for (size_t i = 0; i < _fds.size(); ++i)
                if (_fds[i].fd == fd) _fds[i].events = POLLIN;
        }
        const size_t sockets = _fds.size();
        for (std::map<int,CgiHandler*>::iterator it = _cgiJobs.begin(); it != _cgiJobs.end(); ++it)
        {
            pollfd input = {it->second->stdinFd(), POLLOUT, 0};
            pollfd output = {it->second->stdoutFd(), POLLIN, 0};
            _fds.push_back(input);
            _fds.push_back(output);
        }
        int ready = poll(&_fds[0], _fds.size(), _cgiJobs.empty() && _cancelled.empty() ? 1000 : 20);
        if (ready >= 0)
            processCgi(sockets);
        _fds.resize(sockets);
/*this is the end of changed*/
		if (ready < 0)
		{
/*this is the first of changed*/
            if (errno == EINTR) continue;
/*this is the end of changed*/
			perror("poll!");
			break;
		}
		for (size_t i = 0; i < _fds.size(); i++)
		{
			if (_fds[i].revents == 0)
				continue;
/*this is the first of changed*/
/*this is the end of changed*/
			else if (isListner(_fds[i].fd))
/*this is the first of changed*/
            {
                if (_fds[i].revents & POLLIN) acceptClient(_fds[i].fd);
            }
/*this is the end of changed*/
			else if (_fds[i].revents & (POLLERR | POLLHUP | POLLNVAL))
			{
				closeClient(i);
				i--;
			}
			else if ((_fds[i].revents & POLLIN) && handleRead(i))
				i--;
			else if ((_fds[i].revents & POLLOUT) && handleWrite(i))
				i--;
		}
/*this is the first of changed*/

/*this is the end of changed*/
		checkTimeouts();
	}
}

/*this is the first of changed*/
void Server::processCgi(size_t slot)
/*this is the end of changed*/
{
/*this is the first of changed*/
    for (size_t i = _cancelled.size(); i-- > 0;)
    {
        if (_cancelled[i]->handleCGI(0, 0, nowMs()) != CGI_HANDLE_RUNNING)
        {
            delete _cancelled[i];
            _cancelled.erase(_cancelled.begin() + i);
        }
    }
    std::map<int,CgiHandler*>::iterator it = _cgiJobs.begin();
    while (it != _cgiJobs.end())
    {
        std::map<int,CgiHandler*>::iterator current = it++;
        CgiHandler *job = current->second;
        const short input = _fds[slot++].revents;
        const short output = _fds[slot++].revents;
        if (job->handleCGI(input, output, nowMs()) == CGI_HANDLE_RUNNING)
            continue;
        Client &client = _clients.find(current->first)->second;
        ServerConfig &server = _servers[_listnerToServer.find(client.getListnerFd())->second];
        Httpresponse response;
        if (job->getResult().success)
            response = BuildCgiResponse(job->getResult().rawOutput, server);
        else
            response = BuildErrorResponse(job->getResult().timedOut ? 504 : 502, server);
        client.setOutput(BuildResponse(response));
        client.updateActivity();
        for (size_t i = 0; i < _fds.size(); ++i)
            if (_fds[i].fd == current->first)
                _fds[i].events = POLLOUT;
        delete job;
        _cgiJobs.erase(current);
    }
/*this is the end of changed*/
}

Server::Server(const std::vector<ServerConfig> &servers) : _servers(servers)
{
	for (size_t i = 0; i < servers.size(); i++)
	{
		_ports.push_back(servers[i].port);
		_hosts.push_back(servers[i].host);
	}
}

bool Server::startCgi(int clientFd, const CgiTask &task)
{
	CgiHandler *ch = new CgiHandler();
	std::string error;
/*this is the first of changed*/
	if (!ch->start(task, nowMs(), 60000, 128UL * 1024 * 1024, error))
/*this is the end of changed*/
	{
		std::cerr << "start cgi error: " << error << std::endl;
		delete ch;
		return false;
	}
	_cgiJobs[clientFd] = ch;
/*this is the first of changed*/
    return true;
/*this is the end of changed*/
}
