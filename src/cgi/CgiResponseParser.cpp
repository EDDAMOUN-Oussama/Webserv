#include "cgi/CgiResponseParser.hpp"

#include <cctype>
#include <limits>

bool CgiResponseParser::equalsIgnoreCase(const std::string &a,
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

bool CgiResponseParser::isHeaderName(const std::string &name)
{
    if (name.empty())
        return (false);
    for (std::size_t i = 0; i < name.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(name[i]);
        if (!std::isalnum(c) && c != '-')
            return (false);
    }
    return (true);
}

std::string CgiResponseParser::trim(const std::string &text)
{
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && (text[begin] == ' ' || text[begin] == '\t'))
        ++begin;
    while (end > begin && (text[end - 1] == ' ' || text[end - 1] == '\t'))
        --end;
    return (text.substr(begin, end - begin));
}

bool CgiResponseParser::readNumber(const std::string &text,
                                   std::size_t &number)
{
    if (text.empty())
        return (false);
    std::size_t result = 0;
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        if (!std::isdigit(c))
            return (false);
        const std::size_t digit = static_cast<std::size_t>(c - '0');
        if (result > (std::numeric_limits<std::size_t>::max() - digit) / 10)
            return (false);
        result = result * 10 + digit;
    }
    number = result;
    return (true);
}

bool CgiResponseParser::readStatus(const std::string &text, int &statusCode)
{
    if (text.size() < 3)
        return (false);
    if (!std::isdigit(static_cast<unsigned char>(text[0])) ||
        !std::isdigit(static_cast<unsigned char>(text[1])) ||
        !std::isdigit(static_cast<unsigned char>(text[2])))
        return (false);
    if (text.size() > 3 && text[3] != ' ')
        return (false);
    statusCode = (text[0] - '0') * 100 + (text[1] - '0') * 10 +
                 (text[2] - '0');
    return (statusCode >= 100 && statusCode <= 599);
}

bool CgiResponseParser::parse(const std::string &raw,
                              HttpResponse &response, std::string &error) const
{
    error.clear();
    const std::size_t crlfEnd = raw.find("\r\n\r\n");
    const std::size_t lfEnd = raw.find("\n\n");
    std::size_t headerEnd = std::string::npos;
    std::size_t delimiterSize = 0;
    if (crlfEnd != std::string::npos)
    {
        headerEnd = crlfEnd;
        delimiterSize = 4;
    }
    if (lfEnd != std::string::npos &&
        (headerEnd == std::string::npos || lfEnd < headerEnd))
    {
        headerEnd = lfEnd;
        delimiterSize = 2;
    }
    if (headerEnd == std::string::npos || headerEnd > 16384)
    {
        error = "CGI returned no valid header terminator";
        return (false);
    }

    HttpResponse parsed;
    parsed.body.assign(raw, headerEnd + delimiterSize,
                       raw.size() - headerEnd - delimiterSize);
    parsed.statusCode = 200;
    bool hasStatus = false;
    bool hasContentType = false;
    bool hasLocation = false;
    bool hasContentLength = false;
    std::size_t contentLength = 0;

    std::size_t cursor = 0;
    while (cursor < headerEnd)
    {
        std::size_t end = raw.find('\n', cursor);
        if (end == std::string::npos || end > headerEnd)
            end = headerEnd;
        std::string line = raw.substr(cursor, end - cursor);
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        if (line.empty())
        {
            error = "CGI header block contains an unexpected empty line";
            return (false);
        }

        const std::size_t colon = line.find(':');
        if (colon == std::string::npos)
        {
            error = "Malformed CGI header";
            return (false);
        }
        const std::string name = line.substr(0, colon);
        const std::string value = trim(line.substr(colon + 1));
        if (!isHeaderName(name))
        {
            error = "Invalid CGI header name";
            return (false);
        }
        for (std::size_t i = 0; i < value.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(value[i]);
            if (c < 32 && c != '\t')
            {
                error = "Invalid control character in CGI header value";
                return (false);
            }
            if (c == 127)
            {
                error = "Invalid DEL in CGI header value";
                return (false);
            }
        }

        if (equalsIgnoreCase(name, "Status"))
        {
            if (hasStatus || !readStatus(value, parsed.statusCode))
            {
                error = "Invalid or duplicate CGI Status header";
                return (false);
            }
            hasStatus = true;
        }
        else if (equalsIgnoreCase(name, "Content-Length"))
        {
            if (hasContentLength || !readNumber(value, contentLength))
            {
                error = "Invalid or duplicate CGI Content-Length";
                return (false);
            }
            hasContentLength = true;
        }
        else if (equalsIgnoreCase(name, "Transfer-Encoding") ||
                 equalsIgnoreCase(name, "Connection") ||
                 equalsIgnoreCase(name, "Keep-Alive"))
        {
            error = "CGI attempted to set a hop-by-hop HTTP header";
            return (false);
        }
        else
        {
            if (equalsIgnoreCase(name, "Content-Type"))
            {
                if (hasContentType || value.empty())
                {
                    error = "Invalid or duplicate CGI Content-Type";
                    return (false);
                }
                hasContentType = true;
            }
            if (equalsIgnoreCase(name, "Location"))
                hasLocation = true;
            HttpHeader header;
            header.name = name;
            header.value = value;
            parsed.headers.push_back(header);
        }

        cursor = end + 1;
    }

    if (!hasContentType && !hasLocation)
    {
        error = "CGI response requires Content-Type or Location";
        return (false);
    }
    if (!hasStatus && hasLocation)
        parsed.statusCode = 302;
    if (hasContentLength && contentLength != parsed.body.size())
    {
        error = "CGI Content-Length does not match output size";
        return (false);
    }

    response = parsed;
    return (true);
}
