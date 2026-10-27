#include "core/Server.hpp"

namespace ws {
Server::Server(const std::vector<ServerConfig> &configs)
    : configs_(configs) {}

bool Server::initialize(std::string &error)
{
    // REDOUANE TODO: create non-blocking listen sockets for ALL interfaces/ports,
    // register them in eventLoop_, and keep their lifetimes under control.
    // Do not add a second poll loop for CGI or individual clients.
    error = "scaffold only: Redouane must implement Server::initialize";
    return false;
}

void Server::run()
{
    // REDOUANE TODO: one loop:
    //   1. eventLoop_.wait() for all listening sockets, clients and CGI pipes.
    //   2. accept/read/write ONLY if that FD had poll readiness.
    //   3. feed bytes to Hassan's HttpParser, dispatch completed requests.
    //   4. launch Oussama's CgiTask asynchronously and register pipe FDs.
    //   5. close stale clients, manage timeouts and release resources.
}
} // namespace ws
