
#include "shared/HttpTypes.hpp"

HttpRequest::HttpRequest() : method(), target(), path(), query(), version(), headers(), body(), keepAlive(false) {}

HttpResponse::HttpResponse() : version("HTTP/1.1"), statusCode(200), headers(), body(), closeConnection(true) {}
