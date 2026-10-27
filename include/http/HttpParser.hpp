#ifndef WS_HTTP_HTTPPARSER_HPP
#define WS_HTTP_HTTPPARSER_HPP

// HASSAN owns incremental parsing of HTTP request-line, headers, bodies.
// Redouane creates one HttpParser per client and feeds ONLY bytes from POLLIN.
// Output: PARSE_NEED_MORE, PARSE_COMPLETE (getRequest), or PARSE_INVALID.
// Must handle split headers/bodies, Content-Length and chunked bodies safely.

#include <cstddef>
#include <string>
#include "shared/HttpTypes.hpp"

namespace ws {
class HttpParser {
private:
    std::string buffer_;
    HttpRequest request_;
public:
    HttpParser();
    ParseStatus feed(const char *data, std::size_t length, std::size_t maxBodySize);
    const HttpRequest &getRequest() const;
    void reset();
};
} // namespace ws
#endif
