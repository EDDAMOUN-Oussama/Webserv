#include "../../include/http/requestparser.hpp"
#include "../../include/http/httpRequest.hpp"
#include "../../include/http/httpResponse.hpp"
#include "../../include/shared/ConfigTypes.hpp"
int main()
{
                std::string req = "GET /site/ HTTP/1.1\r\n"
                                  "Host: localhost:8080\r\n"
                                  "Content-Type: text/plain\r\n"
                                  "Content-Length: 12\r\n"
                                  "\r\n"
                                  "hello world!\r\n"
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
    /*************Print struct Request valide***********/ 
    /*else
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
    }*/
    ServerConfig serv;
    LocationConfig location;


    serv.root = "../../www";
    location.root = "../../www";
    location.path = "/site"; 
    location.uploadDirectory = "/tmp/www";
    location.autoIndex = false;

    serv.locations.push_back(location);
    response = handleResponse(status,request,serv);
    std::cout << BuildResponse(response) << std::endl;

    return 0;   
}
 


