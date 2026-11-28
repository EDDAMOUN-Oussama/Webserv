#include "config/ConfigSyntaxParser.hpp"
#include <cctype>
#include <limits>

bool ConfigSyntaxParser::parseDecimal(const std::string &s, std::size_t &out)
{
        if (s.empty()) 
            return (false);
        std::size_t n = 0;
        for (std::size_t i = 0; i < s.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(s[i]);
            if (!std::isdigit(c))
                return (false);
            const unsigned digit = static_cast<unsigned>(c - '0');
            if (n > (std::numeric_limits<std::size_t>::max() - digit) / 10)
                return (false);
            n = n * 10 + digit;
        }
        out = n;
        return (true);
    }

bool ConfigSyntaxParser::parseBodySize(const std::string &text, std::size_t &size)
{
    if (text.empty()) 
        return (false);
    std::string number = text;
    std::size_t multiplier = 1;
    const char last = text[text.size() - 1];
    if (last == 'k' || last == 'K')
    {
        multiplier = 1024;
        number.erase(number.size() - 1);
    }
    else if (last == 'm' || last == 'M')
    {
        multiplier = 1024 * 1024;
        number.erase(number.size() - 1);
    }
    else if (last == 'g' || last == 'G')
    {
        multiplier = static_cast<std::size_t>(1024) * 1024 * 1024;
        number.erase(number.size() - 1); 
    }
    std::size_t base = 0;
    if (!parseDecimal(number, base)) 
        return (false);
    if (base > std::numeric_limits<std::size_t>::max() / multiplier) 
        return (false);
    size = base * multiplier;
    return (true);
    }

bool ConfigSyntaxParser::isValidIpv4(const std::string &host)
{
    std::size_t start = 0;
    int segments = 0;

    while (start < host.size())
    {
        std::size_t end = host.find('.', start);
        std::string text;
        if (end == std::string::npos)
            text = host.substr(start);
        else
            text = host.substr(start, end - start);
        std::size_t value = 0;
        if (text.empty() || text.size() > 3 || !parseDecimal(text, value) || value > 255)
            return (false);
        ++segments;
        if (end == std::string::npos)
            break;
        start = end + 1;
    }
    return (segments == 4 && !host.empty() && host[host.size() - 1] != '.');
}

bool ConfigSyntaxParser::isValidHost(const std::string &host)
{
    if (host == "*")
        return (true);
    if (host.empty() || host[0] == '-' || host[host.size() - 1] == '-')
        return (false);

    bool numeric = true;
    for (std::size_t i = 0; i < host.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(host[i]);
        if (!std::isdigit(c) && c != '.')
            numeric = false;
        if (!std::isalnum(c) && c != '.' && c != '-')
            return (false);
        if (c == '.' && (i == 0 || i + 1 == host.size() || host[i - 1] == '.'))
            return (false);
    }
    if (numeric)
        return (isValidIpv4(host));
    return (true);
}

bool ConfigSyntaxParser::parseListen(const std::string &arg, ListenEndpoint &out)
{
        std::string host = "0.0.0.0";
        std::string portText = arg;
        const std::size_t colon = arg.find(':');
        if (colon != std::string::npos)
        {
            if (arg.find(':', colon + 1) != std::string::npos) 
                return (false);
            host = arg.substr(0, colon);
            portText = arg.substr(colon + 1);
            if (!isValidHost(host)) 
                return (false);
            if (host == "*") 
                host = "0.0.0.0";
        }
        std::size_t port = 0;
        if (!parseDecimal(portText, port) || port == 0 || port > 65535) 
            return (false);
        out = ListenEndpoint(host, static_cast<unsigned short>(port));
        return (true);
    }

bool ConfigSyntaxParser::isSafeLocationPath(const std::string &path)
{
        if (path.empty() || path[0] != '/') 
            return (false);
        for (std::size_t i = 0; i < path.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(path[i]);
            if (c < 32 || c == 127 || c == '?' || c == '#' || c == '\\')
               return (false);
        }
        std::size_t start = 1;
        while (start < path.size())
        {
            const std::size_t end = path.find('/', start);
            std::string part;
            if (end == std::string::npos)
                part = path.substr(start);
            else
                part = path.substr(start, end - start);
            if (part == "." || part == ".." || part.empty())
                return (false);
            if (end == std::string::npos)
                break;
            start = end + 1;
        }
        return (true);
    }

