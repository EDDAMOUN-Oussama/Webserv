#include "http/HttpHandler.hpp"

namespace ws {
RequestOutcome HttpHandler::handle(const HttpRequest &request,
                                   const ServerConfig &server,
                                   const LocationConfig *location) const
{
    // HASSAN TODO: check allowed method, safe path resolution, redirects,
    // static files, directory/index/autoindex, upload, DELETE and CGI dispatch.
    // On CGI route, return kind=OUTCOME_CGI with filled CgiTask (do NOT wait).
    (void)request;
    (void)server;
    (void)location;
    RequestOutcome result;
    result.kind = OUTCOME_RESPONSE;
    result.response.statusCode = 501;
    result.response.body = "Not implemented (Webserv scaffold).\n";
    return result;
}
} // namespace ws
