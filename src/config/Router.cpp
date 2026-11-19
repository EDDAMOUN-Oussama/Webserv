#include "config/Router.hpp"

const LocationConfig *Router::matchLocation(const ServerConfig &server, const std::string &urlPath) const
{
    const LocationConfig *best = NULL;
    std::size_t bestLength = 0;

    for (std::size_t i = 0; i < server.locations.size(); ++i)
    {
        const LocationConfig &location = server.locations[i];
        const std::string &prefix = location.path;
        if (prefix.empty() || prefix.size() > urlPath.size())
            continue;
        if (prefix.size() <= bestLength)
            continue;
        if (urlPath.compare(0, prefix.size(), prefix) != 0)
            continue;
        const bool boundary =
            prefix == "/" ||
            prefix[prefix.size() - 1] == '/' ||
            urlPath.size() == prefix.size() ||
            (urlPath.size() > prefix.size() &&
             urlPath[prefix.size()] == '/');
        if (!boundary)
            continue;
        best = &location;
        bestLength = prefix.size();
    }
    return (best);
}
