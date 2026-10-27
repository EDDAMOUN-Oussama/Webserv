#ifndef WS_SHARED_HTTPTYPES_HPP
#define WS_SHARED_HTTPTYPES_HPP

// SHARED CONTRACT -- HTTP owner: Hassan.
// Redouane passes received bytes to HttpParser and sends serialized responses.
// Oussama reads HttpRequest fields to construct the CGI environment.
// Body is std::string (binary-safe: always use .size(), never strlen()).

#include <string>
#include <vector>

namespace ws {

struct HttpHeader {
    std::string name;
    std::string value;
};

typedef std::vector<HttpHeader> HeaderList;

struct HttpRequest {
    std::string method;               // GET, POST, DELETE.
    std::string target;               // Original request-target; do not discard query.
    std::string path;                 // Normalized URL path (validated by Hassan).
    std::string query;                // Bytes after '?' in request-target.
    std::string version;              // Example: HTTP/1.1.
    HeaderList headers;
    std::string body;                 // Decoded request body (including unchunking).
    bool keepAlive;

    HttpRequest() : keepAlive(false) {}
};

struct HttpResponse {
    std::string version;
    int statusCode;
    HeaderList headers;
    std::string body;
    bool closeConnection;

    HttpResponse()
        : version("HTTP/1.1"), statusCode(200), closeConnection(true) {}
};

enum ParseStatus {
    PARSE_NEED_MORE, // Need more bytes; Redouane keeps reading when ready.
    PARSE_COMPLETE,  // Hassan's parser finished exactly one request.
    PARSE_INVALID    // Invalid/malformed request; create an HTTP error.
};

} // namespace ws
#endif
