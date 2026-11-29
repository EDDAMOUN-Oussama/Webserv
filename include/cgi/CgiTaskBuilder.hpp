#ifndef CGITASKBUILDER_HPP
#define CGITASKBUILDER_HPP

#include <cstddef>
#include <string>
#include "shared/CgiTypes.hpp"
#include "shared/ConfigTypes.hpp"
#include "shared/HttpTypes.hpp"

/*
** Contract between HTTP/Core and CGI, defined and owned by Oussama.
** The HTTP/Router layer supplies the already validated, absolute scriptPath
** and the once-decoded scriptName.  CGI does not perform URL decoding or
** trust a filesystem path that has not been checked for root containment.
**
** Core supplies remoteAddress (required by CGI/1.1).  Remote port is optional.
** This class is separate from the team's shared types: no shared edits needed.
*/
class CgiRequestContext
{
    public:
        std::string scriptPath;
        std::string scriptName;
        std::string pathInfo;
        std::string remoteAddress;
        unsigned short remotePort;
        std::string serverName;

        CgiRequestContext();
};

class CgiTaskBuilder
{
    private:
        static bool equalsIgnoreCase(const std::string &a,
                                     const std::string &b);
        static std::string numberString(std::size_t number);
        static std::string headerVariableName(const std::string &headerName);
        static bool isSafeHeaderValue(const std::string &value);
        static bool isSafeVariable(const std::string &value);
        static void addVariable(CgiTask &task, const std::string &name,
                                const std::string &value);

    public:
        bool build(const HttpRequest &request, const ServerConfig &server,
                   const LocationConfig &location,
                   const CgiRequestContext &context,
                   CgiTask &task, std::string &error) const;
};

#endif
