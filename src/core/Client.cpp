#include "../../include/core/Client.hpp"

Client::Client() : _fd(-1), _sent(0), _lastActivity(time(NULL)), _remotePort(0) {}

Client::Client(int fd, int listnerFd) : _fd(fd), _listnerFd(listnerFd), _sent(0), _lastActivity(time(NULL)), _remotePort(0) {}

int Client::getFd() const
{
    return _fd;
}

int Client::getListnerFd() const {
    return _listnerFd;
}

bool Client::sendData()
{
    ssize_t n = send(_fd, _outbuf.c_str() + _sent, _outbuf.size() - _sent, 0);
    if (n <= 0)
        return false;
    _sent += n;
    updateActivity();
    return true;
}

bool Client::recvData()
{
/*this is the first of changed*/
    char buf[65536];
/*this is the end of changed*/
    ssize_t n = recv(_fd, buf, sizeof(buf), 0);
    if (n > 0)
    {
        _inbuf.append(buf, n);
        updateActivity();
        return true;
    }
    return false;
}

void Client::setOutput(const std::string &res)
{
    _outbuf = res;
    _sent = 0;
}

/*this is the first of changed*/
std::string &Client::getInput()
/*this is the end of changed*/
{
    return _inbuf;
}

bool Client::hasFullReq() const
{
    if (_inbuf.find("\r\n\r\n") != std::string::npos)
        return true;
    return false;
}

bool Client::isDoneSending() const
{
    if (_sent == _outbuf.size())
        return true;
    return false;
}

bool Client::isTimedOut(time_t now) const
{
    if (now - _lastActivity > 10)
        return true;
    return false;
}

void Client::updateActivity()
{
    _lastActivity = time(NULL);
}

void Client::setRemote(const std::string& addr, unsigned short port) {
    _remoteAddress = addr;
    _remotePort = port;
}

const std::string& Client::getRemoteAdd() const {
    return _remoteAddress;
}
unsigned short Client::getRemotePort() const {
    return _remotePort;
}

Client::~Client() {}
