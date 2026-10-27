#ifndef WS_CORE_SERVER_HPP
#define WS_CORE_SERVER_HPP

// REDOUANE owns the server lifecycle: socket/bind/listen/accept/poll/read/write.
// Input: ConfigParser output from Oussama.
// On completed requests: ask Hassan's HttpHandler for RequestOutcome.
// On CGI outcome: ask Oussama's CgiManager, monitor child pipes in EventLoop.

#include <string>
#include <vector>
#include "shared/ConfigTypes.hpp"
#include "core/EventLoop.hpp"

namespace ws {
class Server {
private:
    std::vector<ServerConfig> configs_;
    EventLoop eventLoop_;
public:
    explicit Server(const std::vector<ServerConfig> &configs);
    bool initialize(std::string &error);
    void run();
};
} // namespace ws
#endif
