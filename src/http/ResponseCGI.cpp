#include "../../include/httpResponse.hpp"
#include "../../shared/ConfigTypes.hpp"
#include <sstream>
#include <cctype>

bool prepareCgi(const HttpRequest &req, ServerConfig &srv,
                CgiTask &task, const std::string &remoteAddress,
                unsigned short remotePort, int &errorStatus)
{
    LocationConfig *location = selectlocation(decodedPath,serv);
    if(location == NULL)
        return false;
    if(location->cgiByExtension.empty())
        return false;
    
    std::string scriptName = "";
    std::string pathInfo = "";


    size_t pos = req.requestLine.path.find(location.cgiByExtension);
    if(pos == std::string::npos)
        return false;
    
    


}



static std::string ToLower(const std::string &str)
{
    std::string result = str;

    for (size_t i = 0; i < result.size(); i++)
        result[i] = std::tolower(
            static_cast<unsigned char>(result[i]));

    return result;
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

Httpresponse BuildCgiResponse(std::string &output)
{
    Httpresponse response;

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

        std::string name = TrimOWS(line.substr(0, sepa));
        std::string value = TrimOWS(line.substr(sepa + 1));
        std::string lowerName = ToLower(name);

        if (lowerName == "status")
        {
            if (hasStatus || !ParseCgiStatus(value,
                response.statusCode))
                return BuildErrorResponse(502);

            hasStatus = true;
        }
        else if (lowerName == "content-length")
        {
            if (hasContentLength)
                return BuildErrorResponse(502);

            hasContentLength = true;
        }
        else
        {
            if (lowerName == "location")
                hasLocation = true;

            AddHeader(response, name, value);
        }
    }

    if (hasLocation && !hasStatus)
        response.statusCode = 302;

    response.reasonPhrase = reasonPhrase(response.statusCode);
    response.body = bodyPart;

    std::ostringstream lenStream;
    lenStream << response.body.size();

    AddHeader(response, "Content-Length", lenStream.str());

    return response;
}
