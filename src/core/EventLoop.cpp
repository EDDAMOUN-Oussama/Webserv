#include "core/EventLoop.hpp"

namespace ws {
bool EventLoop::add(int fd, short events)
{
    if (fd < 0)
        return false;
    for (std::size_t i = 0; i < fds_.size(); ++i)
        if (fds_[i].fd == fd)
            return false;
    struct pollfd descriptor;
    descriptor.fd = fd;
    descriptor.events = events;
    descriptor.revents = 0;
    fds_.push_back(descriptor);
    return true;
}

bool EventLoop::update(int fd, short events)
{
    for (std::size_t i = 0; i < fds_.size(); ++i) {
        if (fds_[i].fd == fd) {
            fds_[i].events = events;
            return true;
        }
    }
    return false;
}

bool EventLoop::remove(int fd)
{
    for (std::size_t i = 0; i < fds_.size(); ++i) {
        if (fds_[i].fd == fd) {
            fds_.erase(fds_.begin() + i);
            return true;
        }
    }
    return false;
}

int EventLoop::wait(std::vector<struct pollfd> &ready, int timeoutMs)
{
    // REDOUANE: this is the ONLY poll() site in the project.
    // Socket/pipe read or write must be performed only on ready descriptors.
    ready.clear();
    if (fds_.empty())
        return 0;
    int count = ::poll(&fds_[0], static_cast<nfds_t>(fds_.size()), timeoutMs);
    if (count <= 0)
        return count;
    for (std::size_t i = 0; i < fds_.size(); ++i) {
        if (fds_[i].revents != 0)
            ready.push_back(fds_[i]);
    }
    return count;
}
} // namespace ws
