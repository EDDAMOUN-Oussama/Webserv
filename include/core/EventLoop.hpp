#ifndef WS_CORE_EVENTLOOP_HPP
#define WS_CORE_EVENTLOOP_HPP

// REDOUANE owns ALL poll() calls (one event loop for sockets and CGI pipes).
// Oussama uses this indirectly: he provides CGI pipe FDs to Redouane.
// Hassan never calls poll, recv or send; he processes complete byte buffers.

#include <poll.h>
#include <vector>

namespace ws {
class EventLoop {
private:
    std::vector<struct pollfd> fds_;
public:
    bool add(int fd, short events);
    bool update(int fd, short events);
    bool remove(int fd);
    // Exactly one poll call per iteration. Returns number ready, or -1.
    int wait(std::vector<struct pollfd> &ready, int timeoutMs);
};
} // namespace ws
#endif
