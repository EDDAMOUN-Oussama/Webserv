
#ifndef HTTPTYPES_HPP
#define HTTPTYPES_HPP

#include <string>
#include <vector>

/*
** SHARED CONTRACT: HTTP
**
** OWNER: Hassan (HTTP Request/Response Handling)
**
** HASSAN (HTTP):
** - Parses HTTP requests and validates their syntax.
** - Constructs HttpRequest objects.
** - Handles GET, POST and DELETE methods.
** - Creates HttpResponse objects.
** - Decodes chunked request bodies.
** - Serializes HTTP responses.
**
** REDOUANE (CORE):
** - Receives bytes from connected clients.
** - Passes received bytes to HttpParser.
** - Monitors client sockets using the EventLoop.
** - Sends serialized HttpResponse data to clients.
** - Manages client connection persistence.
**
** OUSSAMA (CONFIG + CGI):
** - Reads HttpRequest data to prepare CGI execution.
** - Uses method, query, headers and body.
** - Constructs the CGI environment variables.
** - Passes the decoded request body to CGI stdin.
**
** IMPORTANT:111
** - The body is stored in std::string.
** - HTTP bodies may contain binary data.
** - Always use body.size(), never strlen().
** - A request may arrive in multiple recv() calls.
** - Do not modify shared fields without team review.
*/

// class HttpHeader
// {
//     public:
//         std::string name;
//         std::string value;
// };

// typedef std::vector<HttpHeader> HeaderList;

// class HttpRequest
// {
//     public:
//         std::string method;
//         std::string target;
//         std::string path;
//         std::string query;
//         std::string version;
//         HeaderList headers;
//         std::string body;
//         bool keepAlive;

//         HttpRequest();
// };

// class HttpResponse
// {
//     public:
//         std::string version;
//         int statusCode;
//         HeaderList headers;
//         std::string body;
//         bool closeConnection;

//         HttpResponse();
// };

enum ParseStatus
{
    PARSE_NEED_MORE,
    PARSE_COMPLETE,
    PARSE_INVALID
};

#endif
