#include "config/Router.hpp"

namespace ws {
const LocationConfig *Router::matchLocation(const ServerConfig &server,
                                            const std::string &urlPath) const
{
    // OUSSAMA: this initial longest-prefix match accepts /app and /app/*,
    // but prevents /app from matching /apple. Expand only if team agrees.
    const LocationConfig *best = NULL;
    std::size_t bestLength = 0;
    for (std::size_t i = 0; i < server.locations.size(); ++i) {
        const LocationConfig &loc = server.locations[i];
        const std::string &prefix = loc.path;
        if (prefix.empty() || urlPath.compare(0, prefix.size(), prefix) != 0)
            continue;
        bool boundary = prefix == "/" || prefix[prefix.size() - 1] == '/' ||
                        urlPath.size() == prefix.size() ||
                        (urlPath.size() > prefix.size() && urlPath[prefix.size()] == '/');
        if (boundary && (!best || prefix.size() > bestLength)) {
            best = &loc;
            bestLength = prefix.size();
        }
    }
    return best;
}
} // namespace ws
