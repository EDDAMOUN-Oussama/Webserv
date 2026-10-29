#ifndef PARSE_REQUEST_HPP
#define PARSE_REQUEST_HPP

#include <iostream>
#include <string>


struct HttpRequestLine
{
    std::string Method;
    std::string Target;
    std::string path;
    std::string Query;
    std::string Version;
};

struct ParseHeaders
{
    std::string host;
    std::string content_type;
    int content_length;
    std::string connection;
};


#endif