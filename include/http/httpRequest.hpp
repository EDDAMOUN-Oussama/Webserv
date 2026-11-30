#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <iostream>
#include <string>
#include <cctype>
#include <vector>
#include <cstdlib>
#include <cerrno>
#include <sstream>


#define MAX_BODY 999999999UL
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

#include "shared/HttpTypes.hpp"


struct ParsedRequest
{
    HttpRequestLine requestLine;
    std::vector<HttpHeader> headers;
    std::string port;
    std::string host;
    bool chunked;
    std::string body;

    ParsedRequest() : chunked(false) {}
};
// // 0 = incomplet, 1 = OK, >= 400 = code d'erreur HTTP

#endif
