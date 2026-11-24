#include "config/ConfigParser.hpp"
#include <cassert>
#include <iostream>

int main()
{
    ConfigParser parser;
    std::vector<ServerConfig> servers;
    std::string error;

    assert(parser.parseFile("config/default.conf", servers, error));
    assert(error.empty());
    assert(servers.size() == 2);
    assert(servers[0].host == "127.0.0.1");
    assert(servers[0].port == 8080);
    assert(servers[1].port == 8081);
    assert(servers[0].locations.size() == 3);
    assert(servers[0].locations[2].cgiByExtension[".py"] ==
           "/usr/bin/python3");
    assert(servers[0].locations[1].uploadEnabled);
    std::cout << "PASS: default.conf\n";
}
