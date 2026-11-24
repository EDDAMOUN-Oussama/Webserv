#include "requestparser.hpp"
#include "httpResponse.hpp"
int main()
{
    std::string req = "POST /upload/symlink.txt HTTP/1.1\r\n"
                      "Host: localhost:8080\r\n"
                      "Content-Type: text/plain\r\n"
                      "Content-Length: 5\r\n"
                      "\r\n"
                      "Hello\r\n";


    HttpRequest request;
    size_t pos = 0;
    RequestParser parser;
    
    int result = parser.ParseRequest(req,request,pos);
    // std::cout << "path: [" << request.requestLine.path << "]" <<  std::endl;
    // std::cout << "target: [" << request.requestLine.Target << "]" << std::endl;
    // std::cout << "Query: [" << request.requestLine.Query << "]" << std::endl;

    // std::string root = "/tmp/www";
    // std::string location = "/Kapouet";
    // bool autoindex = false;
    // // request.requestLine.path = "/site1/index.html";

    // Httpresponse response = BuildGetResponse(root, location, request.requestLine,autoindex);

    // std::cout << BuildResponse(response);

    std::string upload_store = "./www/uploads_link";
    std::string location = "/upload";

    Httpresponse response = BuildPostResponse(request,upload_store,location);

    std::cout << BuildResponse(response);

    return 0;
}
 


