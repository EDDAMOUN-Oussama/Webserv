#include "../../include/core/Server.hpp"
#include <csignal>

int main()
{
    signal(SIGPIPE, SIG_IGN);   // don't forget it, it moved out of the old main

    std::vector<int> ports;
    ports.push_back(8080);
    ports.push_back(8081);
    ports.push_back(9000);

    Server server(ports);
    if (!server.init())
        return 1;
    server.run();
    return 0;
}
