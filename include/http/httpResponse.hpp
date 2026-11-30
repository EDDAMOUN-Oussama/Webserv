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

#define IS_DIRECTORY -1

struct Httpresponse
{
    std::string version;
    int statusCode;
    std::string reasonPhrase;
    std::vector<HttpHeader> headers;
    std::string body;
};


#include "cgi/CgiTaskBuilder.hpp"
#include "shared/RequestOutcome.hpp"

RequestOutcome handleResponse(ParsedRequest &req, const ServerConfig &serv,
                              const CgiRequestContext &peer);
RequestOutcome httpError(int code, const ServerConfig &serv);
std::string serializeHttp(const HttpResponse &response);
ParseStatus handleInput(std::string &buffer, const ServerConfig &server,
                        const CgiRequestContext &peer, RequestOutcome &out,
                        size_t &consumed);
#endif
