#include "../../include/http/httpResponse.hpp"
#include "../../include/http/requestparser.hpp"
#include "../../include/shared/ConfigTypes.hpp"
#include <sstream>
#include <cctype>



static std::string ToLower(const std::string &str)
{
    std::string result = str;

    for (size_t i = 0; i < result.size(); i++)
        result[i] = std::tolower(
            static_cast<unsigned char>(result[i]));

    return result;
}

// bool prepareCgi(const HttpRequest &req, ServerConfig &srv,
//                 CgiTask &task, const std::string &remoteAddress,
//                 unsigned short remotePort, int &errorStatus)
// {
//     errorStatus = 0;
        
//     std::string decodedPath;

//     if(!UrlDecode(req.requestLine.path,decodedPath))
//     {
//         errorStatus = 400;
//         return false;
//     }
    
//     LocationConfig *location = selectlocation(decodedPath,srv);
//     std::cout << "Decoded path: " << decodedPath << std::endl;
//     std::cout << "Location found: " << (location != NULL) << std::endl;
//     if(location == NULL)
//     {
//         errorStatus = 404;
//         return false;
//     }

//     if(location->cgiByExtension.empty())
//         return false;
    
//     std::string interpreter;
//     size_t scriptEnd = std::string::npos; 

//     std::map<std::string, std::string>::const_iterator it;
//     for (it = location->cgiByExtension.begin();
//         it != location->cgiByExtension.end(); ++it)
//     {
//         const std::string &ext = it->first;
//         if(ext.empty())
//             continue;

//         size_t from = 0;
//         size_t p;

//         while ((p = decodedPath.find(ext, from)) != std::string::npos)
//         {
//             size_t end = p + ext.size();

//             if (end == decodedPath.size() || decodedPath[end] == '/')
//             {
//                 if (scriptEnd == std::string::npos || end < scriptEnd)
//                 {
//                     scriptEnd = end;
//                     interpreter = it->second;
//                 }
//                 break;
//             }
//             from = p + 1;   
//         }
//     }

//     if (scriptEnd == std::string::npos)
//             return false;      

//     std::string scriptName = decodedPath.substr(0, scriptEnd);
//     std::string pathInfo   = decodedPath.substr(scriptEnd); 

//     if(scriptName.empty())
//     {
//         errorStatus =404;
//         return false;
//     }
//     HttpRequestLine scriptRequest = req.requestLine;
//     scriptRequest.path = scriptName;
//     std::string scriptPath = GetFilePath(location->root,location->path,scriptRequest);
//     std::cout << "Script name: " << scriptName << std::endl;
//     std::cout << "Physical path: " << scriptPath << std::endl;
//     if(scriptPath.empty())
//     {
//         errorStatus = 404;
//         return false;
//     }
//     if(!SecureFilePath(location->root,scriptPath) || !NoSymlinkInPath(location->root,scriptPath))
//     {
//         errorStatus = 403;
//         return false;
//     }
//     int status = CheckFile(scriptPath);
//     std::cout << "CheckFile status: " << status << std::endl;
//     if(status != 200)
//     {
//         if(status == -1)
//             errorStatus = 403;
//         else
//             errorStatus = status;
//         return false;
//     }

//     task.environment.clear();

//     size_t pos = scriptPath.find_last_of('/');
//     if(pos ==std::string::npos)
//     {
//         errorStatus = 403;
//         return false;
//     }
//     task.interpreter = interpreter;
//     task.scriptPath = scriptPath;
//     task.workingDirectory = scriptPath.substr(0,pos);
//     task.stdinBody = req.body;

//     task.environment.push_back("GATEWAY_INTERFACE=CGI/1.1");
//     task.environment.push_back("REDIRECT_STATUS=200");
//     task.environment.push_back("REQUEST_METHOD=" + req.requestLine.Method);
//     task.environment.push_back("SCRIPT_NAME=" + scriptName);
//     task.environment.push_back("SCRIPT_FILENAME=" + scriptPath);
//     task.environment.push_back("PATH_INFO=" + pathInfo);
//     task.environment.push_back("QUERY_STRING=" + req.requestLine.Query);

//     std::ostringstream convert;
//     convert << req.body.size();
//     task.environment.push_back("CONTENT_LENGTH=" + convert.str());
    
//     std::string contentType = "";
//     for(size_t i =0; i < req.headers.size();i++)
//     {
//         if(ToLower(req.headers[i].name) == "content-type")
//         {
//             contentType = req.headers[i].value;
//             break;
//         }
//     }
//     task.environment.push_back("CONTENT_TYPE=" + contentType);
//     task.environment.push_back("SERVER_PROTOCOL=" + req.requestLine.Version);
//     task.environment.push_back("REMOTE_ADDR=" + remoteAddress);

//     std::ostringstream portStream;
//     portStream << remotePort;
//     task.environment.push_back("REMOTE_PORT=" + portStream.str());

//     return true;
// }




static bool ParseCgiStatus(const std::string &value, int &status)
{
    if (value.size() < 3)
        return false;

    if (!std::isdigit(static_cast<unsigned char>(value[0]) ||
        !std::isdigit(value[1]) ||
        !std::isdigit(value[2])))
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

Httpresponse BuildCgiResponse(std::string &output)
{
    Httpresponse response;
    RequestParser parse;

    if (output.empty())
        return BuildErrorResponse(502);

    size_t pos = output.find("\r\n\r\n");
    size_t len = 4;

    if (pos == std::string::npos)
    {
        pos = output.find("\n\n");
        len = 2;
    }

    if (pos == std::string::npos)
        return BuildErrorResponse(502);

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

        if (sepa == std::string::npos || sepa == 0)
            return BuildErrorResponse(502);

        std::string name = parse.TrimOWS(line.substr(0, sepa));
        std::string value = parse.TrimOWS(line.substr(sepa + 1));
        std::string lowerName = ToLower(name);

        if (value.find('\r') != std::string::npos
            || value.find('\n') != std::string::npos)
            return BuildErrorResponse(502);

        if (lowerName == "status")
        {
            if (hasStatus || !ParseCgiStatus(value,
                response.statusCode))
                return BuildErrorResponse(502);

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
        response.body = bodyPart;
        std::ostringstream lenStream;
        lenStream << response.body.size();
    
        AddHeader(response, "Content-Length", lenStream.str());
    }

    return response;
}
