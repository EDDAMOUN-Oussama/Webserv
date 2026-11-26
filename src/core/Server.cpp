#include "../../include/core/Server.hpp"

static void setNonBlocking(int fd)
{
	fcntl(fd, F_SETFL, O_NONBLOCK);
}

int Server::createListner(int port)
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
	address.sin_addr.s_addr = htonl(INADDR_ANY);
	address.sin_port = htons(port);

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
	printf("server listening on port %d...\n", port);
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
	_clients[client_fd] = Client(client_fd);
	setNonBlocking(client_fd);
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
		return false;
	}
	else if (c.hasFullReq())
	{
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
		c.setOutput(response);
		_fds[i].events = POLLOUT;
	}
	return true;
}

bool Server::handleWrite(size_t i)
{
	Client &c = _clients[_fds[i].fd];
	if (!c.sendData() || c.isDoneSending())
	{
		closeClient(i);
		return false;
	}
	return true;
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

Server::Server(const std::vector<int> &ports) : _ports(ports) {}

Server::~Server()
{
	for (size_t l = 0; l < _listners.size(); l++)
		close(_listners[l]);
}

bool Server::init()
{
	pollfd p;

	for (size_t k = 0; k < _ports.size(); k++)
	{
		int fd = createListner(_ports[k]);
		if (fd < 0)
		{
			perror("create listner!");
			return false;
		}
		_listners.push_back(fd);
		p.fd = fd;
		p.events = POLLIN;
		p.revents = 0;
		_fds.push_back(p);
	}
	return true;
}

// void 