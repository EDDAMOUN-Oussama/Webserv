#ifndef REQUESTPARSER_HPP
#define REQUESTPARSER_HPP

#include "httpRequest.hpp"

class ChunkProgress
{
public:
    std::size_t cursor;
    std::string body;
    ChunkProgress() : cursor(0) {}
};

class RequestParser
{
    public:
        int checkHeaderNameEquals( std::string &name1, const std::string &name2);
        int countHeader( HttpRequest &request,  const std::string &name);
        std::string TrimOWS( const std::string &value);
        HttpHeader  *FindHeader(HttpRequest &request, const std::string &searchName);
        int ParseRequest(std::string &req, HttpRequest &request,size_t &pos,ServerConfig &serv, ChunkProgress *progress = NULL);
        int  ParseRequestline( std::string &req, HttpRequestLine &line ,size_t &index);
        int ParseRequestHeader( std::string &req,HttpHeader &header,HttpRequest &request,size_t &pos);
        int IsValidHeaderName(std::string name);
        int ParseHeaders(std::string &req, HttpRequest &request, size_t &pos);
        int ValidateHeaders(HttpRequest &request,unsigned long &Length,ServerConfig &serv);
        int ParseBody(std::string &req,HttpRequest &request,size_t &pos, unsigned long &Length);
        int ParseBodyWithChunked(std::string& req,HttpRequest &request, size_t &pos,ServerConfig &serv, ChunkProgress *progress = NULL);
};

#endif
