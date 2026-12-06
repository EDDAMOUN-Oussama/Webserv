#include "config/ConfigSyntaxParser.hpp"
#include <cctype>
#include <utility>

bool ConfigSyntaxParser::locationDirective(const std::string &name, const std::vector<std::string> &args,
                           LocationConfig &location, std::set<std::string> &seen, std::size_t line)
{
        if (name == "root" || name == "index" || name == "autoindex" || name == "methods" ||
            name == "upload_store" || name == "return")
        {
            if (!once(seen, name, line)) 
                return (false);
/*this is the first of changed*/
        }
        if (name == "client_max_body_size")
        {
            if (!once(seen, name, line) || !exactly(name, args, 1, line))
                return false;
            return parseBodySize(args[0], location.maxBodySize) || fail(line, "invalid body size");
/*this is the end of changed*/
        }
        if (name == "root" || name == "index")
        {
            if (!exactly(name, args, 1, line)) 
                return (false);
            if (args[0].empty())
                return (fail(line, name + " cannot be empty"));
            if (name == "root") 
                location.root = args[0];
            else
                location.indexFile = args[0];
            return (true);
        }
        if (name == "autoindex")
        {
            if (!exactly(name, args, 1, line))
                return (false);
            if (args[0] != "on" && args[0] != "off") 
                return (fail(line, "autoindex expects 'on' or 'off'"));
            location.autoIndex = (args[0] == "on");
            return (true);
        }
        if (name == "methods")
        {
            if (args.empty())
                return (fail(line, "methods requires at least one HTTP method"));
            for (std::size_t i = 0; i < args.size(); ++i)
            {
                if (args[i] != "GET" && args[i] != "POST" && args[i] != "DELETE")
                    return (fail(line, "unsupported HTTP method '" + args[i] + "'"));
                for (std::size_t j = 0; j < location.methods.size(); ++j)
                    if (location.methods[j] == args[i]) 
                        return (fail(line, "duplicate HTTP method '" + args[i] + "'"));
                location.methods.push_back(args[i]);
            }
            return (true);
        }
        if (name == "upload_store")
        {
            if (!exactly(name, args, 1, line))
                return (false);
            if (args[0].empty()) 
                return (fail(line, "upload_store cannot be empty"));
            location.uploadEnabled = true;
            location.uploadDirectory = args[0];
            return (true);
        }
        if (name == "cgi")
        {
            if (!exactly(name, args, 2, line)) 
                return (false);
            if (args[0].size() < 2 || args[0][0] != '.' || args[1].empty())
                return (fail(line, "cgi expects an extension such as .py and an interpreter path"));
            if (!std::isalpha(static_cast<unsigned char>(args[0][1])))
                return (fail(line, "CGI extension must start with a letter"));    
            for (std::size_t i = 2; i < args[0].size(); ++i)
                if (!std::isalnum(static_cast<unsigned char>(args[0][i])))
                    return (fail(line, "invalid CGI extension"));
            if (!location.cgiByExtension.insert(std::make_pair(args[0], args[1])).second)
                return (fail(line, "duplicate CGI extension '" + args[0] + "'"));
            return (true);
        }
        if (name == "return")
        {
            if (!exactly(name, args, 2, line)) 
                return (false);
            std::size_t code = 0;
            if (!parseDecimal(args[0], code) || (code != 301 && code != 302 && code != 303 && code != 307 && code != 308))
                return (fail(line, "unsupported redirect status (use 301, 302, 303, 307 or 308)"));
            if (args[1].empty()) 
                return (fail(line, "redirect target cannot be empty"));
            location.redirectStatus = static_cast<int>(code);
            location.redirectTarget = args[1];
            return (true);
        }
        return (fail(line, "unknown or misplaced location directive '" + name + "'"));
    }

bool ConfigSyntaxParser::parseLocation(LocationConfig &location)
{
        const std::size_t line = currentLine();
        ++_pos;
        if (!at(WORD)) 
            return (fail(currentLine(), "expected URL path after 'location'"));
        location.path = _tokens[_pos].getValue();
        if (!isSafeLocationPath(location.path)) 
            return (fail(line, "invalid location path '" + location.path + "'"));
        ++_pos;
        if (!expect(OPEN_BRACE, "'{' after location path")) 
            return (false);
        std::set<std::string> seen;
        while (!atEnd() && !at(CLOSE_BRACE))
        {
            if (!at(WORD)) 
                return (fail(currentLine(), "expected directive name inside location"));
            const std::size_t directiveLine = currentLine();
            const std::string name = _tokens[_pos++].getValue();
            if (name == "server" || name == "location")
                return (fail(directiveLine, "nested server/location blocks are not supported"));
            std::vector<std::string> args;
            if (!readArgs(args)) 
                return (false);
            if (!locationDirective(name, args, location, seen, directiveLine)) 
                return (false);
        }
        return (expect(CLOSE_BRACE, "'}' closing location block"));
    }

