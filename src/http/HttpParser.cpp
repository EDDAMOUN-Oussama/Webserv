#include "http/HttpParser.hpp"

namespace ws {
HttpParser::HttpParser() {}

ParseStatus HttpParser::feed(const char *data, std::size_t length,
                             std::size_t maxBodySize)
{
    // HASSAN TODO: implement a real HTTP/1.x state machine. The starter MUST
    // NOT falsely report PARSE_COMPLETE on data that has not been parsed.
    // Preserve bytes across recv calls, enforce header/body limits, dechunk
    // bodies before CGI, and retain extra bytes for a next request if needed.
    (void)maxBodySize;
    if (data != NULL && length != 0)
        buffer_.append(data, length);
    return PARSE_NEED_MORE;
}

const HttpRequest &HttpParser::getRequest() const
{
    return request_;
}

void HttpParser::reset()
{
    // HASSAN TODO: future keep-alive/pipelining must preserve unused bytes.
    buffer_.clear();
    request_ = HttpRequest();
}
} // namespace ws
