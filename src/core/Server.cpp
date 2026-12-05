#include "../../include/core/Server.hpp"

static void setNonBlocking(int fd)
{
	fcntl(fd, F_SETFL, O_NONBLOCK);
}

static unsigned long nowMs()
{
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return (unsigned long)tv.tv_sec * 1000UL + (unsigned long)tv.tv_usec / 1000UL;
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
	else if (inet_pton(AF_INET, _hosts[k].c_str(), &address.sin_addr) != 1)
	{
		std::cerr << "Invalid Host: " << _hosts[k] << std::endl;
		close(socket_fd);
		return -1;
	}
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
	close(fd);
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
	char ip[INET_ADDRSTRLEN];
	inet_ntop(AF_INET, &addr.sin_addr, ip, len);
	_clients[client_fd] = Client(client_fd, listnerFd);
	_clients[client_fd].setRemote(ip, addr.sin_port);
	setNonBlocking(client_fd);
	printf("client connected! fd=%d from %s:%d\n", client_fd, ip, ntohs(addr.sin_port));
	pollfd np;
	np.fd = client_fd;
	np.events = POLLIN;
	np.revents = 0;
	_fds.push_back(np);
}

#include "../../include/cgi/CgiTaskBuilder.hpp"

bool isCgiRequest(
	const HttpRequest &request,
	const LocationConfig &location,
	std::string &scriptName,
	std::string &pathInfo)
{
	scriptName.clear();
	pathInfo.clear();

	if (location.cgiByExtension.empty())
		return false;

	// The path must already be URL-decoded exactly once.
	const std::string &path = request.requestLine.path;

	if (path.empty() || path[0] != '/')
		return false;

	// Examine each complete URL path component.
	// This also supports CGI PATH_INFO.
	std::size_t start = 1;

	while (start < path.size())
	{
		std::size_t end = path.find('/', start);

		if (end == std::string::npos)
			end = path.size();

		const std::string candidate = path.substr(0, end);

		const std::size_t slash = candidate.find_last_of('/');
		const std::size_t dot = candidate.find_last_of('.');

		if (dot != std::string::npos &&
			(slash == std::string::npos || dot > slash))
		{
			const std::string extension = candidate.substr(dot);

			if (location.cgiByExtension.find(extension) !=
				location.cgiByExtension.end())
			{
				scriptName = candidate;
				pathInfo = path.substr(end);

				return true;
			}
		}

		if (end == path.size())
			break;

		start = end + 1;
	}

	return false;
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
	std::string rawReq = c.getInput();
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
	int rc = parser.ParseRequest(rawReq, req, pos);
	if (rc == 0)
		return false;
	std::string error;
	if (rc == 1 && prepareCgi(req, _servers[idx], cont, specifLoc))
	{
		std::cout << cont.scriptPath << std::endl;
		std::cout << cont.scriptName << std::endl;
		if (!build.build(req, _servers[idx], specifLoc, cont, task, error))
		{
			std::cerr << "cgi build error: " << error << std::endl;
			res = BuildErrorResponse(500);
		}
		else if (!startCgi(_fds[i].fd, task))
			res = BuildErrorResponse(502);
		else
		{
			_fds[i].events = 0;
			return false;
		}
		c.setOutput(BuildResponse(res));
		_fds[i].events = POLLOUT;
		return false;
	}
	res = handleResponse(rc, req, _servers[idx]);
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
		if (_cgiFdToClient.count(_fds[j].fd))
			continue;
		if (_cgiJobs.count(_fds[j].fd))
			continue;
		if (_clients[_fds[j].fd].isTimedOut(now))
		{
			std::cout << "client fd=" << _fds[j].fd << "timedout\n";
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
	while (true)
	{
		int ready = poll(&_fds[0], _fds.size(), 1000);
		if (ready < 0)
		{
			perror("poll!");
			break;
		}
		for (size_t i = 0; i < _fds.size(); i++)
		{
			if (_fds[i].revents == 0)
				continue;
			else if (_cgiFdToClient.count(_fds[i].fd))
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
		processCgi();
		checkTimeouts();
	}
}

void Server::processCgi()
{
	std::map<int, CgiHandler *>::iterator it;
	std::vector<int> done;
	for (it = _cgiJobs.begin(); it != _cgiJobs.end(); ++it)
	{
		short outRev = 0, inRev = 0;
		for (size_t j = 0; j < _fds.size(); j++)
		{
			if (it->second->stdinFd() >= 0 && (_fds[j].fd == it->second->stdinFd()))
				inRev = _fds[j].revents;
			if (it->second->stdoutFd() >= 0 && (_fds[j].fd == it->second->stdoutFd()))
				outRev = _fds[j].revents;
		}
		CgiHandleStatus st = it->second->handleCGI(inRev, outRev, nowMs());
		if (st != CGI_HANDLE_RUNNING)
			done.push_back(it->first);
	}
	for (size_t d = 0; d < done.size(); d++)
	{
		int clientFd = done[d];
		CgiHandler *h = _cgiJobs[clientFd];

		for (size_t k = _fds.size(); k-- > 0;)
		{
			std::map<int, int>::iterator m = _cgiFdToClient.find(_fds[k].fd);
			if (m != _cgiFdToClient.end() && m->second == clientFd)
			{
				_cgiFdToClient.erase(m);
				_fds.erase(_fds.begin() + k);
			}
		}
		Httpresponse resp;
		if (h->getResult().success)
		{
			std::string raw = h->getResult().rawOutput;
			resp = BuildCgiResponse(raw);
		}
		else if (h->getResult().timedOut)
			resp = BuildErrorResponse(504);
		else
			resp = BuildErrorResponse(502);

		if (_clients.count(clientFd))
		{
			_clients[clientFd].setOutput(BuildResponse(resp));
			_clients[clientFd].updateActivity();
			for (size_t k = 0; k < _fds.size(); k++)
				if (_fds[k].fd == clientFd)
					_fds[k].events = POLLOUT;
		}
		delete h;
		_cgiJobs.erase(clientFd);
	}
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
	if (!ch->start(task, nowMs(), 20000, 1024 * 1024, error))
	{
		std::cerr << "start cgi error: " << error << std::endl;
		delete ch;
		return false;
	}
	_cgiJobs[clientFd] = ch;
	pollfd p;
	p.fd = ch->stdoutFd();
	p.events = POLLIN;
	p.revents = 0;
	_fds.push_back(p);
	_cgiFdToClient[p.fd] = clientFd;
	return true;
}
