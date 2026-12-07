#include "../../include/http/httpResponse.hpp"
#include "../../include/shared/ConfigTypes.hpp"
#include "../../include/session/session.hpp"
#include <algorithm>
std::string reasonPhrase(int statusCode)
{
    switch (statusCode)
    {
    case 200:
        return "OK";
    case 201:
        return "Created";
    case 204:
        return "No Content";
    case 301:
        return "Moved Permanently";
    /*this is the first of changed*/
    case 302:
        return "Found";
    case 303:
        return "See Other";
    case 307:
        return "Temporary Redirect";
    case 308:
        return "Permanent Redirect";
    case 504:
        return "Gateway Timeout";
    /*this is the end of changed*/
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
void SetHeader(Httpresponse &response, const std::string &name, const std::string &value)
{
    for (size_t i = 0; i < response.headers.size(); i++)
    {
        if (response.headers[i].name == name)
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
    SetHeader(response, "Content-Length", sizeConvert);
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

    for (size_t i = 0; i < response.headers.size(); i++)
    {
        result.append(response.headers[i].name);
        result.append(": ");
        result.append(response.headers[i].value);
        result.append("\r\n");
    }
    result.append("Connection: close\r\n"); // added also
    result.append("\r\n");

    result.append(response.body);

    return result;
}

Httpresponse BuildErrorResponse(int statusCode, ServerConfig &serv)
{
    Httpresponse response;
    std::ostringstream oss;

    response.version = "HTTP/1.1";
    response.statusCode = statusCode;
    response.reasonPhrase = reasonPhrase(statusCode);

    std::map<int, std::string>::iterator it;
    it = serv.errorPages.find(statusCode);

    bool customPageLoaded = false;

    if (it != serv.errorPages.end())
    {
        std::string errorPath = it->second;
        std::string body;

        if (CheckFile(errorPath) == 200)
        {
            if (ReadFile(errorPath, body) == 200)
            {
                response.body = body;
                customPageLoaded = true;
            }
        }
    }

    if (!customPageLoaded)
    {
        oss << statusCode;

        response.body = "<html>\n"
                        "<body>\n"
                        "<h1>" +
                        oss.str() + " " + response.reasonPhrase + "</h1>\n"
                                                                  "<p> Error.</p>\n"
                                                                  "</body>\n"
                                                                  "</html>\n";
    }

    AddHeader(response, "Content-Type", "text/html");

    if (statusCode == 405)
        AddHeader(response, "Allow", "This method not allowed");

    SetContentLength(response);

    return response;
}

/*this is the first of changed*/
bool isPathInsideLocation(std::string &path, std::string &location);
/*this is the end of changed*/
std::string GetFilePath(std::string &root, std::string &location, HttpRequestLine &requestpath)
{
    std::string physicalPath = "";

    /*this is the first of changed*/
    if (root.empty() || !isPathInsideLocation(requestpath.path, location))
        /*this is the end of changed*/
        return "";
    /*this is the first of changed*/
    std::string suffix = requestpath.path.substr(location.size());
    physicalPath = root;
    if (!suffix.empty() && suffix[0] != '/' && root[root.size() - 1] != '/')
        physicalPath += '/';
    physicalPath += suffix;
    /*this is the end of changed*/
    return physicalPath;
}

bool GetAbsolutePath(const std::string &path, std::string &absolutePath)
{
    if (path.empty())
        return false;

    std::string fullPath;

    if (path[0] == '/')
        fullPath = path;
    else
    {
        const char *pwd = std::getenv("PWD");
        if (pwd == NULL || pwd[0] != '/')
            return false;
        fullPath = std::string(pwd) + "/" + path;
    }

    std::string normalized;
    if (!NormalizePath(fullPath, normalized))
        return false;

    absolutePath = normalized;
    return true;
}

bool NormalizePath(const std::string &path, std::string &normalized)
{
    std::vector<std::string> parts;
    std::stringstream ss(path);
    std::string part;
    bool isAbsolute = (!path.empty() && path[0] == '/');

    while (std::getline(ss, part, '/'))
    {
        if (part.empty() || part == ".")
            continue;

        if (part == "..")
        {
            if (!parts.empty() && parts.back() != "..")
                parts.pop_back();
            else
            {
                if (isAbsolute)
                    return false;
                parts.push_back("..");
            }
        }
        else
        {
            parts.push_back(part);
        }
    }

    normalized = "";

    if (isAbsolute)
        normalized = "/";

    for (size_t i = 0; i < parts.size(); i++)
    {
        if (i != 0)
            normalized += "/";

        normalized += parts[i];
    }
    return true;
}

bool SecureFilePath(const std::string &root, const std::string &physicalPath)
{
    std::string normalizedRoot;
    std::string normalizedPhysical;

    if (!NormalizePath(root, normalizedRoot))
        return false;

    if (!NormalizePath(physicalPath, normalizedPhysical))
        return false;

    if (normalizedRoot == "/")
        return !normalizedPhysical.empty() && normalizedPhysical[0] == '/';

    if (normalizedPhysical.compare(0, normalizedRoot.size(), normalizedRoot) != 0)
        return false;

    if (normalizedPhysical.size() > normalizedRoot.size())
    {
        if (normalizedPhysical[normalizedRoot.size()] != '/')
            return false;
    }
    return true;
}

std::string GetContentType(const std::string &physicalPath)
{
    size_t pos = physicalPath.find_last_of('.');
    if (pos == std::string::npos)
        return "application/octet-stream";
    std::string extension = physicalPath.substr(pos);
    for (size_t i = 0; i < extension.size(); i++)
        extension[i] = std::tolower(static_cast<unsigned char>(extension[i]));
    if (extension == ".html")
        return "text/html";
    else if (extension == ".css")
        return "text/css";
    // changed start
    else if (extension == ".mp4")
        return "video/mp4";
    else if (extension == ".webm")
        return "video/webm";
    else if (extension == ".ogg")
        return "video/ogg";
    else if (extension == ".mp3")
        return "audio/mpeg";
    else if (extension == ".svg")
        return "image/svg+xml";
    // changed end
    else if (extension == ".js")
        return "application/javascript";
    else if (extension == ".jpg" || extension == ".jpeg")
        return "image/jpeg";
    else if (extension == ".png")
        return "image/png";
    else if (extension == ".txt")
        return "text/plain";
    else if (extension == ".gif")
        return "image/gif";
    else if (extension == ".ico")
        return "image/x-icon";
    else if (extension == ".json")
        return "application/json";
    else if (extension == ".pdf")
        return "application/pdf";
    else
        return "application/octet-stream";
}

int CheckFile(std::string &physicalPath)
{
    struct stat fileinfo;

    if (stat(physicalPath.c_str(), &fileinfo) != 0)
    {
        if (errno == ENOENT)
            return 404;
        if (errno == EACCES)
            return 403;
        if (errno == ENOTDIR)
            return 404;
        return 500;
    }
    if (S_ISDIR(fileinfo.st_mode))
        return (-1);
    if (!S_ISREG(fileinfo.st_mode))
        return 403;
    if (access(physicalPath.c_str(), R_OK) != 0)
        return 403;

    return 200;
}

int ReadFile(const std::string &physicalPath, std::string &body)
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

    while ((bytesRead = read(fd, buffer, sizeof(buffer))) != 0)
    {
        if (bytesRead < 0)
        {
            /*this is the first of changed*/
            /*this is the end of changed*/
            close(fd);
            return 500;
        }
        body.append(buffer, bytesRead);
    }

    close(fd);
    return 200;
}

int CheckSymlink(std::string &path)
{
    int fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK);

    if (fd == -1)
    {
        if (errno == ELOOP)
            return 1;
        return -1;
    }
    close(fd);
    return 0;
}

bool NoSymlinkInPath(const std::string &root, const std::string &path)
{
    size_t i = 0;

    if (path.compare(0, root.size(), root) == 0)
        i = root.size();

    while (i < path.size())
    {
        i = path.find('/', i + 1);
        if (i == std::string::npos)
            i = path.size();

        std::string prefix = path.substr(0, i);
        int result = CheckSymlink(prefix);
        if (result == 1)
            return false;
        if (result == -1)
        {
            if (errno == ENOENT || errno == ENOTDIR)
                return true;
            if (errno == EACCES)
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

        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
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

std::string GenerateAutoindex(const std::string &physicalPath, const std::string &displayPath)
{
    DIR *dir = opendir(physicalPath.c_str());

    if (dir == NULL)
        return "";

    std::ostringstream html;

    html << "<html>\n";
    html << "<head><title>Index of " << HtmlEscape(displayPath) << "</title></head>";
    html << "<body>\n";
    html << "<h1>Index of " << HtmlEscape(displayPath) << "</h1>\n";
    html << "<ul>\n";

    struct dirent *entry;

    while ((entry = readdir(dir)) != NULL)
    {
        std::string name = entry->d_name;

        if (name == "." || name == "..")
            continue;
        std::string safeName = HtmlEscape(name);
        std::string encodeName = UrlEncode(name);
        html << "<li><a href=\"" << encodeName << "\">";
        html << safeName;
        html << "</a></li>\n";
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
    for (size_t i = 0; i < path.size(); i++)
    {
        if (path[i] != '%')
            decoded += path[i];
        else
        {
            if (i + 2 >= path.size())
                return false;
            int high = HexValue(path[i + 1]);
            int low = HexValue(path[i + 2]);

            if (high == -1 || low == -1)
                return false;

            char c = static_cast<char>(high * 16 + low);
            if (c == '\0')
                return false;

            decoded += c;
            i += 2;
        }
    }
    return true;
}

std::string SafeRedirectPath(const std::string &rawPath)
{
    size_t i = 0;
    while (i < rawPath.size() && (rawPath[i] == '/' || rawPath[i] == '\\'))
        i++;

    return "/" + rawPath.substr(i);
}

Httpresponse BuildGetResponse(LocationConfig *location, HttpRequestLine &request, ServerConfig &serv)
{
    Httpresponse response;
    std::string body;

    std::string rawPath = request.path;
    std::string decodedPath;
    if (!UrlDecode(rawPath, decodedPath))
        return BuildErrorResponse(400, serv);

    HttpRequestLine decodedRequest = request;
    decodedRequest.path = decodedPath;

    std::string physicalPath = GetFilePath(location->root, location->path, decodedRequest);
    if (physicalPath.empty())
        return BuildErrorResponse(403, serv);
    if (!SecureFilePath(location->root, physicalPath))
        return BuildErrorResponse(403, serv);

    if (!NoSymlinkInPath(location->root, physicalPath))
        return BuildErrorResponse(403, serv);

    int status = CheckFile(physicalPath);
    if (status == -1)
    {
        if (rawPath.empty() || rawPath[rawPath.size() - 1] != '/')
        {
            response.version = "HTTP/1.1";
            response.statusCode = 301;
            response.reasonPhrase = reasonPhrase(301);

            std::string newLocation = SafeRedirectPath(rawPath) + "/";

            if (!request.Query.empty())
                newLocation += "?" + request.Query;

            AddHeader(response, "Location", newLocation);
            SetBody(response, "");
            SetContentLength(response);

            return response;
        }
        std::string directoryPath = physicalPath;
        if (directoryPath[directoryPath.size() - 1] != '/')
            directoryPath += "/";

        std::string indexPath = directoryPath + location->indexFile;

        if (!SecureFilePath(location->root, indexPath) || !NoSymlinkInPath(location->root, indexPath))
            return BuildErrorResponse(403, serv);

        /*this is the first of changed*/
        status = location->indexFile.empty() ? 404 : CheckFile(indexPath);
        /*this is the end of changed*/

        if (status == 200)
            physicalPath = indexPath;
        else if (status == 404)
        {
            if (!location->autoIndex)
                return BuildErrorResponse(404, serv);

            body = GenerateAutoindex(directoryPath, decodedPath);
            if (body.empty())
                return BuildErrorResponse(404, serv);

            response.version = "HTTP/1.1";
            response.statusCode = 200;
            response.reasonPhrase = reasonPhrase(200);

            SetBody(response, body);
            AddHeader(response, "Content-Type", "text/html");
            SetContentLength(response);

            return response;
        }
        else if (status == -1)
            return BuildErrorResponse(403, serv);
        else
            return BuildErrorResponse(status, serv);
    }
    else if (status != 200)
        return BuildErrorResponse(status, serv);

    int statusReadFile = ReadFile(physicalPath, body);
    if (statusReadFile != 200)
        return BuildErrorResponse(statusReadFile, serv);

    response.version = "HTTP/1.1";
    response.statusCode = 200;
    response.reasonPhrase = reasonPhrase(200);

    SetBody(response, body);
    AddHeader(response, "Content-Type", GetContentType(physicalPath));
    SetContentLength(response);

    return response;
}

int CheckUploadDirectory(std::string &parentPath)
{
    struct stat Directoryinfo;

    if (stat(parentPath.c_str(), &Directoryinfo) != 0)
        return 500;
    if (!S_ISDIR(Directoryinfo.st_mode))
        return 403;

    if (access(parentPath.c_str(), W_OK) != 0)
        return 403;

    return 200;
}

int CreateUploadFile(std::string &filePath, int &fd)
{
    int filed = open(filePath.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0644);
    if (filed == -1)
    {
        if (errno == EEXIST)
            return 409;
        if (errno == EACCES || errno == ELOOP || errno == EPERM)
            return 403;
        if (errno == ENOENT || errno == ENOTDIR)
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
    while (pos < body.size())
    {
        bytes = write(fd, body.c_str() + pos, body.size() - pos);
        if (bytes == -1)
        {
            /*this is the first of changed*/
            /*this is the end of changed*/
            return -1;
        }
        if (bytes == 0)
            return -1;

        pos += static_cast<size_t>(bytes);
    }
    return 1;
}

int CloseUploadFile(int &fd)
{

    if (fd == -1)
        return -1;
    int closeResult = close(fd);
    fd = -1;

    if (closeResult == -1)
        return -1;

    return 1;
}
bool isPathInsideLocation(std::string &path, std::string &location)
{
    if (location.empty())
        return false;
    if (path.compare(0, location.size(), location) != 0)
        return false;
    if (path.size() == location.size())
        return true;
    if (location[location.size() - 1] == '/')
        return true;

    return path[location.size()] == '/';
}

bool HasDotSegment(const std::string &path)
{
    size_t start = 0;
    size_t end;
    std::string segment;

    while (start < path.size())
    {
        end = path.find('/', start);

        if (end == std::string::npos)
            end = path.size();

        segment = path.substr(start, end - start);

        if (segment == "." || segment == "..")
            return true;

        start = end + 1;
    }
    return false;
}

Httpresponse BuildPostResponse(HttpRequest &request, std::string &upload_store, std::string &location, ServerConfig &serv)
{

    RequestParser parser;
    if (request.requestLine.Method != "POST")
    {
        Httpresponse notAllowed = BuildErrorResponse(405, serv);
        SetHeader(notAllowed, "Allow", "POST");
        return notAllowed;
    }

    HttpHeader *ContentType = parser.FindHeader(request, "Content-Type");
    /*this is the first of changed*/
    if (ContentType && ContentType->value.find("multipart/form-data") != std::string::npos)
        /*this is the end of changed*/
        return BuildErrorResponse(501, serv);

    std::string path = request.requestLine.path;
    std::string DecodedPath;
    if (!UrlDecode(path, DecodedPath))
        return BuildErrorResponse(400, serv);
    path = DecodedPath;

    if (HasDotSegment(path))
        return BuildErrorResponse(403, serv);

    if (!isPathInsideLocation(path, location))
        return BuildErrorResponse(403, serv);

    /*this is the first of changed*/
    const bool anonymous = path == location || path == location + "/";
    std::string filename = anonymous ? "upload" : path.substr(path.find_last_of('/') + 1);
    /*this is the end of changed*/

    /*this is the first of changed*/
    /*this is the end of changed*/
    if (filename.empty() || filename.find('/') != std::string::npos || filename.find('\\') != std::string::npos || filename == "." || filename == "..")
        return BuildErrorResponse(400, serv);
    if (filename[0] == '.')
        return BuildErrorResponse(400, serv);

    for (size_t i = 0; i < filename.size(); i++)
    {
        unsigned char c = static_cast<unsigned char>(filename[i]);
        if (c < 32 || c == 127)
            return BuildErrorResponse(400, serv);
    }

    int status = CheckUploadDirectory(upload_store);
    if (status != 200)
        return BuildErrorResponse(status, serv);

    std::string filePath = upload_store;
    if (filePath.empty() || filePath[filePath.size() - 1] != '/')
        filePath += '/';
    filePath += filename;

    bool symlinkOk;
    if (!upload_store.empty() && upload_store[0] == '/')
        symlinkOk = (CheckSymlink(upload_store) == 0);
    else
        symlinkOk = NoSymlinkInPath("", upload_store);

    if (!symlinkOk)
        return BuildErrorResponse(403, serv);

    int fd = -1;
    /*this is the first of changed*/
    if (anonymous)
    {
        static unsigned long serial = 0;
        const std::string prefix = filePath;
        do
        {
            std::ostringstream name;
            name << prefix << '-' << ++serial;
            filePath = name.str();
            status = CreateUploadFile(filePath, fd);
        } while (status == 409);
    }
    else
        status = CreateUploadFile(filePath, fd);
    /*this is the end of changed*/
    if (status != 201)
        return BuildErrorResponse(status, serv);

    status = WriteUploadFile(fd, request.body);
    if (status != 1)
    {
        CloseUploadFile(fd);
        std::remove(filePath.c_str());
        return BuildErrorResponse(500, serv);
    }
    status = CloseUploadFile(fd);
    if (status == -1)
    {

        std::remove(filePath.c_str());
        return BuildErrorResponse(500, serv);
    }

    Httpresponse response;
    response.version = "HTTP/1.1";
    response.statusCode = 201;
    response.reasonPhrase = reasonPhrase(201);

    /*this is the first of changed*/
    AddHeader(response, "Location", anonymous ? location + (location[location.size() - 1] == '/' ? "" : "/") + filePath.substr(filePath.rfind('/') + 1) : request.requestLine.path);
    /*this is the end of changed*/
    AddHeader(response, "Content-Type", "text/plain");
    SetBody(response, "File Uploaded successfully");
    SetContentLength(response);

    return response;
}

Httpresponse BuildDeleteResponse(HttpRequestLine &req, std::string &root, std::string &location, ServerConfig &serv)
{
    if (req.Method != "DELETE")
    {
        Httpresponse notAllowed = BuildErrorResponse(405, serv);
        SetHeader(notAllowed, "Allow", "DELETE");
        return notAllowed;
    }
    std::string pathDecoded;
    if (!UrlDecode(req.path, pathDecoded))
        return BuildErrorResponse(400, serv);

    if (HasDotSegment(pathDecoded))
        return BuildErrorResponse(403, serv);

    HttpRequestLine decodedReq = req;
    decodedReq.path = pathDecoded;

    std::string pathphysique = GetFilePath(root, location, decodedReq);

    if (pathphysique.empty())
        return BuildErrorResponse(403, serv);

    if (!SecureFilePath(root, pathphysique))
        return BuildErrorResponse(403, serv);
    if (!NoSymlinkInPath(root, pathphysique))
        return BuildErrorResponse(403, serv);

    int statusFile = CheckFile(pathphysique);

    if (statusFile == -1)
        return BuildErrorResponse(403, serv);
    if (statusFile != 200)
        return BuildErrorResponse(statusFile, serv);

    std::string parent;
    size_t pos = pathphysique.find_last_of('/');
    if (pos == std::string::npos)
        parent = ".";
    else if (pos == 0)
        parent = "/";
    else
        parent = pathphysique.substr(0, pos);

    if (access(parent.c_str(), W_OK) != 0)
        return BuildErrorResponse(403, serv);

    if (std::remove(pathphysique.c_str()) != 0)
    {
        if (errno == EACCES || errno == EPERM || errno == EROFS)
            return BuildErrorResponse(403, serv);
        if (errno == ENOENT || errno == ENOTDIR)
            return BuildErrorResponse(404, serv);
        return BuildErrorResponse(500, serv);
    }

    Httpresponse response;
    response.version = "HTTP/1.1";
    response.statusCode = 204;
    response.reasonPhrase = reasonPhrase(204);
    return response;
}
LocationConfig *selectlocation(std::string &path, ServerConfig &serv)
{
    LocationConfig *bestLocation = NULL;

    for (size_t i = 0; i < serv.locations.size(); i++)
    {
        if (isPathInsideLocation(path, serv.locations[i].path))
        {
            if (bestLocation == NULL || serv.locations[i].path.size() > bestLocation->path.size())
                bestLocation = &serv.locations[i];
        }
    }
    return bestLocation;
}
// zdt session

Httpresponse handleResponse(int &status, HttpRequest &req, ServerConfig &serv, SessionManager &sessions)
{
    if (status != 1)                             // added
        return BuildErrorResponse(status, serv); // added
    Httpresponse response;

    if (serv.locations.empty())
        return BuildErrorResponse(500, serv);
    std::string decodedPath;
    if (!UrlDecode(req.requestLine.path, decodedPath))
        return BuildErrorResponse(400, serv);

    if (decodedPath == "/login" && req.requestLine.Method == "POST")
        return HandleLogin(req, sessions);

    if (decodedPath == "/logout" && req.requestLine.Method == "POST")
        return HandleLogout(req, sessions);

    if (decodedPath == "/profile" && req.requestLine.Method == "GET")
        return HandleProfile(req, sessions, serv);

    LocationConfig *location = selectlocation(decodedPath, serv);
    if (location == NULL)
        return BuildErrorResponse(404, serv);

    /*this is the first of changed*/
    if (std::find(location->methods.begin(), location->methods.end(), req.requestLine.Method) == location->methods.end())
        return BuildErrorResponse(405, serv);
    if (location->redirectStatus)
    {
        response.version = "HTTP/1.1";
        response.statusCode = location->redirectStatus;
        response.reasonPhrase = reasonPhrase(response.statusCode);
        AddHeader(response, "Location", location->redirectTarget);
        SetContentLength(response);
        return response;
    }
    /*this is the end of changed*/
    if (!GetAbsolutePath(location->root, location->root))
        return BuildErrorResponse(500, serv);

    if (req.requestLine.Method == "GET" && std::find(location->methods.begin(), location->methods.end(), "GET") != location->methods.end())
        return BuildGetResponse(location, req.requestLine, serv);

    if (req.requestLine.Method == "POST" && std::find(location->methods.begin(), location->methods.end(), "POST") != location->methods.end())
    {
        /*this is the first of changed*/
        if (!location->uploadEnabled)
            return BuildErrorResponse(405, serv);
        /*this is the end of changed*/
        return BuildPostResponse(req, location->uploadDirectory,
                                 location->path, serv);
    }

    if (req.requestLine.Method == "DELETE" && std::find(location->methods.begin(), location->methods.end(), "DELETE") != location->methods.end())
        return BuildDeleteResponse(req.requestLine, location->root, location->path, serv);

    return BuildErrorResponse(405, serv);
}
