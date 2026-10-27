// REDOUANE owns program entry point; OUSSAMA owns configuration parsing.
// Run: ./webserv [config_file]. Default: config/default.conf.
// The scaffold compiles but intentionally does NOT yet serve HTTP traffic.

#include <iostream>
#include <string>
#include <vector>
#include "config/ConfigParser.hpp"
#include "core/Server.hpp"

int main(int argc, char **argv)
{
    if (argc > 2) {
        std::cerr << "Usage: ./webserv [configuration_file]" << std::endl;
        return 1;
    }
    const std::string filename = (argc == 2) ? argv[1] : "config/default.conf";
    ws::ConfigParser parser;
    std::vector<ws::ServerConfig> servers;
    std::string error;
    if (!parser.parseFile(filename, servers, error)) {
        std::cerr << "Config error: " << error << std::endl;
        return 1;
    }
    ws::Server server(servers);
    if (!server.initialize(error)) {
        std::cerr << "Server error: " << error << std::endl;
        return 1;
    }
    server.run();
    return 0;
}
