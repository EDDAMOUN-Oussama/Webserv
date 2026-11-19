#include "config/Router.hpp"

bool Router::matchesLocation(const std::string &prefix, const std::string &urlPath)
{
    if (prefix.empty() || prefix.size() > urlPath.size())
        return (false);
    if (urlPath.compare(0, prefix.size(), prefix) != 0)
        return (false);
    if (prefix == "/" || prefix[prefix.size() - 1] == '/' || urlPath.size() == prefix.size())
        return (true);
    return (urlPath[prefix.size()] == '/');
}

bool Router::hasParentTraversal(const std::string &urlPath)
{
    std::size_t start = 0;

    while (start < urlPath.size())
    {
        std::size_t end = urlPath.find('/', start);
        if (end == std::string::npos)
            end = urlPath.size();
        if (end - start == 2 && urlPath.compare(start, 2, "..") == 0)
            return (true);
        if (end == urlPath.size())
            break;
        start = end + 1;
    }
    return (false);
}

const LocationConfig *Router::matchLocation(const ServerConfig &server, const std::string &urlPath) const
{
    const LocationConfig *best = NULL;
    std::size_t bestLength = 0;

    for (std::size_t i = 0; i < server.locations.size(); ++i)
    {
        const LocationConfig &location = server.locations[i];
        const std::string &prefix = location.path;
        if (prefix.size() <= bestLength)
            continue;
        if (!matchesLocation(prefix, urlPath))
            continue;
        best = &location;
        bestLength = prefix.size();
    }
    return (best);
}

bool Router::buildFilePath(const LocationConfig &location, const std::string &urlPath, std::string &filePath) const
{
    const std::string &prefix = location.path;
    const std::string &root = location.root;

    if (root.empty() || !matchesLocation(prefix, urlPath))
        return (false);

    if (urlPath.find('\0') != std::string::npos || root.find('\0') != std::string::npos || hasParentTraversal(urlPath))
        return (false);
    std::string remainder;
    if (prefix == "/")
        remainder = urlPath.substr(1);
    else
        remainder = urlPath.substr(prefix.size());
    std::string result = root;
    if (!remainder.empty())
    {
        const bool rootEndsWithSlash = (result[result.size() - 1] == '/');
        const bool remainderStartsWithSlash = (remainder[0] == '/');
        if (rootEndsWithSlash && remainderStartsWithSlash)
            result += remainder.substr(1);
        else if (!rootEndsWithSlash && !remainderStartsWithSlash)
            result += "/" + remainder;
        else
            result += remainder;
    }
    filePath.swap(result);
    return (true);
}