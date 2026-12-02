#include "cgi/CgiTaskBuilder.hpp"

#include <cctype>
#include <map>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

CgiRequestContext::CgiRequestContext()
    : scriptPath(), scriptName(), pathInfo(), remoteAddress(),
      remotePort(0), serverName()
{
}

bool CgiTaskBuilder::equalsIgnoreCase(const std::string &a,
                                      const std::string &b)
{
    if (a.size() != b.size())
        return (false);
    for (std::size_t i = 0; i < a.size(); ++i)
    {
        const unsigned char left = static_cast<unsigned char>(a[i]);
        const unsigned char right = static_cast<unsigned char>(b[i]);
        if (std::tolower(left) != std::tolower(right))
            return (false);
    }
    return (true);
}

std::string CgiTaskBuilder::numberString(std::size_t number)
{
    std::ostringstream stream;
    stream << number;
    return (stream.str());
}

std::string CgiTaskBuilder::headerVariableName(const std::string &headerName)
{
    std::string variable = "HTTP_";
    if (headerName.empty())
        return ("");
    for (std::size_t i = 0; i < headerName.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(headerName[i]);
        if (c == '-')
            variable += '_';
        else if (std::isalnum(c) || c == '_')
            variable += static_cast<char>(std::toupper(c));
        else
            return ("");
    }
    return (variable);
}

bool CgiTaskBuilder::isSafeHeaderValue(const std::string &value)
{
    for (std::size_t i = 0; i < value.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        if ((c < 32 && c != '\t') || c == 127)
            return (false);
    }
    return (true);
}

bool CgiTaskBuilder::isSafeVariable(const std::string &value)
{
    return (value.find('\0') == std::string::npos &&
            value.find('\r') == std::string::npos &&
            value.find('\n') == std::string::npos);
}

void CgiTaskBuilder::addVariable(CgiTask &task, const std::string &name,
                                  const std::string &value)
{
    task.environment.push_back(name + "=" + value);
}

bool CgiTaskBuilder::build(const HttpRequest &request,
                           const ServerConfig &server,
                           const LocationConfig &location,
                           const CgiRequestContext &context,
                           CgiTask &task, std::string &error) const
{
    error.clear();

    // The filesystem path MUST have been validated for root containment
    // by the HTTP/Router owner. No filesystem canonicalization is done here.
    if (context.scriptPath.empty() || context.scriptPath[0] != '/' ||
        context.scriptName.empty() || context.scriptName[0] != '/' ||
        (!context.pathInfo.empty() && context.pathInfo[0] != '/') ||
        request.requestLine.path != context.scriptName + context.pathInfo ||
        context.remoteAddress.empty() ||
        !isSafeVariable(context.scriptPath) ||
        !isSafeVariable(context.scriptName) ||
        !isSafeVariable(context.pathInfo) ||
        !isSafeVariable(context.remoteAddress) ||
        !isSafeVariable(context.serverName) ||
        !isSafeVariable(request.requestLine.Target) ||
        !isSafeVariable(request.requestLine.Query))
    {
        error = "Invalid CGI request context or unchecked script path";
        return (false);
    }
    if (request.body.size() > server.maxBodySize)
    {
        error = "CGI request body exceeds client_max_body_size";
        return (false);
    }

    const std::size_t slash = context.scriptPath.find_last_of('/');
    const std::size_t dot = context.scriptPath.find_last_of('.');
    if (slash == std::string::npos || dot == std::string::npos ||
        dot <= slash || dot + 1 == context.scriptPath.size())
    {
        error = "CGI script filename has no valid extension";
        return (false);
    }

    const std::string extension = context.scriptPath.substr(dot);
    const std::map<std::string, std::string>::const_iterator interpreter =
        location.cgiByExtension.find(extension);
    if (interpreter == location.cgiByExtension.end())
    {
        error = "CGI interpreter not configured for " + extension;
        return (false);
    }
    if (interpreter->second.empty() || interpreter->second[0] != '/' ||
        !isSafeVariable(interpreter->second) ||
        access(interpreter->second.c_str(), X_OK) != 0)
    {
        error = "CGI interpreter is not an executable absolute path";
        return (false);
    }
    struct stat info;
    if (stat(context.scriptPath.c_str(), &info) != 0 ||
        !S_ISREG(info.st_mode) ||
        access(context.scriptPath.c_str(), R_OK) != 0)
    {
        error = "CGI script is not a readable regular file";
        return (false);
    }

    CgiTask result;
    result.interpreter = interpreter->second;
    result.scriptPath = context.scriptPath;
    result.workingDirectory = context.scriptPath.substr(0, slash);
    if (result.workingDirectory.empty())
        result.workingDirectory = "/";
    result.stdinBody = request.body; // Binary-safe, already dechunked by HTTP.

    addVariable(result, "GATEWAY_INTERFACE", "CGI/1.1");
    addVariable(result, "SERVER_SOFTWARE", "webserv");
    addVariable(result, "REQUEST_METHOD", request.requestLine.Method);
    addVariable(result, "REQUEST_URI", request.requestLine.Target);
    addVariable(result, "SCRIPT_FILENAME", context.scriptPath);
    addVariable(result, "SCRIPT_NAME", context.scriptName);
    addVariable(result, "PATH_INFO", context.pathInfo);
    addVariable(result, "QUERY_STRING", request.requestLine.Query);
    addVariable(result, "SERVER_PROTOCOL", request.requestLine.Version);
    addVariable(result, "SERVER_NAME",
                context.serverName.empty() ? server.host : context.serverName);
    addVariable(result, "SERVER_PORT", numberString(server.port));
    addVariable(result, "REMOTE_ADDR", context.remoteAddress);
    if (context.remotePort != 0)
        addVariable(result, "REMOTE_PORT", numberString(context.remotePort));
    addVariable(result, "CONTENT_LENGTH", numberString(request.body.size()));
    // php-cgi requires this in environments using force-cgi-redirect.
    addVariable(result, "REDIRECT_STATUS", "200");

    bool contentTypePresent = false;
    std::map<std::string, std::string> variables;
    for (std::size_t i = 0; i < request.headers.size(); ++i)
    {
        const HttpHeader &header = request.headers[i];
        if (!isSafeHeaderValue(header.value))
        {
            error = "Unsafe HTTP header value in CGI environment";
            return (false);
        }
        if (equalsIgnoreCase(header.name, "Content-Type"))
        {
            if (contentTypePresent)
            {
                error = "Duplicate CGI Content-Type";
                return (false);
            }
            contentTypePresent = true;
            addVariable(result, "CONTENT_TYPE", header.value);
            continue;
        }
        if (equalsIgnoreCase(header.name, "Content-Length") ||
            equalsIgnoreCase(header.name, "Proxy") ||
            equalsIgnoreCase(header.name, "Proxy-Connection") ||
            equalsIgnoreCase(header.name, "Transfer-Encoding") ||
            equalsIgnoreCase(header.name, "Connection") ||
            equalsIgnoreCase(header.name, "Keep-Alive") ||
            equalsIgnoreCase(header.name, "TE") ||
            equalsIgnoreCase(header.name, "Trailer") ||
            equalsIgnoreCase(header.name, "Upgrade"))
            continue;

        const std::string variable = headerVariableName(header.name);
        if (variable.empty())
        {
            error = "Invalid HTTP header name for CGI environment";
            return (false);
        }
        if (variables.find(variable) == variables.end())
            variables[variable] = header.value;
        else
            variables[variable] += ", " + header.value;
    }
    for (std::map<std::string, std::string>::const_iterator it =
         variables.begin(); it != variables.end(); ++it)
        addVariable(result, it->first, it->second);

    task = result;
    return (true);
}
