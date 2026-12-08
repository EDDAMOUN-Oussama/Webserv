#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <iostream>
#include <string>
#include <cctype>
#include <vector>
#include <cstdlib>
#include <cerrno>
#include <sstream>
#include "../shared/ConfigTypes.hpp"


#define MAX_REQUEST_LINE 8192UL
#define MAX_HEADERS 16384UL

struct HttpRequestLine
{
    std::string Method;
    std::string Target;
    std::string path;
    std::string Query;
    std::string Version;
};

struct HttpHeader
{
    std::string name;
    std::string value;
};


struct HttpRequest
{
    HttpRequestLine requestLine;
    std::vector<HttpHeader> headers;
    std::string port;
    std::string host;
    bool chunked;
    std::string body;

    HttpRequest() : chunked(false) {}
};

#endif
