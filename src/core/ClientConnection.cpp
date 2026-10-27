#include "core/ClientConnection.hpp"

namespace ws {
ClientConnection::ClientConnection(int socketFd)
    : fd(socketFd), state(CLIENT_READING), sentBytes(0) {}

void ClientConnection::prepareResponse(const std::string &serialized)
{
    // REDOUANE: on POLLOUT send from [sentBytes..end); handle partial send.
    outputBuffer = serialized;
    sentBytes = 0;
    state = CLIENT_WRITING;
}
} // namespace ws
