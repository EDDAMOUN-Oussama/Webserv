#include "http/httpResponse.hpp"
#include "config/Router.hpp"
#include <algorithm>
#include <limits.h>
#include <cstdio>

std::string reasonPhrase(int statusCode)
{
    switch(statusCode)
    {
        case 200:
            return "OK";
        case 201:
            return "Created";
        case 204:
            return "No Content";
        case 301:
            return "Moved Permanently";
        case 302: return "Found";
        case 303: return "See Other";
        case 307: return "Temporary Redirect";
        case 308: return "Permanent Redirect";
        case 504: return "Gateway Timeout";
        case 400:
            return "Bad Request";
        case 403:
            return "Forbidden";
        case 404:
            return "Not Found";
        case 405:
            return "Method Not Allowed";
        case 409:
            return "Conflict";
        case 411:
            return "Length Required";
        case 413:
            return "Content Too Large";
        case 414:
            return "URI Too Long";
        case 431:
            return "Request Header Fields Too Large";
        case 500:
            return "Internal Server Error";
        case 501:
            return "Not Implemented";
        case 502:
            return "Bad Gateway";
        case 505:
            return "HTTP Version Not Supported";
        default:
            return "Unknown Status";
    }
}

void AddHeader(Httpresponse &response, const std::string &name, const std::string &value)
{
    HttpHeader head;
    
    head.name = name;
    head.value = value;

    response.headers.push_back(head);
}
void SetHeader(Httpresponse &response,const std::string &name,const std::string &value)
{
    for(size_t i = 0; i < response.headers.size(); i++)
    {
        if(response.headers[i].name == name)
        {
            response.headers[i].value = value;
            return;
        }
    }
    AddHeader(response, name, value);
}


void SetBody(Httpresponse &response, const std::string &body)
{
    response.body = body;
}


void SetContentLength(Httpresponse &response)
{
    size_t size = response.body.size();
    std::ostringstream oss;

    oss << size;

    std::string sizeConvert = oss.str();
    SetHeader(response,"Content-Length",sizeConvert);

}


std::string BuildResponse(Httpresponse &response)
{
    std::string result = "";
    std::ostringstream oss;

    result.append(response.version);
    result.append(" ");
    oss << response.statusCode;
    result.append(oss.str());
    result.append(" ");
    result.append(response.reasonPhrase);
    result.append("\r\n");


    for(size_t i = 0; i < response.headers.size();i++)
    {
        result.append(response.headers[i].name);
        result.append(": ");
        result.append(response.headers[i].value);
        result.append("\r\n");
    }


    result.append("\r\n");

    result.append(response.body);

    return result;
}

std::string GetErrorResponse(int Status)
{
    switch(Status)
    {
        case 400:
            return "Bad Request";
        case 403:
            return "Forbidden";
        case 404:
            return "Not Found";
        case 405:
            return "Method Not Allowed";
        case 413:
            return "Content Too Large";
        case 500:
            return "Internal Server Error";
        case 501:
            return "Not Implemented";
        case 502:
            return "Bad Gateway";
        default:
            return "Error";

    }
}
Httpresponse BuildErrorResponse(int statusCode)
{
    Httpresponse response;
    std::ostringstream oss;

    response.version = "HTTP/1.1";
    response.statusCode = statusCode;
    oss << response.statusCode;
    response.reasonPhrase =reasonPhrase(statusCode);
    

    response.body ="<html>\n"
                    "<body>\n"
                    "<h1> "+ oss.str() + " " + response.reasonPhrase +" </h1>\n"
                    "<p> Error.</p>\n"
                    "</body>\n"
                    "</html>\n";

    AddHeader(response,"Content-Type", "text/html");

    SetContentLength(response);
    

    return response;
}

bool NormalizePath(const std::string &path, std::string &normalized)
{
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string part;
    bool isAbsolute = (!path.empty() && path[0] == '/');


    while(std::getline(ss, part, '/'))
    {
        if(part.empty() || part == ".")
            continue;

        if(part == "..")
        {
            if(!parts.empty() && parts.back() != "..")
                parts.pop_back();
            else
            {
                if(isAbsolute)
                    return false;
                parts.push_back("..");
            }
        }
        else{
            parts.push_back(part);
        }
    }

    normalized = "";

    if(isAbsolute)
        normalized ="/";

    for(size_t i = 0; i < parts.size();i++)
    {
        if(i != 0)
            normalized += "/";

        normalized +=parts[i];
    }
    return true;
}


bool SecureFilePath(const std::string &root,const std::string &physicalPath)
{
    std::string normalizedRoot;
    std::string normalizedPhysical;

    if(!NormalizePath(root,normalizedRoot))
        return false;
    
    if(!NormalizePath(physicalPath, normalizedPhysical))
        return false;

    if(normalizedRoot == "/")
        return !normalizedPhysical.empty() && normalizedPhysical[0] == '/';

    if(normalizedPhysical.compare(0,normalizedRoot.size(),normalizedRoot)!=0)
        return false;

    if(normalizedPhysical.size() > normalizedRoot.size())
    {
        if(normalizedPhysical[normalizedRoot.size()] != '/')
            return false;
    }
    return true;
}

std::string GetContentType(const std::string &physicalPath)
{
    size_t pos = physicalPath.find_last_of('.');
    if(pos == std::string::npos)
        return "application/octet-stream";
    std::string extension = physicalPath.substr(pos);
    for(size_t i = 0; i < extension.size(); i++)
        extension[i] = std::tolower(static_cast<unsigned char>(extension[i]));
    if(extension == ".html")
        return "text/html";
    else if(extension == ".css")
        return "text/css";
    else if(extension == ".js")
        return "application/javascript";
    else if(extension == ".jpg" || extension == ".jpeg")
        return "image/jpeg";
    else if(extension == ".png")
        return "image/png";
    else if(extension == ".txt")
        return "text/plain";
    else if(extension == ".gif")
        return "image/gif";
    else if(extension == ".ico")
        return "image/x-icon";
    else if(extension == ".json")
        return "application/json";
    else if(extension == ".pdf")
        return "application/pdf";
    else
        return "application/octet-stream";
}

int CheckFile(std::string &physicalPath)
{
    struct  stat fileinfo;

    if(stat(physicalPath.c_str(),&fileinfo) != 0)
    {
        if(errno == ENOENT)
            return 404;
        if(errno == EACCES)
            return 403;
        if(errno == ENOTDIR)
            return 404;
        return 500;
    }
    if(S_ISDIR(fileinfo.st_mode))
        return (-1);
    if(!S_ISREG(fileinfo.st_mode))
        return 403;
    if(access(physicalPath.c_str(), R_OK) != 0)
        return 403;

    return 200;
}

int ReadFile(const std::string &physicalPath ,std ::string &body)
{
  
    int fd = open(physicalPath.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);

    if (fd == -1)
    {
        if (errno == ELOOP || errno == EACCES || errno == EISDIR)
            return 403;
        if (errno == ENOENT || errno == ENOTDIR)
            return 404;
        return 500;
    }

    char buffer[4096];
    ssize_t bytesRead;

    body.clear();

    while((bytesRead = read(fd,buffer,sizeof(buffer))) != 0)
    {
        if(bytesRead < 0)
        {
            if(errno == EINTR)
                continue;
            close(fd);
            return 500;
        }
        body.append(buffer,bytesRead);
    }

    close(fd);
    return 200;
}

int CheckSymlink(const std::string &path)
{
    int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);

    if(fd == -1)
    {
        if(errno == ELOOP)
            return 1;
        return -1;
    }
    close(fd);
    return 0;
}

bool NoSymlinkInPath(const std::string &root, const std::string &path)
{
    size_t i = 0;

    if(path.compare(0, root.size(), root) == 0)
        i = root.size();

    while(i < path.size())
    {
        i = path.find('/', i + 1);
        if(i == std::string::npos)
            i = path.size();

        std::string prefix = path.substr(0, i);
        int result = CheckSymlink(prefix);
        if(result == 1)
            return false;
        if(result == -1)
        {
            if(errno == ENOENT || errno == ENOTDIR)
                return true;
            if(errno == EACCES)
                return false;
        }
    }
    return true;
}


std::string HtmlEscape(const std::string &str)
{
    std::string result;

    for (size_t i = 0; i < str.size(); i++)
    {
        switch (str[i])
        {
            case '&':
                result += "&amp;";
                break;
            case '<':
                result += "&lt;";
                break;
            case '>':
                result += "&gt;";
                break;
            case '"':
                result += "&quot;";
                break;
            case '\'':
                result += "&#39;";
                break;
            default:
                result += str[i];
        }
    }
    return result;
}

std::string UrlEncode(const std::string &name)
{
    std::string result;
    const char *hex = "0123456789ABCDEF";

    for (size_t i = 0; i < name.size(); i++)
    {
        unsigned char c = name[i];

        if ((c >= 'A' && c <= 'Z')
            || (c >= 'a' && c <= 'z')
            || (c >= '0' && c <= '9')
            || c == '-' || c == '_' || c == '.' || c == '~')
        {
            result += c;
        }
        else
        {
            result += '%';
            result += hex[c / 16];
            result += hex[c % 16];
        }
    }

    return result;
}

std::string GenerateAutoindex(const std::string &physicalPath,const std::string &displayPath)
{
    DIR *dir = opendir(physicalPath.c_str());

    if(dir == NULL)
        return "";

    std::ostringstream html;

    html << "<html>\n";
    html << "<head><title>Index of " << HtmlEscape(displayPath) <<"</title></head>";
    html << "<body>\n";
    html << "<h1>Index of " << HtmlEscape(displayPath) << "</h1>\n";
    html << "<ul>\n";

    struct dirent *entry;

    while((entry = readdir(dir))!= NULL)
    {
        std::string name = entry->d_name;

        if(name == "." || name == "..")
            continue;
        std::string safeName = HtmlEscape(name);
        std::string encodeName = UrlEncode(name);
        html << "<li><a href=\"" << encodeName << "\">";
        html << safeName;
        html <<"</a></li>\n";
    }

    html << "</ul>\n";
    html << "</body>\n";
    html << "</html>\n";

    closedir(dir);

    return html.str();

}
int HexValue(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';

    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;

    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;

    return -1;
}

bool UrlDecode(const std::string &path, std::string &decoded)
{
    decoded.clear();
    for(size_t i  = 0; i < path.size();i++)
    {
        if(path[i] != '%')
            decoded += path[i];
        else
        {
            if(i + 2 >= path.size())
                return false;
            int high = HexValue(path[i+1]);
            int low = HexValue(path[i+2]);

            if(high == -1 || low == -1)
                return false;

            char c = static_cast<char>(high * 16 + low);
            if(c == '\0')
                return false;

            decoded += c;
            i+=2;
                

        }
    }
    return true;
}

std::string SafeRedirectPath(const std::string &rawPath)
{
    size_t i = 0;
    while(i < rawPath.size() && (rawPath[i] == '/' || rawPath[i] == '\\'))
        i++;

    return "/" + rawPath.substr(i);
}


static Httpresponse BuildGetResponse(const LocationConfig &loc,
    const HttpRequestLine &request, const std::string &decodedPath,
    const std::string &rawPath) 
{
    Httpresponse response;
    std::string body;
    
    const std::string &root = loc.root;
    std::string physicalPath;
    Router().buildFilePath(loc, decodedPath, physicalPath);
    if(physicalPath.empty())
        return BuildErrorResponse(403);

    if(!SecureFilePath(root, physicalPath))
        return BuildErrorResponse(403);

    if(!NoSymlinkInPath(root,physicalPath))
        return BuildErrorResponse(403);

    int status = CheckFile(physicalPath);
    
    if(status == -1)
    {   
        if(rawPath.empty() || rawPath[rawPath.size() - 1] != '/')
        {

            response.version = "HTTP/1.1";
            response.statusCode = 301;
            response.reasonPhrase = reasonPhrase(301);

            std::string newLocation = SafeRedirectPath(rawPath) + "/";

            if(!request.Query.empty())
                newLocation += "?" + request.Query;

            AddHeader(response, "Location", newLocation);
            SetBody(response, "");
            SetContentLength(response);

            return response;

        }
        std::string directoryPath = physicalPath;
        if(directoryPath[directoryPath.size() - 1] != '/')
            directoryPath += "/";

        std::string indexPath = directoryPath + loc.indexFile;

        if(!SecureFilePath(root, indexPath) || !NoSymlinkInPath(root, indexPath))
            return BuildErrorResponse(403);

        status = CheckFile(indexPath);

        if(status == 200)
            physicalPath = indexPath;
        else if(status == 404)
        {
            if(!loc.autoIndex)
                return BuildErrorResponse(403);
        
            body = GenerateAutoindex(directoryPath, decodedPath);
            if(body.empty())
                return BuildErrorResponse(403);
        
                    
            response.version ="HTTP/1.1";
            response.statusCode =200;
            response.reasonPhrase = reasonPhrase(200);
        
            SetBody(response, body);
            AddHeader(response, "Content-Type", "text/html");
            SetContentLength(response);
        
            return response;
        }
        else if (status == -1)
            return BuildErrorResponse(403);
        else
            return BuildErrorResponse(status);
    }
    else if(status != 200)
        return BuildErrorResponse(status);

    int statusReadFile = ReadFile(physicalPath,body);
    if(statusReadFile != 200)
        return BuildErrorResponse(statusReadFile);

    response.version = "HTTP/1.1";
    response.statusCode = 200;
    response.reasonPhrase = reasonPhrase(200);

    SetBody(response, body);
    AddHeader(response,"Content-Type", GetContentType(physicalPath));
    SetContentLength(response);
    
    return response;

}


int CheckUploadDirectory(const std::string &parentPath)
{
    struct stat Directoryinfo;

    if(stat(parentPath.c_str(), &Directoryinfo)!= 0)
        return 500;
    if(!S_ISDIR(Directoryinfo.st_mode))
        return 403;

    if(access(parentPath.c_str(), W_OK) != 0)
        return 403;

    return 200;
}                                                                                               


int CreateUploadFile(std::string &filePath, int &fd)
{
    int filed = open(filePath.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
    if(filed == -1)
    {
        if(errno == EEXIST)
            return 409;
        if(errno == EACCES || errno == ELOOP || errno == EPERM)
            return 403;
        if(errno == ENOENT || errno == ENOTDIR)
            return 404;
        return 500;
    }
    
    fd = filed;
    return 201;
}

int WriteUploadFile(int &fd, std::string &body)
{
    size_t pos = 0;
    ssize_t bytes;
    while(pos < body.size())
    {
        bytes = write(fd,body.c_str() + pos, body.size() - pos);
        if(bytes == -1)
        {
            if(errno == EINTR)
                continue;
            return -1;
        }
        if(bytes == 0)
            return -1;

        pos +=  static_cast<size_t>(bytes);
    }
    return 1;
}

int CloseUploadFile(int &fd)
{
    
    if(fd == -1)
        return -1;
    int closeResult = close(fd);
    fd = -1;

    if(closeResult == -1)
        return -1;

    return 1;
}
bool isPathInsideLocation(std::string &path, std::string &location)
{
    if(location.empty())
        return false;
    if(path.compare(0,location.size(),location)!= 0)
        return false;
    if(path.size() == location.size())
        return true;
    if(location[location.size() - 1] == '/')
        return true;

    return path[location.size()] == '/';
}

bool HasDotSegment(const std::string &path)
{
    size_t start = 0;
    size_t end;
    std::string segment;

    while(start < path.size())
    {
        end = path.find('/', start);

        if(end == std::string::npos)
            end = path.size();

        segment = path.substr(start, end - start);

        if(segment == "." || segment == "..")
            return true;

        start = end + 1;
    }
    return false;
}

static Httpresponse BuildPostResponse(ParsedRequest &request, const LocationConfig &loc,
    const std::string &path)
{

    const std::string &upload_store = loc.uploadDirectory;
    const std::string &location = loc.path;
    RequestParser parser;
    if(request.requestLine.Method != "POST")
    {
        Httpresponse notAllowed = BuildErrorResponse(405);
        SetHeader(notAllowed, "Allow", "POST");
        return notAllowed;
    }
        

    HttpHeader *ContentType = parser.FindHeader(request,"Content-Type");
    if(ContentType == NULL)
        return BuildErrorResponse(400);
    if(ContentType->value.find("multipart/form-data")!=std::string::npos)
        return BuildErrorResponse(501);

    if(path == location)
        return BuildErrorResponse(400);

    size_t pos = path.find_last_of('/');
    if(pos == std::string::npos || pos == path.size() - 1)
        return BuildErrorResponse(400);
    std::string filename = path.substr(pos + 1);
    
    if(filename.empty() || filename.find('/') != std::string::npos 
         || filename.find('\\') != std::string::npos 
         || filename == "." || filename =="..")
                return BuildErrorResponse(400);
    if(filename[0] == '.')
        return BuildErrorResponse(400);

    for(size_t i = 0; i < filename.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(filename[i]);
        if(c < 32 || c == 127)
            return BuildErrorResponse(400);
    }

    int status = CheckUploadDirectory(upload_store);
    if(status != 200)
        return BuildErrorResponse(status);

    std::string filePath  = upload_store;
    if(filePath.empty() || filePath[filePath.size() - 1] != '/')
        filePath += '/';
    filePath += filename;

    if (!NoSymlinkInPath("", upload_store))
        return BuildErrorResponse(403);

    
    int fd  = -1;
    status = CreateUploadFile(filePath,fd);
    if(status != 201)
        return BuildErrorResponse(status);

    status = WriteUploadFile(fd,request.body);
    if(status != 1)
    {
        CloseUploadFile(fd);
        std::remove(filePath.c_str());
        return BuildErrorResponse(500);
    }
    status = CloseUploadFile(fd);
    if(status == -1)
    {

        std::remove(filePath.c_str());
        return BuildErrorResponse(500);
    }
    
    Httpresponse response;
    response.version ="HTTP/1.1";
    response.statusCode = 201;
    response.reasonPhrase = reasonPhrase(201);

    AddHeader(response,"Location",request.requestLine.path);
    AddHeader(response,"Content-Type","text/plain");
    SetBody(response,"File Uploaded successfully");
    SetContentLength(response);

    return response;
}


static Httpresponse BuildDeleteResponse(HttpRequestLine &req, const LocationConfig &loc,
    const std::string &pathDecoded)
{
    if(req.Method !="DELETE")
    {
        Httpresponse notAllowed = BuildErrorResponse(405);
        SetHeader(notAllowed,"Allow","DELETE");
        return notAllowed;
    }
    const std::string &root = loc.root;
    std::string pathphysique;
    Router().buildFilePath(loc, pathDecoded, pathphysique);
    if(pathphysique.empty())
        return BuildErrorResponse(403);

    if(!SecureFilePath(root,pathphysique))
        return BuildErrorResponse(403);
    if(!NoSymlinkInPath(root,pathphysique))
        return BuildErrorResponse(403);

    int statusFile = CheckFile(pathphysique);

    if(statusFile == -1)
        return BuildErrorResponse(403);
    if(statusFile != 200)
        return BuildErrorResponse(statusFile);

    std::string parent;
    size_t pos = pathphysique.find_last_of('/');
    if(pos == std::string::npos)
        parent = ".";
    else if(pos == 0)
        parent = "/";
    else
        parent = pathphysique.substr(0,pos);

    if(access(parent.c_str(), W_OK) != 0)
        return BuildErrorResponse(403);

    if(std::remove(pathphysique.c_str()) != 0)
    {
        if(errno == EACCES || errno == EPERM || errno == EROFS)
            return BuildErrorResponse(403);
        if(errno == ENOENT || errno == ENOTDIR)
            return BuildErrorResponse(404);
        return BuildErrorResponse(500);
    }

    Httpresponse response;
    response.version ="HTTP/1.1";
    response.statusCode = 204;
    response.reasonPhrase = reasonPhrase(204);
    return response;
       
}

static RequestOutcome immediate(Httpresponse local, const ServerConfig &server)
{
    std::map<int, std::string>::const_iterator page =
        server.errorPages.find(local.statusCode);
    std::string body;
    std::string filename = page == server.errorPages.end() ? "" : page->second;
    if (local.statusCode >= 400 && page != server.errorPages.end()
        && CheckFile(filename) == 200 && ReadFile(filename, body) == 200) {
        SetBody(local, body);
        SetHeader(local, "Content-Type", GetContentType(page->second));
    }
    RequestOutcome out;
    out.kind = OUTCOME_RESPONSE;
    out.response.version = local.version;
    out.response.statusCode = local.statusCode;
    out.response.headers = local.headers;
    out.response.body = local.body;
    out.response.closeConnection = true;
    return out;
}

RequestOutcome httpError(int code, const ServerConfig &serv)
{
    return immediate(BuildErrorResponse(code), serv);
}

std::string serializeHttp(const HttpResponse &shared)
{
    Httpresponse wire;
    wire.version = shared.version;
    wire.statusCode = shared.statusCode;
    wire.reasonPhrase = reasonPhrase(shared.statusCode);
    wire.headers = shared.headers;
    wire.body = shared.body;
    if (wire.statusCode == 204 || wire.statusCode == 304 ||
        (wire.statusCode >= 100 && wire.statusCode < 200))
        wire.body.clear();
    else
        SetContentLength(wire);
    SetHeader(wire, "Connection", shared.closeConnection ? "close" : "keep-alive");
    return BuildResponse(wire);
}

static HttpRequest toShared(const ParsedRequest &in, const std::string &path)
{
    HttpRequest out;
    out.method = in.requestLine.Method;
    out.target = in.requestLine.Target;
    out.path = path;
    out.query = in.requestLine.Query;
    out.version = in.requestLine.Version;
    out.headers = in.headers;
    out.body = in.body;
    return out;
}

static bool splitScript(const LocationConfig &loc, const std::string &path,
                        CgiRequestContext &ctx)
{
    size_t start = loc.path.size();
    while (start < path.size()) {
        if (path[start] == '/') { ++start; continue; }
        size_t end = path.find('/', start);
        if (end == std::string::npos) end = path.size();
        std::string part = path.substr(start, end - start);
        size_t dot = part.rfind('.');
        if (dot != std::string::npos && loc.cgiByExtension.count(part.substr(dot))) {
            ctx.scriptName = path.substr(0, end);
            ctx.pathInfo = path.substr(end);
            return true;
        }
        start = end;
    }
    return false;
}

static int resolveScript(const LocationConfig &loc, CgiRequestContext &ctx)
{
    std::string file;
    if (!Router().buildFilePath(loc, ctx.scriptName, file)
        || !NoSymlinkInPath(loc.root, file)) return 403;
    int status = CheckFile(file);
    if (status != 200) return status == IS_DIRECTORY ? 403 : status;
    char root[PATH_MAX], script[PATH_MAX];
    if (!realpath(loc.root.c_str(), root) || !realpath(file.c_str(), script))
        return 500;
    if (!SecureFilePath(root, script)) return 403;
    ctx.scriptPath = script;
    return 200;
}

static std::string allowList(const LocationConfig &loc)
{
    std::string value;
    for (size_t i = 0; i < loc.methods.size(); ++i) {
        if (i) value += ", ";
        value += loc.methods[i];
    }
    return value;
}

RequestOutcome handleResponse(ParsedRequest &req, const ServerConfig &serv,
                              const CgiRequestContext &peer)
{
    const HttpRequestLine &line = req.requestLine;
    std::string path;
    if (!UrlDecode(line.path, path)) return httpError(400, serv);
    for (size_t i = 0; i < path.size(); ++i) {
        unsigned char c = path[i];
        if (c < 32 || c == 127 || c == '\\') return httpError(400, serv);
    }
    size_t doubleSlash;
    while ((doubleSlash = path.find("//")) != std::string::npos)
        path.erase(doubleSlash, 1);
    if (HasDotSegment(path)) return httpError(403, serv);
    const LocationConfig *loc = Router().matchLocation(serv, path);
    if (!loc) return httpError(404, serv);
    if (req.body.size() > serv.maxBodySize) return httpError(413, serv);
    if (std::find(loc->methods.begin(), loc->methods.end(), line.Method)
        == loc->methods.end()) {
        Httpresponse e = BuildErrorResponse(405);
        SetHeader(e, "Allow", allowList(*loc));
        return immediate(e, serv);
    }
    if (loc->redirectStatus) {
        Httpresponse redir;
        redir.version = line.Version;
        redir.statusCode = loc->redirectStatus;
        AddHeader(redir, "Location", loc->redirectTarget);
        return immediate(redir, serv);
    }
    CgiRequestContext ctx = peer;
    std::string route = path;
    bool cgi = splitScript(*loc, path, ctx);
    if (!cgi && line.Method == "GET" && path[path.size()-1] == '/') {
        if (loc->indexFile.empty() || loc->indexFile.find('/') != std::string::npos
            || HasDotSegment(loc->indexFile)) return httpError(500, serv);
        route += loc->indexFile;
        cgi = splitScript(*loc, route, ctx);
    }
    if (line.Method != "DELETE" && cgi) {
        int status = resolveScript(*loc, ctx);
        if (status == 404 && route != path)
            return immediate(BuildGetResponse(*loc, line, path, line.path), serv);
        if (status != 200) return httpError(status, serv);
        RequestOutcome out;
        std::string error;
        ctx.serverName = req.host;
        if (!CgiTaskBuilder().build(toShared(req, route), serv, *loc,
                                    ctx, out.cgiTask, error))
            return httpError(500, serv);
        out.kind = OUTCOME_CGI;
        return out;
    }
    if (line.Method == "GET")
        return immediate(BuildGetResponse(*loc, line, path, line.path), serv);
    if (line.Method == "DELETE")
        return immediate(BuildDeleteResponse(req.requestLine, *loc, path), serv);
    if (!loc->uploadEnabled) return httpError(403, serv);
    return immediate(BuildPostResponse(req, *loc, path), serv);
}

ParseStatus handleInput(std::string &buffer, const ServerConfig &server,
                        const CgiRequestContext &peer, RequestOutcome &out,
                        size_t &consumed)
{
    ParsedRequest req;
    size_t end = 0;
    consumed = 0;
    int rc = RequestParser(server.maxBodySize).ParseRequest(buffer, req, end);
    if (rc == 0) return PARSE_NEED_MORE;
    if (rc != 1) {
        out = httpError(rc, server);
        return PARSE_INVALID;
    }
    consumed = end;
    out = handleResponse(req, server, peer);
    return PARSE_COMPLETE;
}
