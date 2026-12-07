#ifndef WS_SHARED_CONFIGTYPES_HPP
#define WS_SHARED_CONFIGTYPES_HPP

// SHARED CONTRACT: coordinate changes with Redouane and Hassan.
// Public fields preserve source compatibility with existing project code.
// A later private/getter migration requires a team-wide API change.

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
/*this is the first of changed*/
    std::size_t maxBodySize;
/*this is the end of changed*/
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
