#include "requestparser.hpp"
#include "httpResponse.hpp"
int main()
{
    std::string req = "GET /site1 HTTP/1.1\r\n"
                      "Host: localhost:8080\r\n"
                      "\r\n";

    HttpRequest request;
    size_t pos = 0;
    RequestParser parser;

    int result = parser.ParseRequest(req,request,pos);


    std::string root = "./www";
    std::string location = "/";
    bool autoindex = true;
    // request.requestLine.path = "/site1/index.html";

    Httpresponse response = BuildGetResponse(root, location, request.requestLine,autoindex);

    std::cout << BuildResponse(response);

    return 0;
}
 