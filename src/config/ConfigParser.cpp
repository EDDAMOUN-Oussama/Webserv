#include "config/ConfigParser.hpp"
#include <fstream>

namespace ws {
bool ConfigParser::parseFile(const std::string &filename,
                             std::vector<ServerConfig> &servers,
                             std::string &error) const
{
    // OUSSAMA TODO: tokenize and parse server/location directives, validate all,
    // resolve defaults, then populate 'servers' only after successful validation.
    // Users: Redouane calls this before opening sockets; Hassan reads its output.
    servers.clear();
    std::ifstream input(filename.c_str());
    if (!input.is_open()) {
        error = "cannot open configuration file: " + filename;
        return false;
    }
    error = "scaffold only: Oussama must implement ConfigParser::parseFile";
    return false;
}
} // namespace ws
