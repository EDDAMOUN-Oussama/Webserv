#include "requestparser.hpp"
#include "httpResponse.hpp"
int main()
{
    std::string req = "GET /Kapouet/%252E%252E/secret.txt HTTP/1.1\r\n"
                      "Host: localhost:8080\r\n"
                      "\r\n";

    HttpRequest request;
    size_t pos = 0;
    RequestParser parser;
    
    int result = parser.ParseRequest(req,request,pos);
    std::cout << "path: [" << request.requestLine.path << "]" <<  std::endl;
    std::cout << "target: [" << request.requestLine.Target << "]" << std::endl;
    std::cout << "Query: [" << request.requestLine.Query << "]" << std::endl;

    std::string root = "/tmp/www";
    std::string location = "/Kapouet";
    bool autoindex = false;
    // request.requestLine.path = "/site1/index.html";

    Httpresponse response = BuildGetResponse(root, location, request.requestLine,autoindex);

    std::cout << BuildResponse(response);

    return 0;
}
 