#include "../../include/core/Server.hpp"

static void setNonBlocking(int fd)
{
	fcntl(fd, F_SETFL, O_NONBLOCK);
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
	else if (inet_pton(AF_INET, _hosts[k].c_str(), &address.sin_addr) != 1) {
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

std::string Server::buildResponse(const Client &c)
{
	(void)c;
	std::string body(5 * 1024 * 1024, 'a');
	std::ostringstream oss;
	oss << body.size();
	std::string response =
		"HTTP/1.1 200 OK\r\n"
		"Content-Type: text/plain\r\n"
		"Connection: close\r\n"
		"Content-Length: " +
		oss.str() + "\r\n"
					"\r\n" +
		body;
	return response;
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
	else if (c.hasFullReq()) {
		size_t index = _listnerToServer[c.getListnerFd()];
		printf("---->%d\n", _servers[index].port);
		c.setOutput(buildResponse(c));
		_fds[i].events = POLLOUT;
	}
	// std::string rawReq = c.getInput();
	// HttpRequest req;
	// size_t pos = 0;
	// RequestParser parser;
	// int rc = parser.ParseRequest(rawReq, req, pos);
	// if (rc != 1)
	// 	return false;
	// std::ostringstream oss;
	// oss << rc;
	// std::string body = "parser result: " + oss.str() + "\n";
	// std::ostringstream len;
	// len << body.size();
	// c.setOutput("HTTP/1.1 200 OK\r\nContent-Length: " + len.str() +
	// 			"\r\nConnection: close\r\n\r\n" + body);
	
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

Server::Server(const std::vector<ServerConfig>& servers) : _servers(servers) {
	for (size_t i = 0; i < servers.size(); i++)
	{
		_ports.push_back(servers[i].port);
		_hosts.push_back(servers[i].host);
	}
}
