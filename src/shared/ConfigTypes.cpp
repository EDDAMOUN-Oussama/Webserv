#include "shared/ConfigTypes.hpp"

LocationConfig::LocationConfig() : path("/"), maxBodySize(static_cast<std::size_t>(-1)), autoIndex(false), redirectStatus(0), uploadEnabled(false) {}

ServerConfig::ServerConfig() : host("127.0.0.1"), port(8080), root("./www/site1"), maxBodySize(1048576) {}
