#include "../../include/http/httpResponse.hpp"
#include "../../include/http/requestparser.hpp"
#include "../../include/shared/ConfigTypes.hpp"
#include "../../include/cgi/CgiTaskBuilder.hpp"
#include <sstream>
/*this is the first of changed*/
#include <algorithm>
/*this is the end of changed*/
#include <cctype>



static std::string ToLower(const std::string &str)
{
    std::string result = str;

    for (size_t i = 0; i < result.size(); i++)
        result[i] = std::tolower(
            static_cast<unsigned char>(result[i]));

    return result;
}

bool prepareCgi(const HttpRequest &req, ServerConfig &srv,
                CgiRequestContext &cont,LocationConfig &Lconf)
{
    
    std::string decodedPath;
    if(!UrlDecode(req.requestLine.path,decodedPath))
        return false;
    LocationConfig *location = selectlocation(decodedPath,srv);
/*this is the first of changed*/
    if(location == NULL || location->redirectStatus ||
       std::find(location->methods.begin(), location->methods.end(), req.requestLine.Method) == location->methods.end())
/*this is the end of changed*/
        return false;
    if(!GetAbsolutePath(location->root, location->root))
        return false;

    if(location->cgiByExtension.empty())
        return false;

    std::string interpreter;
    size_t scriptEnd = std::string::npos; 
    std::map<std::string, std::string>::const_iterator it;
    for (it = location->cgiByExtension.begin();
        it != location->cgiByExtension.end(); ++it)
    {
        const std::string &ext = it->first;
        if(ext.empty())
            continue;

        size_t from = 0;
        size_t p;

        while ((p = decodedPath.find(ext, from)) != std::string::npos)
        {
            size_t end = p + ext.size();

            if (end == decodedPath.size() || decodedPath[end] == '/')
            {
                if (scriptEnd == std::string::npos || end < scriptEnd)
                {
                    scriptEnd = end;
                    interpreter = it->second;
                }
                break;
            }
            from = p + 1;   
        }
    }

    if (scriptEnd == std::string::npos)
            return false;      
    std::string scriptName = decodedPath.substr(0, scriptEnd);
    std::string pathInfo   = decodedPath.substr(scriptEnd); 
    if(scriptName.empty())
        return false;
    HttpRequestLine scriptRequest = req.requestLine;
    scriptRequest.path = scriptName;
    std::string scriptPath = GetFilePath(location->root,location->path,scriptRequest);
    if(scriptPath.empty())
     return false;
    if(!SecureFilePath(location->root,scriptPath) || !NoSymlinkInPath(location->root,scriptPath))
        return false;
    int status = CheckFile(scriptPath);
    if(status != 200)
        return false;
    
    cont.scriptName = scriptName;
    cont.scriptPath = scriptPath;
    cont.pathInfo = pathInfo;
    Lconf = *location;

    return true;
}




static bool ParseCgiStatus(const std::string &value, int &status)
{
    if (value.size() < 3)
        return false;

    if (!std::isdigit(value[0]) ||
        !std::isdigit(value[1]) ||
        !std::isdigit(value[2]))
            return false;

    if (value.size() > 3 && value[3] != ' ')
        return false;

    std::istringstream stream(value.substr(0, 3));

    if (!(stream >> status))
        return false;

    return (status >= 100 && status <= 599);
}
static bool StatusHasNoBody(int status)
{
    return (status < 200 || status == 204 || status == 304);
}

/*this is the first of changed*/
Httpresponse BuildCgiResponse(const std::string &output,ServerConfig &serv)
/*this is the end of changed*/
{
    Httpresponse response;
    RequestParser parse;

        // std::cout << "test -1: " << output << std::endl;
    if (output.empty())
        return BuildErrorResponse(502,serv);

    size_t pos = output.find("\r\n\r\n");
    size_t len = 4;

    if (pos == std::string::npos)
    {
        pos = output.find("\n\n");
        len = 2;
    }

    // std::cout << "test 0: " << output << std::endl;
    if (pos == std::string::npos)
        return BuildErrorResponse(502,serv);

    std::string headersPart = output.substr(0, pos);
    std::string bodyPart = output.substr(pos + len);

    response.version = "HTTP/1.1";
    response.statusCode = 200;

    bool hasLocation = false;
    bool hasStatus = false;
    bool hasContentLength = false;

    std::istringstream stream(headersPart);
    std::string line;

    while (std::getline(stream, line))
    {
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);

        if (line.empty())
            continue;

        size_t sepa = line.find(':');

        // std::cout << "test 1: " << output << std::endl;

        if (sepa == std::string::npos || sepa == 0)
            return BuildErrorResponse(502,serv);

        std::string name = parse.TrimOWS(line.substr(0, sepa));
        std::string value = parse.TrimOWS(line.substr(sepa + 1));
        std::string lowerName = ToLower(name);

        // std::cout << "test 2: " << output << std::endl;

        if (value.find('\r') != std::string::npos
            || value.find('\n') != std::string::npos)
            return BuildErrorResponse(502,serv);

        // std::cout << "test 3: " << output << std::endl;

        if (lowerName == "status")
        {
            if (hasStatus || !ParseCgiStatus(value,
                response.statusCode))
                return BuildErrorResponse(502,serv);

            hasStatus = true;
        }
        else if (lowerName == "content-length" || lowerName == "transfer-encoding" || lowerName == "connection")
        {
            continue;
        }
        else
        {
            if(lowerName == "content-type")
                hasContentLength = true;
            else if (lowerName == "location")
                hasLocation = true;

            AddHeader(response, name, value);
        }
    }

    if (hasLocation && !hasStatus)
        response.statusCode = 302;

    if (!hasContentLength && !hasLocation && !bodyPart.empty())
        AddHeader(response, "Content-Type", "text/html");

    response.reasonPhrase = reasonPhrase(response.statusCode);

    if (StatusHasNoBody(response.statusCode))
    {
        response.body.clear();
    }
    else
    {
/*this is the first of changed*/
        response.body.swap(bodyPart);
/*this is the end of changed*/
        std::ostringstream lenStream;
        lenStream << response.body.size();
    
        AddHeader(response, "Content-Length", lenStream.str());
    }

    return response;
}
