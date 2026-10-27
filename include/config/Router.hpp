#ifndef WS_CONFIG_ROUTER_HPP
#define WS_CONFIG_ROUTER_HPP

// OUSSAMA owns matching rules. Used by Hassan when dispatching each request.
// Input: selected ServerConfig and normalized URL path.
// Output: pointer to best matching location (or NULL); config must stay alive.

#include "shared/ConfigTypes.hpp"

namespace ws {
class Router {
public:
    const LocationConfig *matchLocation(const ServerConfig &server,
                                        const std::string &urlPath) const;
};
} // namespace ws
#endif
