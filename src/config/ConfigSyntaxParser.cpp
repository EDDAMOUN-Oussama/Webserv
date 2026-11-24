
#include "config/ConfigSyntaxParser.hpp"
#include <sstream>

ConfigSyntaxParser::ConfigSyntaxParser(const std::vector<ConfigToken> &tokens): _tokens(tokens), _pos(0){}

bool ConfigSyntaxParser::atEnd() const
{
    return (_pos >= _tokens.size());
}

bool ConfigSyntaxParser::at(ConfigTokenType type) const
{
    return (!atEnd() && _tokens[_pos].getType() == type);
}

std::size_t ConfigSyntaxParser::currentLine() const
{
    if (!atEnd())
        return (_tokens[_pos].getLine());
    if (_tokens.empty())
        return (1);
    return (_tokens.back().getLine());
}

bool ConfigSyntaxParser::fail(std::size_t line, const std::string &message)
{
    std::ostringstream out;

    out << "ConfigParser: line " << line << ": " << message;
    _error = out.str();
    return (false);
}

bool ConfigSyntaxParser::expect(ConfigTokenType type, const std::string &description)
{
    if (!at(type))
        return (fail(currentLine(), "expected " + description));
    ++_pos;
    return (true);
}

bool ConfigSyntaxParser::readArgs(std::vector<std::string> &args)
{
    args.clear();
    while (!atEnd())
    {
        if (at(SEMICOLON))
        {
            ++_pos;
            return (true);
        }
        if (!at(WORD))
            return (fail(currentLine(), "expected ';' before block delimiter"));
        args.push_back(_tokens[_pos].getValue());
        ++_pos;
    }
    return (fail(currentLine(), "expected ';' before end of file"));
}

bool ConfigSyntaxParser::exactly(const std::string &name, const std::vector<std::string> &args, std::size_t count, std::size_t line)
{
    if (args.size() == count)
        return (true);
    std::ostringstream msg;

    msg << "'" << name << "' expects " << count
        << " argument(s), got " << args.size();
    return (fail(line, msg.str()));
}

bool ConfigSyntaxParser::once(std::set<std::string> &seen, const std::string &name, std::size_t line)
{
    if (!seen.insert(name).second)
        return (fail(line, "duplicate '" + name + "' directive"));
    return (true);
}

bool ConfigSyntaxParser::parse(std::vector<ServerConfig> &servers, std::string &error)
{
    std::vector<ServerConfig> parsed;

    while (!atEnd())
    {
        if (!at(WORD) || _tokens[_pos].getValue() != "server")
        {
            fail(currentLine(), "expected top-level 'server' block");
            error = _error;
            return (false);
        }
        ServerConfig server;
        std::vector<ListenEndpoint> listeners;

        if (!parseServer(server, listeners))
        {
            error = _error;
            return (false);
        }
        for (std::size_t i = 0; i < listeners.size(); ++i)
        {
            std::ostringstream key;
            key << listeners[i].getHost() << ":" << listeners[i].getPort();
            if (listenerConflicts(listeners[i]))
            {
                fail(currentLine(), "conflicting listener '" + key.str() + "'");
                error = _error;
                return (false);
            }
            _publishedListeners.push_back(listeners[i]);
            ServerConfig copy = server;
            copy.host = listeners[i].getHost();
            copy.port = listeners[i].getPort();
            parsed.push_back(copy);
        }
    }
    if (parsed.empty())
    {
        fail(1, "configuration must contain at least one server block");
        error = _error;
        return (false);
    }
    servers.swap(parsed);
    error.clear();
    return (true);
}

bool ConfigSyntaxParser::listenerConflicts(const ListenEndpoint &endpoint) const
{
    for (std::size_t i = 0; i < _publishedListeners.size(); ++i)
    {
        const ListenEndpoint &previous = _publishedListeners[i];
        if (previous.getPort() == endpoint.getPort() &&
            (previous.getHost() == endpoint.getHost() ||
             previous.getHost() == "0.0.0.0" ||
             endpoint.getHost() == "0.0.0.0"))
            return (true);
    }
    return (false);
}
