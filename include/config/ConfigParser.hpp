#ifndef CONFIGPARSER_HPP
#define CONFIGPARSER_HPP

#include "shared/ConfigTypes.hpp"
#include <string>
#include <vector>

class ConfigParser {
public:
    bool parseFile(const std::string &filename, std::vector<ServerConfig> &servers, std::string &error) const;
};

#endif