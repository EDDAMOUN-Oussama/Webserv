#ifndef WS_CORE_CLIENTCONNECTION_HPP
#define WS_CORE_CLIENTCONNECTION_HPP

// REDOUANE owns per-client state and socket lifetimes.
// Hassan supplies HttpParser / HttpResponse types, but NEVER owns socket FDs.
// Oussama's CGI child/pipe context may later be associated with a connection.

#include <cstddef>
#include <string>
#include "http/HttpParser.hpp"

namespace ws {
enum ConnectionState {
    CLIENT_READING,
    CLIENT_PROCESSING,
    CLIENT_WAITING_CGI,
    CLIENT_WRITING,
    CLIENT_CLOSING
};

class ClientConnection {
public:
    int fd;
    ConnectionState state;
    HttpParser parser;
    std::string outputBuffer;
    std::size_t sentBytes;

    explicit ClientConnection(int socketFd);
    // Redouane sets outputBuffer from Hassan's serialized response.
    void prepareResponse(const std::string &serialized);
};
} // namespace ws
#endif
