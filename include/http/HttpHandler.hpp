#ifndef WS_HTTP_HTTPHANDLER_HPP
#define WS_HTTP_HTTPHANDLER_HPP

// HASSAN owns GET/POST/DELETE, static files, redirects, errors, uploads.
// Redouane calls handle() after parser completes; Oussama provides route config.
// Input: request + matched server/location. Output: response OR CGI task.
// handle() MUST NOT wait for CGI or perform network socket I/O.

#include "shared/ConfigTypes.hpp"
#include "shared/RequestOutcome.hpp"

namespace ws {
class HttpHandler {
public:
    RequestOutcome handle(const HttpRequest &request,
                          const ServerConfig &server,
                          const LocationConfig *location) const;
};
} // namespace ws
#endif
