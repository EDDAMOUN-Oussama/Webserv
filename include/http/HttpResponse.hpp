#ifndef WS_HTTP_HTTPRESPONSE_HPP
#define WS_HTTP_HTTPRESPONSE_HPP

// HASSAN owns HTTP response wire format and status codes.
// Input: HttpResponse; output: binary-safe bytes ready for Redouane's POLLOUT.
// Oussama's CGI output must first be converted into HttpResponse.

#include <string>
#include "shared/HttpTypes.hpp"

namespace ws {
class HttpResponseWriter {
public:
    static std::string serialize(const HttpResponse &response);
};
} // namespace ws
#endif
