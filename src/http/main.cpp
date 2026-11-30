#include "http/httpResponse.hpp"
#include "cgi/CgiResponseParser.hpp"
#include <cassert>
#include <algorithm>
#include <cstdio>

static int parse(std::string wire, ParsedRequest &req, size_t limit = 32)
{
    size_t used = 0;
    return RequestParser(limit).ParseRequest(wire, req, used);
}

static RequestOutcome run(std::string method, std::string target,
                          const ServerConfig &server)
{
    ParsedRequest req;
    const std::string head = " HTTP/1.1\r\nHost: localhost:8080\r\n";
    std::string wire = method + " " + target + head;
    if (method == "POST")
        wire += "Content-Type: text/plain\r\nContent-Length: 3\r\n\r\nabc";
    else wire += "\r\n";
    assert(parse(wire, req) == 1);
    CgiRequestContext peer;
    peer.remoteAddress = "127.0.0.1";
    return handleResponse(req, server, peer);
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    ServerConfig server;
    LocationConfig site;
    site.root = argv[1];
    site.indexFile = "accueil.txt";
    site.methods.push_back("GET");
    server.locations.push_back(site);
    LocationConfig app = site;
    app.path = "/app/";
    app.methods.push_back("POST");
    app.methods.push_back("DELETE");
    app.cgiByExtension[".py"] = "/usr/bin/python3";
    app.uploadDirectory = app.root;
    app.uploadEnabled = true;
    server.locations.push_back(app);
    ParsedRequest req;
    std::string head = "POST / HTTP/1.1\r\nHost: localhost\r\n";
    assert(parse(head, req) == 0);
    assert(parse(head + "Content-Length: 33\r\n\r\n", req) == 413);
    std::string chunk = head + "Transfer-Encoding: chunked\r\n\r\n";
    assert(parse(chunk + "3\r\nabc\r\n0\r\n\r\n", req) == 1);
    assert(req.body == "abc");
    assert(parse(chunk + "3\r\nabc", req) == 0);
    assert(parse(chunk + "xx\r\n", req) == 400);
    assert(run("GET", "/", server).response.body == "bonjour");
    assert(run("GET", "/app/accueil.txt", server).response.body == "bonjour");
    assert(run("POST", "/accueil.txt", server).response.statusCode == 405);
    RequestOutcome cgi = run("POST", "/app/test.py/info?q=1", server);
    assert(cgi.kind == OUTCOME_CGI && cgi.cgiTask.stdinBody == "abc");
    const std::vector<std::string> &env = cgi.cgiTask.environment;
    assert(std::find(env.begin(), env.end(), "PATH_INFO=/info") != env.end());
    assert(std::find(env.begin(), env.end(), "QUERY_STRING=q=1") != env.end());
    assert(std::find(env.begin(), env.end(), "SCRIPT_NAME=/app/test.py") != env.end());
    assert(run("GET", "/app/missing.py", server).response.statusCode == 404);
    assert(run("POST", "/app/note.txt", server).response.statusCode == 201);
    assert(run("POST", "/app/note.txt", server).response.statusCode == 409);
    HttpResponse deleted = run("DELETE", "/app/note.txt", server).response;
    assert(deleted.statusCode == 204);
    assert(serializeHttp(deleted).find("Content-Length") == std::string::npos);
    server.locations[1].uploadEnabled = false;
    assert(run("POST", "/app/note.txt", server).response.statusCode == 403);
    server.locations[0].redirectStatus = 302;
    server.locations[0].redirectTarget = "/app/";
    assert(run("GET", "/", server).response.statusCode == 302);
    HttpResponse response;
    std::string error;
    assert(CgiResponseParser().parse("Content-Type: text/plain\r\n\r\nabc",
                                     response, error));
    assert(serializeHttp(response).find("Content-Length: 3\r\n") != std::string::npos);
    server.locations[0].redirectStatus = 0;
    CgiRequestContext peer;
    RequestOutcome reply;
    size_t consumed = 100;
    std::string wire = "GET / HTTP/1.1\r\nHost: localhost\r\n";
    assert(handleInput(wire, server, peer, reply, consumed) == PARSE_NEED_MORE);
    assert(consumed == 0);
    wire += "\r\n";
    size_t first = wire.size();
    wire += "GET ";
    assert(handleInput(wire, server, peer, reply, consumed) == PARSE_COMPLETE);
    assert(consumed == first && reply.response.body == "bonjour");
    server.errorPages[404] = site.root + "/accueil.txt";
    assert(run("GET", "/absent", server).response.body == "bonjour");
    std::cout << "OK - parcours HTTP et contrat CGI" << std::endl;
}
