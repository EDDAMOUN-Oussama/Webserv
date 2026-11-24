#include "config/ConfigParser.hpp"
#include "config/ConfigLexer.hpp"
#include "config/ConfigSyntaxParser.hpp"
#include <exception>
#include <fstream>
#include <new>
#include <sstream>

bool ConfigParser::parseFile(const std::string &filename, std::vector<ServerConfig> &servers, std::string &error) const
{
    servers.clear();
    error.clear();
    try
    {
        std::ifstream input(filename.c_str());
        if (!input)
        {
            error = "cannot open configuration file: " + filename;
            return (false);
        }
        std::ostringstream buffer;
        buffer << input.rdbuf();
        if (input.bad() || buffer.bad())
        {
            error = "cannot read configuration file: " + filename;
            return (false);
        }
        ConfigLexer lexer;
        std::vector<ConfigToken> tokens;
        if (!lexer.tokenize(buffer.str(), tokens, error))
            return (false);
        ConfigSyntaxParser parser(tokens);
        return (parser.parse(servers, error));
    }
    catch (const std::bad_alloc &)
    {
        servers.clear();
        error = "not enough memory to parse configuration";
        return (false);
    }
    catch (const std::exception &e)
    {
        servers.clear();
        error = std::string("configuration parsing failed: ") + e.what();
        return (false);
    }
}
