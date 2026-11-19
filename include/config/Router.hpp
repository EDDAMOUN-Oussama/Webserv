#ifndef ROUTER_HPP
#define ROUTER_HPP

#include <string>
#include "shared/ConfigTypes.hpp"

class Router
{
    public:
        const LocationConfig *matchLocation(const ServerConfig &server, const std::string &urlPath) const;
};

#endif
