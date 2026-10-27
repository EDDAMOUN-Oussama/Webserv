#include "http/HttpResponse.hpp"
#include <cctype>
#include <sstream>

namespace {
std::string lower(const std::string &s)
{
    std::string copy = s;
    for (std::size_t i = 0; i < copy.size(); ++i)
        copy[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(copy[i])));
    return copy;
}

const char *reasonFor(int status)
{
    switch (status) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 301: return "Moved Permanently";
        case 302: return "Found";
        case 400: return "Bad Request";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 413: return "Content Too Large";
        case 500: return "Internal Server Error";
        case 501: return "Not Implemented";
        case 502: return "Bad Gateway";
        case 504: return "Gateway Timeout";
        default: return "Unknown";
    }
}
} // anonymous namespace

namespace ws {
std::string HttpResponseWriter::serialize(const HttpResponse &response)
{
    // HASSAN: simple baseline for fixed-size responses. Extend for response
    // framing, status codes without bodies, and special CGI cases as needed.
    std::ostringstream out;
    out << response.version << " " << response.statusCode << " "
        << reasonFor(response.statusCode) << "\r\n";
    for (std::size_t i = 0; i < response.headers.size(); ++i) {
        const HttpHeader &header = response.headers[i];
        const std::string name = lower(header.name);
        if (name == "content-length" || name == "connection")
            continue; // This writer provides exactly one of each below.
        out << header.name << ": " << header.value << "\r\n";
    }
    out << "Content-Length: " << response.body.size() << "\r\n";
    out << "Connection: " << (response.closeConnection ? "close" : "keep-alive") << "\r\n";
    out << "\r\n";
    return out.str() + response.body;
}
} // namespace ws
