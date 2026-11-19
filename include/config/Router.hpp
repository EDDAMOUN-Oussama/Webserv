#ifndef ROUTER_HPP
#define ROUTER_HPP

#include <string>
#include "shared/ConfigTypes.hpp"

class Router
{
    private:
        static bool matchesLocation(const std::string &prefix, const std::string &urlPath);

        static bool hasParentTraversal(const std::string &urlPath);

    public:
        const LocationConfig *matchLocation(const ServerConfig &server, const std::string &urlPath) const;

        bool buildFilePath(const LocationConfig &location, const std::string &urlPath, std::string &filePath) const;
};

#endif
