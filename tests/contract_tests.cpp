// Shared contract tests: everyone should run after changes to common headers.
#include <cassert>
#include <string>
#include <vector>
#include "shared/ConfigTypes.hpp"
#include "shared/HttpTypes.hpp"
#include "shared/CgiTypes.hpp"
#include "shared/RequestOutcome.hpp"
#include "config/Router.hpp"
#include "http/HttpResponse.hpp"
#include "core/EventLoop.hpp"

int main()
{
    ws::ServerConfig server;
    ws::LocationConfig root;
    root.path = "/";
    ws::LocationConfig upload;
    upload.path = "/upload";
    server.locations.push_back(root);
    server.locations.push_back(upload);
    ws::Router router;
    assert(router.matchLocation(server, "/upload/a.txt") == &server.locations[1]);
    assert(router.matchLocation(server, "/uploads") == &server.locations[0]);

    ws::HttpResponse response;
    response.statusCode = 200;
    response.body = "Hello";
    std::string bytes = ws::HttpResponseWriter::serialize(response);
    assert(bytes.find("HTTP/1.1 200 OK\r\n") == 0);
    assert(bytes.find("Content-Length: 5\r\n") != std::string::npos);
    assert(bytes.substr(bytes.size() - 5) == "Hello");

    ws::EventLoop loop;
    assert(loop.add(42, POLLIN));
    assert(!loop.add(42, POLLIN));
    assert(loop.update(42, POLLOUT));
    assert(loop.remove(42));
    assert(!loop.remove(42));

    ws::RequestOutcome outcome;
    ws::HttpRequest request;
    ws::CgiProcess process;
    assert(outcome.kind == ws::OUTCOME_RESPONSE);
    assert(!request.keepAlive);
    assert(process.stdinFd == -1);
    return 0;
}
