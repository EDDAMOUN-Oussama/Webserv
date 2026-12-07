#ifndef CGITASKBUILDER_HPP
#define CGITASKBUILDER_HPP

#include <cstddef>
#include <string>
#include <cctype>
#include <map>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>
#include "shared/CgiTypes.hpp"
#include "shared/ConfigTypes.hpp"
#include "http/httpRequest.hpp"

class CgiRequestContext
{
    public:
        std::string scriptPath;
        std::string scriptName;
        std::string pathInfo;
        std::string remoteAddress;
        unsigned short remotePort;

        CgiRequestContext();
};

class CgiTaskBuilder
{
    private:
        static bool equalsIgnoreCase(const std::string &a, const std::string &b);
        static std::string numberString(std::size_t number);
        static std::string headerVariableName(const std::string &headerName);
        static bool isSafeHeaderValue(const std::string &value);
        static bool isSafeVariable(const std::string &value);
        static void addVariable(CgiTask &task, const std::string &name, const std::string &value);

    public:
        bool build(const HttpRequest &request, const ServerConfig &server, const LocationConfig &location, const CgiRequestContext &context, CgiTask &task, std::string &error) const;
};

#endif
