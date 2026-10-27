#ifndef WS_SHARED_CONFIGTYPES_HPP
#define WS_SHARED_CONFIGTYPES_HPP

// SHARED CONTRACT -- owner of implementation: Oussama (Config/CGI).
// Used by Oussama to construct/validate config, by Redouane to bind/listen,
// and by Hassan to decide allowed methods, roots, errors, uploads and CGI.
// Freeze these public field names before separate branch work; changes need review.

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace ws {

struct LocationConfig {
    std::string path;                 // Example: "/images"; selected by Router.
    std::string root;                 // Root for requests routed here.
    std::string indexFile;            // Default filename for a directory.
    bool autoIndex;                   // Whether directory listing is enabled.
    std::vector<std::string> methods; // GET, POST, DELETE where allowed.
    int redirectStatus;               // 0 = no redirection.
    std::string redirectTarget;
    bool uploadEnabled;
    std::string uploadDirectory;
    std::map<std::string, std::string> cgiByExtension; // ".py" -> interpreter path.

    LocationConfig()
        : path("/"), autoIndex(false), redirectStatus(0),
          uploadEnabled(false) {}
};

struct ServerConfig {
    std::string host;                 // Interface to bind, e.g. 127.0.0.1.
    unsigned short port;              // Listening port.
    std::string root;                 // Default document root.
    std::size_t maxBodySize;          // Configurable request-body limit in bytes.
    std::map<int, std::string> errorPages;
    std::vector<LocationConfig> locations;

    ServerConfig()
        : host("127.0.0.1"), port(8080), root("./www/site1"),
          maxBodySize(1048576) {}
};

} // namespace ws
#endif
