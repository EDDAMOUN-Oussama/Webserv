#ifndef HTTPRESPONSE_HTTP
#define HTTPRESPONSE_HTTP

#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include <fstream>
#include <stdlib.h>
#include <string>
#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include "httpRequest.hpp"
#include "requestparser.hpp"
#include "../shared/ConfigTypes.hpp"

struct Httpresponse
{
    std::string version;
    int statusCode;
    std::string reasonPhrase;
    std::vector<HttpHeader> headers;
    std::string body;
};

Httpresponse BuildCgiResponse(std::string &output);
Httpresponse handleResponse(int &status, HttpRequest &req,ServerConfig &serv);
Httpresponse BuildGetResponse(std::string &root, std::string &location,HttpRequestLine & request, bool autoindex); 
std::string BuildResponse(Httpresponse &response);
std::string GenerateAutoindex(const std::string &physicalPath);
Httpresponse BuildPostResponse(HttpRequest &request, std::string &upload_store,std::string &location);
Httpresponse BuildErrorResponse(int statusCode);
std::string reasonPhrase(int statusCode);
void AddHeader(Httpresponse &response, const std::string &name, const std::string &value);
void SetContentLength(Httpresponse &response);
void SetBody(Httpresponse &response, const std::string &body);
#endif