#include "config/ConfigSyntaxParser.hpp"
#include <sstream>

bool ConfigSyntaxParser::serverDirective(const std::string &name, const std::vector<std::string> &args, ServerConfig &server, std::vector<ListenEndpoint> &listeners, std::set<std::string> &seen, std::size_t line)
{
    if (name == "listen")
    {
        if (!exactly(name, args, 1, line))
            return (false);
        ListenEndpoint endpoint("0.0.0.0", 8080);
        if (!parseListen(args[0], endpoint))
            return (fail(line, "invalid listen address or port: '" + args[0] + "'"));
        for (std::size_t i = 0; i < listeners.size(); ++i)
            if (listeners[i].getHost() == endpoint.getHost() && listeners[i].getPort() == endpoint.getPort())
                return (fail(line, "duplicate listen endpoint"));
        listeners.push_back(endpoint);
        return (true);
    }
    if (name == "root")
    {
        if (!once(seen, name, line) || !exactly(name, args, 1, line))
            return (false);
        if (args[0].empty()) 
            return (fail(line, "root path cannot be empty"));
        server.root = args[0];
        return (true);
    }
    if (name == "client_max_body_size")
    {
        if (!once(seen, name, line) || !exactly(name, args, 1, line))
            return (false);
        if (!parseBodySize(args[0], server.maxBodySize))
            return (fail(line, "invalid client_max_body_size"));
        return (true);
    }
    if (name == "error_page")
    {
        if (args.size() < 2)
            return (fail(line, "error_page expects status code(s) and a file path"));
        const std::string &path = args.back();
        if (path.empty())
            return (fail(line, "error_page path cannot be empty"));
        for (std::size_t i = 0; i + 1 < args.size(); ++i)
        {
            std::size_t code = 0;
            if (!parseDecimal(args[i], code) || code < 400 || code > 599)
                return (fail(line, "invalid error_page status: '" + args[i] + "'"));
            if (server.errorPages.find(static_cast<int>(code)) != server.errorPages.end())
                return (fail(line, "duplicate error_page status: '" + args[i] + "'"));
            server.errorPages[static_cast<int>(code)] = path;
        }
        return (true);
    }
    return (fail(line, "unknown or misplaced server directive '" + name + "'"));
    }

bool ConfigSyntaxParser::parseServer(ServerConfig &server, std::vector<ListenEndpoint> &listeners)
{
        ++_pos;
        if (!expect(OPEN_BRACE, "'{' after server"))
            return (false);
        std::set<std::string> seen;
        std::set<std::string> paths;
        while (!atEnd() && !at(CLOSE_BRACE))
        {
            if (!at(WORD)) 
                return (fail(currentLine(), "expected directive or location inside server"));
            const std::size_t directiveLine = currentLine();
            const std::string name = _tokens[_pos].getValue();
            if (name == "server")
                return (fail(directiveLine, "nested server block is not allowed"));
            if (name == "location")
            {
                LocationConfig location;
                if (!parseLocation(location))
                    return (false);
                if (!paths.insert(location.path).second)
                    return (fail(directiveLine, "duplicate location path '" + location.path + "'"));
                server.locations.push_back(location);
            }
            else
            {
                ++_pos;
                std::vector<std::string> args;
                if (!readArgs(args))
                    return (false);
                if (!serverDirective(name, args, server, listeners, seen, directiveLine))
                    return (false);
            }
        }
        if (!expect(CLOSE_BRACE, "'}' closing server block"))
            return (false);
        if (listeners.empty())
            listeners.push_back(ListenEndpoint(server.host, server.port));
        if (paths.find("/") == paths.end())
        {
            LocationConfig fallback;
            fallback.path = "/";
            server.locations.push_back(fallback);
        }
        for (std::size_t i = 0; i < server.locations.size(); ++i)
        {
            if (server.locations[i].root.empty())
                server.locations[i].root = server.root;
            if (server.locations[i].indexFile.empty())
                server.locations[i].indexFile = "index.html";
            if (server.locations[i].methods.empty())
                server.locations[i].methods.push_back("GET");
        }
        return (true);
    }

