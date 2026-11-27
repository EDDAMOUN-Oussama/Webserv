#include "requestparser.hpp"
#include "httpResponse.hpp"
int main()
{
                std::string req = "DELETE /www/index.html HTTP/1.1\r\n"
                                  "Host: localhost:8080\r\n"
                                  "Transfer-Encoding: chunked\r\n"
                                  "Content-Type: text/plain\r\n"
                                  "\r\n"
                                  "5\r\n"
                                  "Hello\r\n"
                                  "0\r\n"
                                  "\r\n";


    RequestParser parse;
    HttpRequest request;
    HttpHeader header;
    Httpresponse response;
    size_t pos = 0;
    
    int status = parse.ParseRequest(req,request,pos);
    if(status != 1){

        std::cout << "Erreur: " << status << std::endl;
        response = BuildErrorResponse(status);
        std::cout << BuildResponse(response);
        return -1;
    }
    else
    {
        
        std::cout << "**********Partie Request Line **********\n";     
        std::cout << request.requestLine.Method << std::endl;
        std::cout << request.requestLine.Target << std::endl;
        std::cout << request.requestLine.Version << std::endl;
        std::cout << request.port << std::endl;
        std::cout << request.host << std::endl;
        
        std::cout << "*****************Headers Line********************\n";
        for(size_t i = 0;i < request.headers.size() ;i++)
        {
            
            std::cout << request.headers[i].name << ": " << request.headers[i].value << std::endl;
        }
        
        std::cout << "********************Body************************\n";
        
        std::cout << request.body <<  std::endl;
    }

    std::string root = "./www";
    std::string location = "/";
    std::string upload_store = "/tmp/www";
    bool autoindex = false;
    if(request.requestLine.Method =="GET")
        response = BuildGetResponse(root,location,request.requestLine,autoindex);
    else if(request.requestLine.Method == "POST")
        response = BuildPostResponse(request,upload_store,location);
    else if(request.requestLine.Method == "DELETE")
    {
        std::cout << "testDelet\n";
        // response.version = "HTTP/1.1";
        // response.statusCode = status;
        // response.reasonPhrase = reasonPhrase(status);

        // AddHeader(response,location,request.requestLine.path);
        // SetBody(response,"File Uploaded successfully");
        // SetContentLength(response);
        BuildResponse(response);
        return 1;
    }
    else
        BuildErrorResponse(status);
    std::cout << BuildResponse(response) << std::endl;

    return 0;   
}
 


