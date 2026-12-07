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
#include "../shared/CgiTypes.hpp"
#include "../cgi/CgiTaskBuilder.hpp"

class SessionManager;

struct Httpresponse
{
    std::string version;
    int statusCode;
    std::string reasonPhrase;
    std::vector<HttpHeader> headers;
    std::string body;
};
bool GetAbsolutePath(const std::string &path, std::string &absolutePath);
/*this is the first of changed*/
Httpresponse BuildCgiResponse(const std::string &output,ServerConfig &serv);
/*this is the end of changed*/
// j'ajoute parametre session
Httpresponse handleResponse(int &status, HttpRequest &req, ServerConfig &serv, SessionManager &sessions);
Httpresponse BuildGetResponse(LocationConfig &location,HttpRequestLine &request,ServerConfig &serv);
std::string BuildResponse(Httpresponse &response);
std::string GenerateAutoindex(const std::string &physicalPath);
Httpresponse BuildPostResponse(HttpRequest &request, std::string &upload_store,std::string &location,ServerConfig &serv);
Httpresponse BuildErrorResponse(int statusCode,ServerConfig &serv);
std::string reasonPhrase(int statusCode);
int ReadFile(const std::string &physicalPath ,std ::string &body);
std::string GetFilePath(std::string &root,std::string &location,HttpRequestLine &requestpath);
bool NormalizePath(const std::string &path, std::string &normalized);
void AddHeader(Httpresponse &response, const std::string &name, const std::string &value);
void SetContentLength(Httpresponse &response);
void SetBody(Httpresponse &response, const std::string &body);
bool SecureFilePath(const std::string &root,const std::string &physicalPath);
int CheckFile(std::string &physicalPath);
bool NoSymlinkInPath(const std::string &root, const std::string &path);
bool UrlDecode(const std::string &path, std::string &decoded);
LocationConfig *selectlocation(std::string &path,ServerConfig &serv);
std::string TrimOWS( const std::string &value);
bool prepareCgi(const HttpRequest &req, ServerConfig &srv,
                CgiRequestContext &cont,LocationConfig &Lconf);
bool GetAbsolutePath(const std::string &path, std::string &absolutePath);
// session:
Httpresponse handleResponse(int &status, HttpRequest &req,
    ServerConfig &serv,SessionManager &sessions);
#endif