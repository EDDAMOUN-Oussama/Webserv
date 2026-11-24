#include "config/ListenEndpoint.hpp"

ListenEndpoint::ListenEndpoint(const std::string &host, unsigned short port) : _host(host), _port(port){}

const std::string &ListenEndpoint::getHost() const
{
    return (_host);
}

unsigned short ListenEndpoint::getPort() const
{
    return (_port);
}
