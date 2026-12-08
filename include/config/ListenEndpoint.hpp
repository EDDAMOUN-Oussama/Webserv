#ifndef LISTENENDPOINT_HPP
#define LISTENENDPOINT_HPP

#include <string>

class ListenEndpoint
{
private:
    std::string _host;
    unsigned short _port;

public:
    ListenEndpoint(const std::string &host, unsigned short port);
    const std::string &getHost() const;
    unsigned short getPort() const;
};

#endif
