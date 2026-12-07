#include "shared/ConfigTypes.hpp"

/*this is the first of changed*/
LocationConfig::LocationConfig() : path("/"), maxBodySize(static_cast<std::size_t>(-1)), autoIndex(false), redirectStatus(0), uploadEnabled(false) {}
/*this is the end of changed*/

ServerConfig::ServerConfig() : host("127.0.0.1"), port(8080), root("./www/site1"), maxBodySize(1048576) {}
