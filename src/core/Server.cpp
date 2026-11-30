#include "../../include/core/Server.hpp"

#include "cgi/CgiResponseParser.hpp"
#include <signal.h>
#include <sys/time.h>
#include <netdb.h>

static unsigned long nowMs()
{
    timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000UL + tv.tv_usec / 1000;
}

static void setNonBlocking(int fd)
{
	fcntl(fd, F_SETFL, O_NONBLOCK);
    fcntl(fd, F_SETFD, FD_CLOEXEC);
}

int Server::createListner(int k)
{
	int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (socket_fd == -1)
	{
		perror("socket!");
		return -1;
	}

	int enabled = 1;
	if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR,
				   &enabled, sizeof(enabled)) == -1)
	{
		perror("setsockopt!");
		close(socket_fd);
		return -1;
	}

	struct sockaddr_in address = {};
	address.sin_family = AF_INET;
	addrinfo hints = {};
    addrinfo *resolved = NULL;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(_hosts[k].c_str(), NULL, &hints, &resolved) != 0) {
        close(socket_fd);
        return -1;
    }
    address.sin_addr = reinterpret_cast<sockaddr_in*>(resolved->ai_addr)->sin_addr;
    freeaddrinfo(resolved);
	address.sin_port = htons(_ports[k]);

	if (bind(socket_fd, (sockaddr *)&address, sizeof(address)) < 0)
	{
		perror("bind!");
		close(socket_fd);
		return -1;
	}
	if (listen(socket_fd, SOMAXCONN) < 0)
	{
		perror("listen!");
		close(socket_fd);
		return -1;
	}
	setNonBlocking(socket_fd);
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
	if (_jobs.count(fd)) {
        _jobs[fd]->cancel(nowMs());
        _cancelled.push_back(_jobs[fd]);
        _jobs.erase(fd);
    }
    close(fd);
    _clients.erase(fd);
	_fds.erase(_fds.begin() + i);
}

void Server::acceptClient(int listnerFd)
{
	int client_fd = accept(listnerFd, NULL, NULL);
	if (client_fd < 0)
	{
		perror("accept!");
		return;
	}
	printf("client connected!, fd = %d\n", client_fd);
	_clients[client_fd] = Client(client_fd, listnerFd);
	setNonBlocking(client_fd);
	pollfd np;
	np.fd = client_fd;
	np.events = POLLIN;
	np.revents = 0;
	_fds.push_back(np);
}

bool Server::handleRead(size_t i)
{
    int fd = _fds[i].fd;
    Client &client = _clients[fd];
    if (!client.recvData()) { closeClient(i); return true; }
    const ServerConfig &server = _servers.at(_listnerToServer[client.getListnerFd()]);
    CgiRequestContext peer;
    sockaddr_in address;
    socklen_t length = sizeof(address);
    if (getpeername(fd, reinterpret_cast<sockaddr*>(&address), &length) == 0) {
        peer.remoteAddress = inet_ntoa(address.sin_addr);
        peer.remotePort = ntohs(address.sin_port);
    }
    RequestOutcome out;
    size_t used;
    if (handleInput(client.getInput(), server, peer, out, used) == PARSE_NEED_MORE)
        return false;
    client.getInput().clear();
    if (out.kind == OUTCOME_CGI) {
        CgiHandler *job = new CgiHandler;
        std::string error;
        if (job->start(out.cgiTask, nowMs(), 5000, 8 * 1024 * 1024, error)) {
            _jobs[fd] = job;
            _fds[i].events = 0;
            return false;
        }
        delete job;
        out = httpError(502, server);
    }
    client.setOutput(serializeHttp(out.response));
    _fds[i].events = POLLOUT;
    return false;
}

static short readyFor(const std::map<int, short> &events, int fd)
{
    std::map<int, short>::const_iterator it = events.find(fd);
    return it == events.end() ? 0 : it->second;
}

void Server::advanceJobs(const std::map<int, short> &events)
{
    for (size_t i = 0; i < _fds.size(); ++i) {
        int fd = _fds[i].fd;
        if (!_jobs.count(fd)) continue;
        CgiHandler *job = _jobs[fd];
        job->handleCGI(readyFor(events, job->stdinFd()),
                       readyFor(events, job->stdoutFd()), nowMs());
        if (!job->isFinished()) continue;
        const CgiResult &result = job->getResult();
        HttpResponse response;
        std::string error;
        if (!result.success || !CgiResponseParser().parse(result.rawOutput, response, error))
            response = httpError(result.timedOut ? 504 : 502,
                _servers.at(_listnerToServer[_clients[fd].getListnerFd()])).response;
        _clients[fd].setOutput(serializeHttp(response));
        _clients[fd].updateActivity();
        _fds[i].events = POLLOUT;
        delete job;
        _jobs.erase(fd);
    }
    for (size_t i = _cancelled.size(); i-- > 0;) {
        _cancelled[i]->handleCGI(0, 0, nowMs());
        if (_cancelled[i]->isFinished()) {
            delete _cancelled[i];
            _cancelled.erase(_cancelled.begin() + i);
        }
    }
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
		if (_clients[_fds[j].fd].isTimedOut(now))
		{
			printf("client fd=%d timed out\n", _fds[j].fd);
			closeClient(j);
		}
	}
}

Server::~Server()
{
	for (size_t l = 0; l < _fds.size(); l++)
		close(_fds[l].fd);
}

bool Server::init()
{
    signal(SIGPIPE, SIG_IGN);
	pollfd p;

	for (size_t k = 0; k < _ports.size(); k++)
	{
		int fd = createListner(k);
		if (fd < 0)
		{
			perror("create listner!");
			return false;
		}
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
	while (true)
	{
		std::vector<pollfd> watch(_fds);
        for (std::map<int,CgiHandler*>::iterator j = _jobs.begin(); j != _jobs.end(); ++j) {
            pollfd in = {j->second->stdinFd(), POLLOUT, 0};
            pollfd out = {j->second->stdoutFd(), POLLIN, 0};
            watch.push_back(in);
            watch.push_back(out);
        }
        int ready = poll(&watch[0], watch.size(), _jobs.empty() && _cancelled.empty() ? 1000 : 50);
		if (ready < 0)
		{
			if (errno == EINTR) continue;
            perror("poll!");
			break;
		}
		std::map<int, short> events;
        for (size_t j = 0; j < watch.size(); ++j) events[watch[j].fd] = watch[j].revents;
        for (size_t j = 0; j < _fds.size(); ++j) _fds[j].revents = watch[j].revents;
        advanceJobs(events);
        for (size_t i = 0; i < _fds.size(); i++)
		{
			if (_fds[i].revents == 0)
				continue;
			else if (isListner(_fds[i].fd))
				acceptClient(_fds[i].fd);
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
		checkTimeouts();
	}
}

Server::Server(std::vector<ServerConfig> servers) : _servers(servers) {
	for (size_t i = 0; i < servers.size(); i++)
	{
		_ports.push_back(servers[i].port);
		_hosts.push_back(servers[i].host);
	}
}
