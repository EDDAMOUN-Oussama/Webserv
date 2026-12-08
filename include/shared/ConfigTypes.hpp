#ifndef CONFIGTYPES_HPP
#define CONFIGTYPES_HPP

#include <cstddef>
#include <map>
#include <string>
#include <vector>

class LocationConfig
{
public:
    std::string path;
    std::string root;
    std::string indexFile; 
    std::size_t maxBodySize;
    bool autoIndex;
    std::vector<std::string> methods;
    int redirectStatus;
    std::string redirectTarget;
    bool uploadEnabled;
    std::string uploadDirectory;
    std::map<std::string, std::string> cgiByExtension;

    LocationConfig();
};

class ServerConfig
{
public:
    std::string host;
    unsigned short port;
    std::string root;
    std::size_t maxBodySize;
    std::map<int, std::string> errorPages;
    std::vector<LocationConfig> locations;

    ServerConfig();
};

#endif
