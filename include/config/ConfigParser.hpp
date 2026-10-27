#ifndef WS_CONFIG_CONFIGPARSER_HPP
#define WS_CONFIG_CONFIGPARSER_HPP

// OUSSAMA owns implementation. Used once at startup by Redouane's main/Server.
// Input: path to NGINX-inspired config file.
// Output: fully validated ServerConfig list, or error text on failure.
// Do not silently accept invalid directives or duplicate/invalid listeners.

#include <string>
#include <vector>
#include "shared/ConfigTypes.hpp"

namespace ws {
class ConfigParser {
public:
    bool parseFile(const std::string &filename,
                   std::vector<ServerConfig> &servers,
                   std::string &error) const;
};
} // namespace ws
#endif
