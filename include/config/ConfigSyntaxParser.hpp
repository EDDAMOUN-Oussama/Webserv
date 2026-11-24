#ifndef CONFIGSYNTAXPARSER_HPP
#define CONFIGSYNTAXPARSER_HPP

#include "config/ConfigLexer.hpp"
#include "config/ListenEndpoint.hpp"
#include "shared/ConfigTypes.hpp"
#include <cstddef>
#include <set>
#include <string>
#include <vector>

// Oussama: implementation detail. Redouane and Hassan use ConfigParser only.
class ConfigSyntaxParser
{
    private:
        const std::vector<ConfigToken> &_tokens;
        std::size_t _pos;
        std::string _error;
        std::vector<ListenEndpoint> _publishedListeners;
    
        bool atEnd() const;
        bool at(ConfigTokenType type) const;
        std::size_t currentLine() const;
        bool fail(std::size_t line, const std::string &message);
        bool expect(ConfigTokenType type, const std::string &description);
        static bool parseDecimal(const std::string &s, std::size_t &out);
        static bool parseBodySize(const std::string &text, std::size_t &size);
        static bool isValidHost(const std::string &host);
        static bool isValidIpv4(const std::string &host);
        static bool parseListen(const std::string &arg, ListenEndpoint &out);
        static bool isSafeLocationPath(const std::string &path);
        bool readArgs(std::vector<std::string> &args);
        bool exactly(const std::string &name, const std::vector<std::string> &args,
                     std::size_t count, std::size_t line);
        bool once(std::set<std::string> &seen, const std::string &name, std::size_t line);
        bool serverDirective(const std::string &name, const std::vector<std::string> &args,
                             ServerConfig &server, std::vector<ListenEndpoint> &listeners,
                             std::set<std::string> &seen, std::size_t line);
        bool locationDirective(const std::string &name, const std::vector<std::string> &args,
                               LocationConfig &location, std::set<std::string> &seen, std::size_t line);
        bool parseLocation(LocationConfig &location);
        bool parseServer(ServerConfig &server, std::vector<ListenEndpoint> &listeners);
        bool listenerConflicts(const ListenEndpoint &endpoint) const;
        
    public:
        explicit ConfigSyntaxParser(const std::vector<ConfigToken> &tokens);
        bool parse(std::vector<ServerConfig> &servers, std::string &error);
};

#endif
