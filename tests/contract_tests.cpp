#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "shared/ConfigTypes.hpp"
#include "shared/CgiTypes.hpp"
#include "shared/RequestOutcome.hpp"

#include "config/Router.hpp"
#include "http/httpRequest.hpp"
#include "http/httpResponse.hpp"
#include "http/requestparser.hpp"

#include "cgi/CgiTaskBuilder.hpp"
#include "cgi/CgiResponseParser.hpp"

static int g_tests = 0;

static void check(bool condition, const std::string &message)
{
    ++g_tests;

    if (!condition)
    {
        std::cerr << "FAIL [" << g_tests << "]: "
                  << message << std::endl;
        std::exit(EXIT_FAILURE);
    }
}

static void testConfigAndRouter()
{
    ServerConfig server;

    LocationConfig root;
    root.path = "/";
    root.root = "/srv/www";

    LocationConfig cgi;
    cgi.path = "/cgi";
    cgi.root = "/srv/cgi";
    cgi.cgiByExtension[".py"] = "/usr/bin/python3";

    server.locations.push_back(root);
    server.locations.push_back(cgi);

    Router router;

    check(router.matchLocation(server, "/index.html")
          == &server.locations[0],
          "Root location selection");

    check(router.matchLocation(server, "/cgi/hello.py")
          == &server.locations[1],
          "CGI location selection");

    check(router.matchLocation(server, "/cgi-extra/file.txt")
          == &server.locations[0],
          "Location prefix boundary");

    check(server.locations[1].cgiByExtension.find(".py")
          != server.locations[1].cgiByExtension.end(),
          "CGI extension is configured");

    check(server.locations[1].cgiByExtension.find(".php")
          == server.locations[1].cgiByExtension.end(),
          "Unconfigured extension is absent");

    std::string filePath;

    check(router.buildFilePath(server.locations[1],
                               "/cgi/hello.py", filePath),
          "Build CGI filesystem path");

    check(filePath == "/srv/cgi/hello.py",
          "CGI filesystem path is correct");

    check(!router.buildFilePath(server.locations[1],
                                "/cgi/../secret", filePath),
          "Reject parent-directory traversal");

    std::cout << "PASS: Config and Router" << std::endl;
}

static void testHttpRequest()
{
    RequestParser parser;
    ServerConfig server;
    HttpRequest request;
    std::size_t consumed = 0;

    std::string raw =
        "GET /cgi/hello.py?name=oussama HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "\r\n";

    check(parser.ParseRequest(raw, request, consumed, server) == 1,
          "Parse a complete GET request");

    check(request.requestLine.Method == "GET",
          "GET method");

    check(request.requestLine.path == "/cgi/hello.py",
          "Request path");

    check(request.requestLine.Query == "name=oussama",
          "Request query string");

    check(request.requestLine.Version == "HTTP/1.1",
          "HTTP version");

    check(consumed == raw.size(),
          "Consumed request bytes");

    // Incomplete POST body must not be accepted.
    raw =
        "POST /upload/test.txt HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Content-Length: 5\r\n"
        "\r\n"
        "ab";

    check(parser.ParseRequest(raw, request, consumed, server) == 0,
          "Incomplete POST requires more data");

    raw += "cde";

    check(parser.ParseRequest(raw, request, consumed, server) == 1,
          "Complete POST is accepted");

    check(request.body == "abcde",
          "POST body is correct");

    // Test an already valid chunked request.
    raw =
        "POST /upload/test.txt HTTP/1.1\r\n"
        "Host: localhost\r\n"
        "Transfer-Encoding: chunked\r\n"
        "\r\n"
        "4\r\n"
        "test\r\n"
        "0\r\n"
        "\r\n";

    check(parser.ParseRequest(raw, request, consumed, server) == 1,
          "Parse a valid chunked request");

    check(request.body == "test",
          "Decoded chunked body");

    std::cout << "PASS: Hassan HTTP Request" << std::endl;
}

static void testHttpResponse()
{
    ServerConfig server;
    Httpresponse response;

    response.version = "HTTP/1.1";
    response.statusCode = 200;
    response.reasonPhrase = reasonPhrase(200);
    response.body = "Hello";

    AddHeader(response, "Content-Type", "text/plain");
    SetContentLength(response);

    std::string bytes = BuildResponse(response);

    check(bytes.find("HTTP/1.1 200 OK\r\n") == 0,
          "Correct HTTP status line");

    check(bytes.find("Content-Type: text/plain\r\n")
          != std::string::npos,
          "Correct Content-Type header");

    check(bytes.find("Content-Length: 5\r\n")
          != std::string::npos,
          "Correct Content-Length");

    check(bytes.substr(bytes.size() - 5) == "Hello",
          "Correct response body");

    Httpresponse error = BuildErrorResponse(404, server);

    check(error.statusCode == 404,
          "Error response status");

    check(error.reasonPhrase == "Not Found",
          "Error response reason phrase");

    // HTTP responses must preserve binary bodies.
    response.body = std::string("A\0B", 3);
    SetContentLength(response);

    bytes = BuildResponse(response);

    check(bytes.find("Content-Length: 3\r\n")
          != std::string::npos,
          "Binary body length");

    check(bytes.substr(bytes.size() - 3)
          == std::string("A\0B", 3),
          "Binary response body is preserved");

    std::cout << "PASS: Hassan HTTP Response" << std::endl;
}

static void testSharedContracts()
{
    RequestOutcome outcome;
    HttpRequest request;
    CgiProcess process;

    check(outcome.kind == OUTCOME_RESPONSE,
          "Default RequestOutcome kind");

    check(!request.chunked,
          "Default HTTP request is not chunked");

    check(process.pid == -1,
          "Default CGI process PID");

    check(process.stdinFd == -1,
          "Default CGI stdin FD");

    check(process.stdoutFd == -1,
          "Default CGI stdout FD");

    outcome.kind = OUTCOME_CGI;
    outcome.cgiTask.interpreter = "/usr/bin/python3";
    outcome.cgiTask.scriptPath = "/srv/cgi/hello.py";

    check(outcome.kind == OUTCOME_CGI,
          "RequestOutcome accepts CGI kind");

    check(outcome.cgiTask.scriptPath == "/srv/cgi/hello.py",
          "RequestOutcome stores CGI task");

    std::cout << "PASS: Shared Contracts" << std::endl;
}

static void testCgiTaskBuilderContract()
{
    CgiTaskBuilder builder;
    CgiRequestContext context;

    HttpRequest request;
    request.requestLine.Method = "GET";
    request.requestLine.path = "/cgi/hello.py";
    request.requestLine.Target = "/cgi/hello.py";
    request.requestLine.Version = "HTTP/1.1";

    ServerConfig server;
    LocationConfig location;
    location.path = "/cgi";
    location.cgiByExtension[".py"] = "/usr/bin/python3";

    CgiTask task;
    std::string error;

    // Missing validated script path and client address.
    check(!builder.build(request, server, location,
                         context, task, error),
          "Reject an invalid CGI request context");

    check(!error.empty(),
          "CGI TaskBuilder returns an error description");

    std::cout << "PASS: CGI TaskBuilder contract" << std::endl;
}

static void testCgiResponseParser()
{
    CgiResponseParser parser;
    Httpresponse response;
    std::string error;

    const std::string raw =
        "Status: 201 Created\r\n"
        "Content-Type: text/plain\r\n"
        "\r\n"
        "Hello";

    check(parser.parse(raw, response, error),
          "Parse valid CGI output");

    check(response.statusCode == 201,
          "CGI Status header");

    check(response.body == "Hello",
          "CGI response body");

    check(!response.headers.empty(),
          "CGI response headers");

    const std::string invalid =
        "Content-Type: text/plain\r\n"
        "Content-Length: 99\r\n"
        "\r\n"
        "Hello";

    check(!parser.parse(invalid, response, error),
          "Reject mismatched CGI Content-Length");

    std::cout << "PASS: CGI Response Parser" << std::endl;
}

int main()
{
    testConfigAndRouter();
    testHttpRequest();
    testHttpResponse();
    testSharedContracts();
    testCgiTaskBuilderContract();
    testCgiResponseParser();

    std::cout << "--------------------------------" << std::endl;
    std::cout << "All contract tests passed: "
              << g_tests << " checks" << std::endl;

    return EXIT_SUCCESS;
}