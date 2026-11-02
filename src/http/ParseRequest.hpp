#ifndef PARSE_REQUEST_HPP
#define PARSE_REQUEST_HPP

#include <iostream>
#include <string>
#include <cctype>
#include <vector>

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
    std::string body;
};


#endif