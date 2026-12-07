#ifndef REQUESTPARSER_HPP
#define REQUESTPARSER_HPP

#include "httpRequest.hpp"
/*this is the first of changed*/

class ChunkProgress
{
public:
    std::size_t cursor;
    std::string body;
    ChunkProgress() : cursor(0) {}
};
/*this is the end of changed*/

class RequestParser
{
    public:
        int checkHeaderNameEquals( std::string &name1, const std::string &name2);
        int countHeader( HttpRequest &request,  const std::string &name);
        std::string TrimOWS( const std::string &value);
        HttpHeader  *FindHeader(HttpRequest &request, const std::string &searchName);
/*this is the first of changed*/
        int ParseRequest(std::string &req, HttpRequest &request,size_t &pos,ServerConfig &serv, ChunkProgress *progress = NULL);
/*this is the end of changed*/
        int  ParseRequestline( std::string &req, HttpRequestLine &line ,size_t &index);
        int ParseRequestHeader( std::string &req,HttpHeader &header,HttpRequest &request,size_t &pos);
        int IsValidHeaderName(std::string name);
        int ParseHeaders(std::string &req, HttpRequest &request, size_t &pos);
        int ValidateHeaders(HttpRequest &request,unsigned long &Length,ServerConfig &serv);
        int ParseBody(std::string &req,HttpRequest &request,size_t &pos, unsigned long &Length);
/*this is the first of changed*/
        int ParseBodyWithChunked(std::string& req,HttpRequest &request, size_t &pos,ServerConfig &serv, ChunkProgress *progress = NULL);
/*this is the end of changed*/
};

#endif
