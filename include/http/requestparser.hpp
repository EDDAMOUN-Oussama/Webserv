#ifndef REQUESTPARSER_HPP
#define REQUESTPARSER_HPP

#include "httpRequest.hpp"

class RequestParser
{
    private:
        size_t bodyLimit;
        std::string TrimOWS( const std::string &value);
        int checkHeaderNameEquals( std::string &name1, const std::string &name2);
        int countHeader( ParsedRequest &request,  const std::string &name);
        
        public:
        explicit RequestParser(size_t limit = MAX_BODY) : bodyLimit(limit) {}
        HttpHeader  *FindHeader(ParsedRequest &request, const std::string &searchName);
        int ParseRequest(std::string &req, ParsedRequest &request,size_t &pos);
        int  ParseRequestline( std::string &req, HttpRequestLine &line ,size_t &index);
        int ParseRequestHeader( std::string &req,HttpHeader &header,ParsedRequest &request,size_t &pos);
        int IsValidHeaderName(std::string name);
        int ParseHeaders(std::string &req, ParsedRequest &request, size_t &pos);
        int ValidateHeaders(ParsedRequest &request,unsigned long &Length);
        int ParseBody(std::string &req,ParsedRequest &request,size_t &pos, unsigned long &Length);
        int ParseBodyWithChunked(std::string& req,ParsedRequest &request, size_t &pos);
};

#endif
