#include "httpResponse.hpp"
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
        case 400:
            return "Bad Request";
        case 403:
            return "Forbidden";
        case 404:
            return "Not Found";
        case 409:
            return "Conflict";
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
        case 411:
            return "Length Required";
        case 414:
            return "URI Too Long";
        case 431:
            return "Request Header Fields Too Large";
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
    AddHeader(response,"Content-Length",sizeConvert);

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

std::string GetFilePath(std::string &root,std::string &location,HttpRequestLine &requestpath)
{
    std::string physicalPath = "";

    if(requestpath.path.compare(0,location.size(), location) != 0)
    {
        std::cout << "location: " << location << std::endl;
        return "";

    }

    if(location != "/" && requestpath.path.size() > location.size())
    {
        if(requestpath.path[location.size()] != '/')
            return "";
    }

    std::string partExtra = requestpath.path.substr(location.size());
    if(location == "/")
        physicalPath = root + "/" + partExtra;
    else
        physicalPath = root + partExtra;

    std::cout << "PhysicalPath: " << physicalPath << std::endl;
    return physicalPath;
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

    if(extension == ".html")
        return "text/html";
    else if(extension == ".css")
        return "text/css";
    else if(extension == ".js")
        return "application/javascript";
    else if(extension == ".jpg")
        return "image/jpeg";
    else if(extension == ".png")
        return "image/png";
    else if(extension == ".PNG")
        return "image/png";
    else if(extension == ".txt")
    return "text/plain";
    else if(extension == ".jpeg")
        return "image/jpeg";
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
        return (IS_DIRECTORY);
    if(!S_ISREG(fileinfo.st_mode))
        return 403;
    if(access(physicalPath.c_str(), R_OK) != 0)
        return 403;

    return 200;
}

int ReadFile(const std::string &physicalPath ,std ::string &body)
{
    
    int fd = open(physicalPath.c_str(), O_RDONLY | O_NOFOLLOW);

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

    while((bytesRead = read(fd,buffer,sizeof(buffer)))> 0)
        body.append(buffer,bytesRead);

    close(fd);

    if(bytesRead < 0)
        return 500;

    return 200;

}

bool NoSymlinkInPath(const std::string &root, const std::string &path)
{
    size_t i = root.size();

    while(i < path.size())
    {
        i = path.find('/', i + 1);
        if(i == std::string::npos)
            i = path.size();

        std::string prefix = path.substr(0, i);
        int fd = open(prefix.c_str(), O_RDONLY | O_NOFOLLOW);
        if(fd == -1)
        {
            if(errno == ELOOP)
                return false;
        }
        else
            close(fd);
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

Httpresponse BuildGetResponse(std::string &root, std::string &location,HttpRequestLine &request, bool autoindex) 
{
    Httpresponse response;
    std::string body;
    
    std::string rawPath = request.path;
    std::string decodedPath;
    if(!UrlDecode(rawPath,decodedPath))
        return BuildErrorResponse(400);

    request.path = decodedPath;

    std::string physicalPath = GetFilePath(root,location,request);

    if(physicalPath.empty())
        return BuildErrorResponse(403);

    if(!SecureFilePath(root, physicalPath))
        return BuildErrorResponse(403);

    if(!NoSymlinkInPath(root,physicalPath))
        return BuildErrorResponse(403);

    int status = CheckFile(physicalPath);
    
    if(status == IS_DIRECTORY)
    {   
        if(rawPath.empty() || rawPath[rawPath.size() - 1] != '/')
        {

            response.version = "HTTP/1.1";
            response.statusCode = 301;
            response.reasonPhrase = reasonPhrase(301);

            std::string newLocation = rawPath + "/";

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

        std::string indexPath = directoryPath + "index.html";

        if(!SecureFilePath(root, indexPath) || !NoSymlinkInPath(root, indexPath))
            return BuildErrorResponse(403);

        status = CheckFile(indexPath);

        if(status == 200)
            physicalPath = indexPath;
        else if(status == 404)
        {
            if(!autoindex)
                return BuildErrorResponse(403);
        
            body = GenerateAutoindex(directoryPath, request.path);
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
        else if (status == IS_DIRECTORY)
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


int CheckUploadDirectory(std::string &parentPath)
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
    int oldFd = close(fd);

    if(oldFd == -1)
        return -1;

    fd = -1;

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

Httpresponse BuildPostResponse(HttpRequest &request, std::string &upload_store,std::string &location)
{

    RequestParser parser;
    if(request.requestLine.Method != "POST")
        return BuildErrorResponse(405);

    HttpHeader *ContentType = parser.FindHeader(request,"Content-Type");
    if(ContentType == NULL)
        return BuildErrorResponse(400);
    if(ContentType->value.find("multipart/form-data")!=std::string::npos)
    {
        return BuildErrorResponse(501);
    }
    std::string path = request.requestLine.path;
    std::string DecodedPath;
    if(!UrlDecode(path,DecodedPath))
        return BuildErrorResponse(400);
    path = DecodedPath;
    
    if(HasDotSegment(path))
        return BuildErrorResponse(403);

    if(!isPathInsideLocation(path,location))
        return BuildErrorResponse(403);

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

    std::string filePath = upload_store + "/" + filename;
    
    if(!NoSymlinkInPath(".",upload_store))
        return BuildErrorResponse(400);

    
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
    AddHeader(response,"Content-type","text/plain");
    SetBody(response,"File Uploaded successfully");
    SetContentLength(response);

    return response;
}





static int g_pass = 0;
static int g_fail = 0;

static const std::string BASE   = "/tmp/webtest";
static const std::string ROOT   = BASE + "/www";
static const std::string UPLOAD = BASE + "/upload";

// ---------------------------------------------------------------- utilitaires

static void check(const std::string &name, bool ok)
{
    if(ok)
    {
        g_pass++;
        std::cout << "  [PASS] " << name << std::endl;
    }
    else
    {
        g_fail++;
        std::cout << "  [FAIL] " << name << std::endl;
    }
}

static void checkStatus(const std::string &name, const Httpresponse &r, int expected)
{
    if(r.statusCode == expected)
    {
        g_pass++;
        std::cout << "  [PASS] " << name << " -> " << expected << std::endl;
    }
    else
    {
        g_fail++;
        std::cout << "  [FAIL] " << name << " : attendu " << expected
                  << ", obtenu " << r.statusCode << std::endl;
    }
}

static void section(const std::string &title)
{
    std::cout << "\n=== " << title << " ===" << std::endl;
}

static void info(const std::string &msg)
{
    std::cout << "  [INFO] " << msg << std::endl;
}

static bool contains(const std::string &s, const std::string &sub)
{
    return s.find(sub) != std::string::npos;
}

static std::string headerValue(const Httpresponse &r, const std::string &name)
{
    for(size_t i = 0; i < r.headers.size(); i++)
        if(r.headers[i].name == name)
            return r.headers[i].value;
    return "";
}

static void sh(const std::string &cmd)
{
    int r = std::system(cmd.c_str());
    (void)r;
}

static void writeFile(const std::string &path, const std::string &content)
{
    std::ofstream out(path.c_str(), std::ios::binary);
    out << content;
}

static std::string slurp(const std::string &path)
{
    std::ifstream in(path.c_str(), std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static bool fileExists(const std::string &path)
{
    struct stat st;
    return stat(path.c_str(), &st) == 0;
}

static bool isRoot()
{
    return getuid() == 0;
}

// ---------------------------------------------------------------- préparation

static void setup()
{
    sh("rm -rf " + BASE);
    sh("mkdir -p " + ROOT + "/sub " + ROOT + "/withindex '" + ROOT + "/with dir' " + UPLOAD);

    writeFile(ROOT + "/hello.txt", "hello");
    writeFile(ROOT + "/file space.txt", "space");
    writeFile(ROOT + "/page.html", "<h1>page</h1>");
    writeFile(ROOT + "/sub/a.txt", "a");
    writeFile(ROOT + "/sub/b&c.txt", "bc");
    writeFile(ROOT + "/withindex/index.html", "<h1>idx</h1>");
    writeFile(ROOT + "/noperm.txt", "secret");

    sh("chmod 000 " + ROOT + "/noperm.txt");
    sh("ln -s /etc " + ROOT + "/link");            // lien vers un dossier
    sh("ln -s hello.txt " + ROOT + "/linkfile");   // lien vers un fichier
}

// ---------------------------------------------------------------- wrappers
// (tes fonctions prennent des std::string& non const : on passe par des copies)

static Httpresponse get(const std::string &path, const std::string &loc = "/",
                        bool autoindex = false, const std::string &query = "")
{
    std::string root = ROOT;
    std::string location = loc;
    HttpRequestLine line;
    line.Method = "GET";
    line.Target = path;
    line.Version = "HTTP/1.1";
    line.path = path;
    line.Query = query;
    return BuildGetResponse(root, location, line, autoindex);
}

static Httpresponse post(const std::string &path, const std::string &ctype,
                         const std::string &body,
                         const std::string &loc = "/upload",
                         const std::string &store = UPLOAD,
                         const std::string &method = "POST")
{
    HttpRequest req;
    req.requestLine.Method = method;
    req.requestLine.Target = path;
    req.requestLine.Version = "HTTP/1.1";
    req.requestLine.path = path;
    if(!ctype.empty())
    {
        HttpHeader h;
        h.name = "Content-Type";
        h.value = ctype;
        req.headers.push_back(h);
    }
    req.body = body;

    std::string s = store;
    std::string l = loc;
    return BuildPostResponse(req, s, l);
}

static int cf(const std::string &p)
{
    std::string s = p;
    return CheckFile(s);
}

static bool inside(const std::string &p, const std::string &l)
{
    std::string a = p;
    std::string b = l;
    return isPathInsideLocation(a, b);
}

static int checkUploadDir(const std::string &p)
{
    std::string s = p;
    return CheckUploadDirectory(s);
}

static int createUpload(const std::string &p, int &fd)
{
    std::string s = p;
    return CreateUploadFile(s, fd);
}

static int writeUpload(int &fd, const std::string &body)
{
    std::string b = body;
    return WriteUploadFile(fd, b);
}

static std::string gfp(const std::string &root, const std::string &loc, const std::string &path)
{
    std::string r = root;
    std::string l = loc;
    HttpRequestLine line;
    line.path = path;
    return GetFilePath(r, l, line);
}

// ============================================================================
//  ÉTAPE 1 : outils de réponse
// ============================================================================

static void testReasonPhrase()
{
    section("1.a reasonPhrase : code -> texte du statut");
    check("200 OK", reasonPhrase(200) == "OK");
    check("201 Created", reasonPhrase(201) == "Created");
    check("204 No Content", reasonPhrase(204) == "No Content");
    check("301 Moved Permanently", reasonPhrase(301) == "Moved Permanently");
    check("400 Bad Request", reasonPhrase(400) == "Bad Request");
    check("403 Forbidden", reasonPhrase(403) == "Forbidden");
    check("404 Not Found", reasonPhrase(404) == "Not Found");
    check("405 Method Not Allowed", reasonPhrase(405) == "Method Not Allowed");
    check("409 Conflict", reasonPhrase(409) == "Conflict");
    check("413 Content Too Large", reasonPhrase(413) == "Content Too Large");
    check("500 Internal Server Error", reasonPhrase(500) == "Internal Server Error");
    check("501 Not Implemented", reasonPhrase(501) == "Not Implemented");
    check("502 Bad Gateway", reasonPhrase(502) == "Bad Gateway");
    check("code inconnu -> Unknown Status", reasonPhrase(999) == "Unknown Status");
    check("[after fix] 411 Length Required", reasonPhrase(411) == "Length Required");
    check("[after fix] 414 URI Too Long", reasonPhrase(414) == "URI Too Long");
    check("[after fix] 431 Request Header Fields Too Large",
          reasonPhrase(431) == "Request Header Fields Too Large");
    check("[after fix] 505 HTTP Version Not Supported",
          reasonPhrase(505) == "HTTP Version Not Supported");
}

static void testBuildResponse()
{
    section("1.b AddHeader / SetBody / SetContentLength / BuildResponse");

    Httpresponse r;
    r.version = "HTTP/1.1";
    r.statusCode = 200;
    r.reasonPhrase = reasonPhrase(200);
    AddHeader(r, "Content-Type", "text/plain");
    SetBody(r, "abc");
    SetContentLength(r);

    check("2 headers ajoutés", r.headers.size() == 2);
    check("Content-Length = 3", headerValue(r, "Content-Length") == "3");
    check("réponse brute exacte",
          BuildResponse(r) == "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: 3\r\n\r\nabc");

    Httpresponse e;
    e.version = "HTTP/1.1";
    e.statusCode = 204;
    e.reasonPhrase = reasonPhrase(204);
    SetBody(e, "");
    SetContentLength(e);
    check("body vide -> Content-Length: 0", headerValue(e, "Content-Length") == "0");
    check("body vide -> fin de réponse après \\r\\n\\r\\n",
          BuildResponse(e) == "HTTP/1.1 204 No Content\r\nContent-Length: 0\r\n\r\n");

    Httpresponse b;
    b.version = "HTTP/1.1";
    b.statusCode = 200;
    b.reasonPhrase = "OK";
    std::string bin("a\0b", 3);
    SetBody(b, bin);
    SetContentLength(b);
    check("body avec \\0 -> Content-Length: 3", headerValue(b, "Content-Length") == "3");
}

static void testBuildError()
{
    section("1.c BuildErrorResponse");
    Httpresponse r = BuildErrorResponse(404);
    check("statusCode 404", r.statusCode == 404);
    check("reasonPhrase Not Found", r.reasonPhrase == "Not Found");
    check("version HTTP/1.1", r.version == "HTTP/1.1");
    check("Content-Type text/html", headerValue(r, "Content-Type") == "text/html");
    check("body contient 404", contains(r.body, "404"));

    std::ostringstream len;
    len << r.body.size();
    check("Content-Length cohérent avec le body", headerValue(r, "Content-Length") == len.str());

    Httpresponse c = BuildErrorResponse(409);
    check("409 reasonPhrase Conflict", c.reasonPhrase == "Conflict");
    check("[after fix] 409 body contient Conflict", contains(c.body, "Conflict"));
    Httpresponse l = BuildErrorResponse(411);
    check("[after fix] 411 body contient Length Required", contains(l.body, "Length Required"));
}

// ============================================================================
//  ÉTAPE 2 : décodage / encodage
// ============================================================================

static void testUrl()
{
    section("2.a HexValue");
    check("'0' = 0", HexValue('0') == 0);
    check("'9' = 9", HexValue('9') == 9);
    check("'a' = 10", HexValue('a') == 10);
    check("'F' = 15", HexValue('F') == 15);
    check("'g' = -1", HexValue('g') == -1);

    section("2.b UrlDecode : %XX -> caractère");
    std::string out;
    check("abc inchangé", UrlDecode("abc", out) && out == "abc");
    check("%20 -> espace", UrlDecode("a%20b", out) && out == "a b");
    check("%41 -> A", UrlDecode("%41", out) && out == "A");
    check("%2f minuscule -> /", UrlDecode("a%2fb", out) && out == "a/b");
    check("%2E%2E -> ..", UrlDecode("%2E%2E", out) && out == "..");
    check("plusieurs %", UrlDecode("%41%42%43", out) && out == "ABC");
    check("%zz invalide -> false", !UrlDecode("a%zz", out));
    check("% seul -> false", !UrlDecode("%", out));
    check("%2 tronqué -> false", !UrlDecode("a%2", out));
    check("fin sur % -> false", !UrlDecode("100%", out));
    check("%00 (octet nul) -> false", !UrlDecode("a%00b", out));
    check("chaîne vide -> vide", UrlDecode("", out) && out.empty());

    section("2.c UrlEncode : caractère -> %XX");
    check("lettres/chiffres/-_.~ inchangés", UrlEncode("aZ09-_.~") == "aZ09-_.~");
    check("espace -> %20", UrlEncode("a b") == "a%20b");
    check("/ -> %2F", UrlEncode("/") == "%2F");
    check("& -> %26", UrlEncode("a&b") == "a%26b");
    check("UTF-8 (é) -> %C3%A9", UrlEncode("\xC3\xA9") == "%C3%A9");
    check("aller-retour encode/decode", UrlDecode(UrlEncode("x y&z/é"), out) && out == "x y&z/é");

    section("2.d HtmlEscape");
    check("< > & \" ' échappés",
          HtmlEscape("<a href=\"x\">&'</a>") == "&lt;a href=&quot;x&quot;&gt;&amp;&#39;&lt;/a&gt;");
    check("texte normal inchangé", HtmlEscape("hello.txt") == "hello.txt");
    check("vide -> vide", HtmlEscape("") == "");
}

// ============================================================================
//  ÉTAPE 3 : chemins et sécurité
// ============================================================================

static std::string norm(const std::string &p, bool &ok)
{
    std::string out;
    ok = NormalizePath(p, out);
    return out;
}

static void testPaths()
{
    section("3.a NormalizePath");
    bool ok = false;
    std::string n;
    n = norm("/a/b/../c", ok);
    check("/a/b/../c -> /a/c", ok && n == "/a/c");
    n = norm("/a/./b//c/", ok);
    check("/a/./b//c/ -> /a/b/c", ok && n == "/a/b/c");
    n = norm("/", ok);
    check("/ -> /", ok && n == "/");
    n = norm("/../x", ok);
    check("/../x -> false (sort de la racine)", !ok);
    n = norm("/a/../..", ok);
    check("/a/../.. -> false", !ok);

    section("3.b SecureFilePath : le chemin reste-t-il dans root ?");
    check("fichier dans root", SecureFilePath("/tmp/w", "/tmp/w/a.txt"));
    check("root lui-même", SecureFilePath("/tmp/w", "/tmp/w"));
    check("a/../b reste dedans", SecureFilePath("/tmp/w", "/tmp/w/a/../b"));
    check("../etc/passwd refusé", !SecureFilePath("/tmp/w", "/tmp/w/../etc/passwd"));
    check("/tmp/w2 (même préfixe) refusé", !SecureFilePath("/tmp/w", "/tmp/w2/a"));
    check("/etc/passwd refusé", !SecureFilePath("/tmp/w", "/etc/passwd"));
    check("root '/' accepte un chemin absolu", SecureFilePath("/", "/etc/passwd"));

    section("3.c GetFilePath : URL -> chemin disque");
    check("location / : /a.txt", gfp("/www", "/", "/a.txt") == "/www/a.txt");
    check("location /img : /img/a.png", gfp("/www", "/img", "/img/a.png") == "/www/a.png");
    check("location /img : /img seul", gfp("/www", "/img", "/img") == "/www");
    check("/imgx/a hors location -> vide", gfp("/www", "/img", "/imgx/a") == "");
    check("/other hors location -> vide", gfp("/www", "/img", "/other") == "");
}

// ============================================================================
//  ÉTAPE 4 : fichiers
// ============================================================================

static void testContentType()
{
    section("4.a GetContentType");
    check(".html", GetContentType("a.html") == "text/html");
    check(".css", GetContentType("a.css") == "text/css");
    check(".js", GetContentType("a.js") == "application/javascript");
    check(".png", GetContentType("a.png") == "image/png");
    check(".jpg", GetContentType("a.jpg") == "image/jpeg");
    check(".jpeg", GetContentType("a.jpeg") == "image/jpeg");
    check(".gif", GetContentType("a.gif") == "image/gif");
    check(".ico", GetContentType("a.ico") == "image/x-icon");
    check(".json", GetContentType("a.json") == "application/json");
    check(".pdf", GetContentType("a.pdf") == "application/pdf");
    check(".txt", GetContentType("a.txt") == "text/plain");
    check("sans extension", GetContentType("README") == "application/octet-stream");
    check("extension inconnue", GetContentType("a.xyz") == "application/octet-stream");
    check("[after fix] majuscules .PNG", GetContentType("A.PNG") == "image/png");
}

static void testFiles()
{
    section("4.b CheckFile");
    check("fichier normal -> 200", cf(ROOT + "/hello.txt") == 200);
    check("inexistant -> 404", cf(ROOT + "/missing.txt") == 404);
    check("dossier -> IS_DIRECTORY", cf(ROOT) == IS_DIRECTORY);
    check("fichier/x (ENOTDIR) -> 404", cf(ROOT + "/hello.txt/x") == 404);
    if(isRoot())
        info("noperm.txt ignoré : tu lances en root");
    else
        check("fichier sans permission -> 403", cf(ROOT + "/noperm.txt") == 403);

    section("4.c ReadFile");
    std::string body;
    check("lecture hello.txt", ReadFile(ROOT + "/hello.txt", body) == 200 && body == "hello");
    check("inexistant -> 404", ReadFile(ROOT + "/missing.txt", body) == 404);
    check("lien symbolique -> 403", ReadFile(ROOT + "/linkfile", body) == 403);

    section("4.d NoSymlinkInPath");
    check("fichier normal", NoSymlinkInPath(ROOT, ROOT + "/hello.txt"));
    check("sous-dossier normal", NoSymlinkInPath(ROOT, ROOT + "/sub/a.txt"));
    check("chemin inexistant accepté (404 viendra après)", NoSymlinkInPath(ROOT, ROOT + "/missing/x"));
    check("lien vers dossier refusé", !NoSymlinkInPath(ROOT, ROOT + "/link/passwd"));
    check("lien vers fichier refusé", !NoSymlinkInPath(ROOT, ROOT + "/linkfile"));

    section("4.e GenerateAutoindex");
    std::string html = GenerateAutoindex(ROOT + "/sub", "/sub/");
    check("titre Index of /sub/", contains(html, "Index of /sub/"));
    check("liste a.txt", contains(html, "href=\"a.txt\""));
    check("nom échappé en HTML (b&amp;c.txt)", contains(html, "b&amp;c.txt"));
    check("lien encodé en URL (b%26c.txt)", contains(html, "href=\"b%26c.txt\""));
    check("pas de . ni ..", !contains(html, "href=\".\"") && !contains(html, "href=\"..\""));
    std::string evil = GenerateAutoindex(ROOT + "/sub", "/<x>/");
    check("displayPath échappé", contains(evil, "&lt;x&gt;") && !contains(evil, "/<x>/"));
    check("dossier inexistant -> chaîne vide", GenerateAutoindex(ROOT + "/nope", "/nope/") == "");
}

// ============================================================================
//  ÉTAPE 5 : GET complet
// ============================================================================

static void testGet()
{
    section("5.a GET : fichiers");
    Httpresponse r = get("/hello.txt");
    checkStatus("GET /hello.txt", r, 200);
    check("body = hello", r.body == "hello");
    check("Content-Type text/plain", headerValue(r, "Content-Type") == "text/plain");
    check("Content-Length = 5", headerValue(r, "Content-Length") == "5");
    check("version HTTP/1.1", r.version == "HTTP/1.1");
    r = get("/page.html");
    checkStatus("GET /page.html", r, 200);
    check("Content-Type text/html", headerValue(r, "Content-Type") == "text/html");
    r = get("/file%20space.txt");
    checkStatus("GET /file%20space.txt (espace encodé)", r, 200);
    check("body = space", r.body == "space");
    checkStatus("GET /missing.txt", get("/missing.txt"), 404);
    checkStatus("GET /hello.txt/x", get("/hello.txt/x"), 404);
    if(isRoot())
        info("noperm.txt ignoré : tu lances en root");
    else
        checkStatus("GET fichier sans permission", get("/noperm.txt"), 403);

    section("5.b GET : dossiers (redirection, index, autoindex)");
    r = get("/sub");
    checkStatus("GET /sub (sans slash)", r, 301);
    check("Location: /sub/", headerValue(r, "Location") == "/sub/");
    r = get("/sub", "/", false, "a=1");
    checkStatus("GET /sub?a=1", r, 301);
    check("Location: /sub/?a=1", headerValue(r, "Location") == "/sub/?a=1");
    r = get("/with%20dir");
    checkStatus("GET /with%20dir", r, 301);
    check("Location encodé: /with%20dir/", headerValue(r, "Location") == "/with%20dir/");
    checkStatus("GET /withindex (sans slash)", get("/withindex"), 301);
    r = get("/withindex/");
    checkStatus("GET /withindex/ (index.html)", r, 200);
    check("body = index.html", r.body == "<h1>idx</h1>");
    checkStatus("GET /sub/ autoindex OFF", get("/sub/", "/", false), 403);
    r = get("/sub/", "/", true);
    checkStatus("GET /sub/ autoindex ON", r, 200);
    check("liste a.txt", contains(r.body, "a.txt"));
    check("Content-Type text/html", headerValue(r, "Content-Type") == "text/html");
    r = get("/", "/", true);
    checkStatus("GET / autoindex ON", r, 200);
    check("liste hello.txt", contains(r.body, "hello.txt"));

    section("5.c GET : attaques (tout doit être refusé)");
    checkStatus("/../etc/passwd", get("/../etc/passwd"), 403);
    checkStatus("/%2e%2e/etc/passwd", get("/%2e%2e/etc/passwd"), 403);
    checkStatus("/%2e%2e%2fetc/passwd", get("/%2e%2e%2fetc/passwd"), 403);
    checkStatus("/sub/../../etc/passwd", get("/sub/../../etc/passwd"), 403);
    checkStatus("/link/passwd (symlink dossier)", get("/link/passwd"), 403);
    checkStatus("/linkfile (symlink fichier)", get("/linkfile"), 403);

    section("5.d GET : URL invalides");
    checkStatus("/bad%zz", get("/bad%zz"), 400);
    checkStatus("/a%00b", get("/a%00b"), 400);
    checkStatus("/trunc%2", get("/trunc%2"), 400);

    section("5.e GET : location différente de /");
    r = get("/static/hello.txt", "/static");
    checkStatus("location /static : /static/hello.txt", r, 200);
    check("body = hello", r.body == "hello");
    checkStatus("/staticx/hello.txt hors location", get("/staticx/hello.txt", "/static"), 403);
    checkStatus("/other hors location", get("/other", "/static"), 403);
    r = get("/static", "/static");
    checkStatus("/static (dossier sans slash)", r, 301);
    check("Location: /static/", headerValue(r, "Location") == "/static/");
    checkStatus("/static/ autoindex ON", get("/static/", "/static", true), 200);
}

// ============================================================================
//  ÉTAPE 6 : helpers upload
// ============================================================================

static void testUploadHelpers()
{
    section("6.a isPathInsideLocation");
    check("/upload/a dans /upload", inside("/upload/a", "/upload"));
    check("/upload = /upload", inside("/upload", "/upload"));
    check("/upload/a dans /upload/ (slash final)", inside("/upload/a", "/upload/"));
    check("/a dans /", inside("/a", "/"));
    check("/uploadx/a hors /upload", !inside("/uploadx/a", "/upload"));
    check("/other hors /upload", !inside("/other", "/upload"));
    check("location vide refusée", !inside("/a", ""));

    section("6.b CheckUploadDirectory");
    check("dossier valide -> 200", checkUploadDir(UPLOAD) == 200);
    check("dossier absent -> 500", checkUploadDir(BASE + "/nope") == 500);
    check("fichier au lieu de dossier -> 403", checkUploadDir(ROOT + "/hello.txt") == 403);

    section("6.c CreateUploadFile / WriteUploadFile / CloseUploadFile");
    int fd = -1;
    check("création -> 201", createUpload(UPLOAD + "/h1.txt", fd) == 201 && fd >= 0);
    check("écriture -> 1", writeUpload(fd, "hello upload") == 1);
    check("fermeture -> 1 et fd remis à -1", CloseUploadFile(fd) == 1 && fd == -1);
    check("contenu écrit", slurp(UPLOAD + "/h1.txt") == "hello upload");

    int fd2 = -1;
    check("même fichier -> 409", createUpload(UPLOAD + "/h1.txt", fd2) == 409);
    check("fd inchangé après erreur", fd2 == -1);
    check("dossier absent -> 404", createUpload(BASE + "/nope/x.txt", fd2) == 404);

    check("CloseUploadFile(-1) -> -1", CloseUploadFile(fd2) == -1);
    int bad = -1;
    check("écriture sur fd invalide -> -1", writeUpload(bad, "x") == -1);

    int fd3 = -1;
    createUpload(UPLOAD + "/empty_helper.txt", fd3);
    check("écriture body vide -> 1", writeUpload(fd3, "") == 1);
    CloseUploadFile(fd3);

    int fd4 = -1;
    std::string big(1024 * 1024, 'x');
    createUpload(UPLOAD + "/big_helper.txt", fd4);
    check("écriture 1 Mo -> 1", writeUpload(fd4, big) == 1);
    CloseUploadFile(fd4);
    check("1 Mo écrit en entier", slurp(UPLOAD + "/big_helper.txt").size() == big.size());
}

// ============================================================================
//  ÉTAPE 7 : POST complet
// ============================================================================

static void testPost()
{
    section("7.a POST : cas normaux");
    Httpresponse r = post("/upload/a.txt", "text/plain", "hello");
    checkStatus("POST /upload/a.txt", r, 201);
    check("fichier créé avec le bon contenu", slurp(UPLOAD + "/a.txt") == "hello");
    check("Location: /upload/a.txt", headerValue(r, "Location") == "/upload/a.txt");
    check("version HTTP/1.1", r.version == "HTTP/1.1");
    check("reasonPhrase Created", r.reasonPhrase == "Created");

    r = post("/upload/a.txt", "text/plain", "autre contenu");
    checkStatus("POST même fichier (doublon)", r, 409);
    check("fichier original intact", slurp(UPLOAD + "/a.txt") == "hello");

    std::string bin("a\0b\0c", 5);
    checkStatus("POST binaire avec \\0", post("/upload/bin.dat", "application/octet-stream", bin), 201);
    check("5 octets écrits", slurp(UPLOAD + "/bin.dat") == bin);

    checkStatus("POST body vide", post("/upload/empty.txt", "text/plain", ""), 201);
    check("fichier vide créé", fileExists(UPLOAD + "/empty.txt") && slurp(UPLOAD + "/empty.txt").empty());

    std::string big(1024 * 1024, 'z');
    checkStatus("POST 1 Mo", post("/upload/big.txt", "text/plain", big), 201);
    check("1 Mo écrit en entier", slurp(UPLOAD + "/big.txt").size() == big.size());

    r = post("/upload/my%20file.txt", "text/plain", "sp");
    checkStatus("POST nom avec espace (%20)", r, 201);
    check("fichier 'my file.txt' créé", fileExists(UPLOAD + "/my file.txt"));
    check("Location encodé", headerValue(r, "Location") == "/upload/my%20file.txt");

    checkStatus("location '/' : POST /q2.txt", post("/q2.txt", "text/plain", "q", "/"), 201);
    check("q2.txt créé", fileExists(UPLOAD + "/q2.txt"));

    section("7.b POST : requêtes invalides");
    checkStatus("sans Content-Type", post("/upload/nct.txt", "", "x"), 400);
    checkStatus("multipart/form-data", post("/upload/m.txt", "multipart/form-data; boundary=abc", "x"), 501);
    checkStatus("méthode GET envoyée à BuildPostResponse",
                post("/upload/m.txt", "text/plain", "x", "/upload", UPLOAD, "GET"), 405);
    checkStatus("sans nom de fichier (/upload/)", post("/upload/", "text/plain", "x"), 400);
    checkStatus("URL invalide %zz", post("/upload/bad%zz", "text/plain", "x"), 400);
    checkStatus("octet nul %00", post("/upload/x%00y", "text/plain", "x"), 400);
    checkStatus("hors location (/other/a.txt)", post("/other/a.txt", "text/plain", "x"), 403);
    checkStatus("location /up vs /upload/q.txt", post("/upload/q.txt", "text/plain", "x", "/up"), 403);
    checkStatus("upload_store inexistant", post("/upload/z.txt", "text/plain", "x", "/upload", BASE + "/nope"), 500);

    section("7.c POST : attaques sur le nom de fichier");
    checkStatus("nom '..'", post("/upload/..", "text/plain", "x"), 403);
    checkStatus("nom '%2e%2e'", post("/upload/%2e%2e", "text/plain", "x"), 403);
    checkStatus("backslash %5C", post("/upload/a%5Cb.txt", "text/plain", "x"), 400);

    r = post("/upload/..%2fx.txt", "text/plain", "evil");
    checkStatus("/upload/..%2fx.txt (traversée)", r, 403);
    check("rien créé dans upload/ ni hors de upload/",
          !fileExists(UPLOAD + "/x.txt") && !fileExists(BASE + "/x.txt"));

    checkStatus("nom caché .hidden", post("/upload/.hidden", "text/plain", "x"), 400);
    checkStatus("CRLF dans le nom", post("/upload/a%0d%0aX-Evil:1", "text/plain", "x"), 400);
    section("7.d POST : comportements à décider");
    r = post("/upload", "text/plain", "x");
    std::ostringstream o;
    o << "POST /upload (sans slash) -> " << r.statusCode
      << " (crée un fichier nommé 'upload' ; décide si tu veux plutôt un 400)";
    info(o.str());
}

// ============================================================================
//  ÉTAPE 8 : affichage brut
// ============================================================================

static void testRaw()
{
    section("8. Réponses brutes (vérifie à l'œil)");
    Httpresponse a = get("/sub");
    std::string raw = BuildResponse(a);
    std::cout << "--- GET /sub ---\n" << raw << "\n--- fin ---" << std::endl;
    check("commence par HTTP/1.1 301 Moved Permanently\\r\\n",
          raw.compare(0, 34, "HTTP/1.1 301 Moved Permanently\r\nLo") == 0 ||
          raw.compare(0, 32, "HTTP/1.1 301 Moved Permanently\r\n") == 0);

    Httpresponse b = post("/upload/raw.txt", "text/plain", "raw");
    std::cout << "--- POST /upload/raw.txt ---\n" << BuildResponse(b) << "\n--- fin ---" << std::endl;
    check("une seule ligne vide entre headers et body",
          BuildResponse(b).find("\r\n\r\n") != std::string::npos);
}

// ============================================================================

int main()
{
    setup();

    testReasonPhrase();
    testBuildResponse();
    testBuildError();
    testUrl();
    testPaths();
    testContentType();
    testFiles();
    testGet();
    testUploadHelpers();
    testPost();
    testRaw();

    std::cout << "\n=============================\n"
              << "PASS : " << g_pass << "   FAIL : " << g_fail << std::endl;
    return g_fail == 0 ? 0 : 1;
}
