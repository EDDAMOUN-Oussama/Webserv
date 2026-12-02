#ifndef CGIRESPONSEPARSER_HPP
#define CGIRESPONSEPARSER_HPP

#include <string>
#include "../http/httpResponse.hpp"

// Parses the CGI protocol header block. Hassan's HTTP writer serializes
// the resulting shared HttpResponse; this class never writes to a socket.
class CgiResponseParser
{
    private:
        static bool isHeaderName(const std::string &name);
        static bool equalsIgnoreCase(const std::string &a, const std::string &b);
        static std::string trim(const std::string &text);
        static bool readNumber(const std::string &text, std::size_t &number);
        static bool readStatus(const std::string &text, int &statusCode);

    public:
        bool parse(const std::string &raw, Httpresponse &response,
                   std::string &error) const;
};

#endif
