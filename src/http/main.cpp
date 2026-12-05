#include "../../include/http/requestparser.hpp"
#include "../../include/http/httpRequest.hpp"
#include "../../include/http/httpResponse.hpp"
#include "../../include/shared/ConfigTypes.hpp"
#include "../../include/shared/CgiTypes.hpp"
int main()
{
                std::string req = "GET /cgi/test.py/hello?name=hassan HTTP/1.1\r\n"
                                  "Host: localhost:8080\r\n"
                                  "Content-Type: text/plain\r\n"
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

    // ServerConfig srv;
    // LocationConfig location;

    // CgiTask task;
    // location.path ="/cgi";
    // location.root ="../../www/cgi";
    // location.cgiByExtension[".py"] = "/usr/bin/python3";

    // srv.root ="../../www";
    // srv.locations.push_back(location);

    // int erroStatus = 0;

    // std::string remoteAdreess = "127.0.0.1";
    // unsigned short remotePort = 50000;

    // bool iscgi = prepareCgi(request,srv,task,remoteAdreess,remotePort,erroStatus);
    // if (iscgi)
    // {
    //     std::cout << "CGI detected!" << std::endl;
    //     std::cout << "Interpreter: " << task.interpreter << std::endl;
    //     std::cout << "Script path: " << task.scriptPath << std::endl;
    //     std::cout << "Working directory: " << task.workingDirectory << std::endl;
    //     std::cout << "Body: " << task.stdinBody << std::endl;

    //     for (size_t i = 0; i < task.environment.size(); i++)
    //         std::cout << task.environment[i] << std::endl;
    // }
    // else if (erroStatus != 0)
    // {
    //     std::cout << "CGI preparation error: " << erroStatus << std::endl;
    //     response = BuildErrorResponse(erroStatus);
    //     std::cout << BuildResponse(response) << std::endl;
    // }
    // else
    // {
    //     std::cout << "No CGI detected. Normal HTTP request." << std::endl;
    // }

    return 0;   
}
 


