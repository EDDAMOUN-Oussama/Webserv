#include "requestparser.hpp"
#include "httpResponse.hpp"
int main()
{
                std::string req = "POST /upload HTTP/1.1\r\n"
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
    size_t pos = 0;
    std::cout << "--------" << "Check RequestLine" << "---------\n";
    int requestline = parse.ParseRequestline(req,request.requestLine,pos);
    if(requestline!=1)
    {
        std::cout << "Erreur: " << requestline << std::endl;
        return -1;
    }
    else
        std::cout << "Good Request Line: \n" << request.requestLine.Method + ' ' + request.requestLine.Target + ' ' + request.requestLine.Version << std::endl;

    std::cout << "--------" << "Check Headers" << "---------\n";

    int statusRemplirHeader= parse.ParseHeaders(req,request,pos);
    if(statusRemplirHeader !=1 )
        std::cout << "cannot validate this header!\n";
        
    

    unsigned long Length;
    int statusValidateheaders = parse.ValidateHeaders(request,Length);
    if(statusValidateheaders == 1)
    {
        for(size_t i = 0; i < request.headers.size(); i++)
        {
            std::cout << request.headers[i].name << "[" 
            << i << "]: "  << request.headers[i].value << std::endl; 
        }
    }
    else
        std::cout << "Erreur header: " << statusValidateheaders << std::endl;
    int statusBodywithoutchunked = parse.ParseBodyWithChunked(req,request,pos);
    if(statusBodywithoutchunked != 1)
    {
        std::cout << "Body Erreur\n" << std::endl;
    }
    else
        std::cout << request.body << std::endl;
    

    std::cout << "**********Partie Request Line **********\n";     
    std::cout << request.requestLine.Method << std::endl;
    std::cout << request.requestLine.Target << std::endl;
    std::cout << request.requestLine.path << std::endl;
    std::cout << request.requestLine.Query << std::endl;
    std::cout << request.requestLine.Version << std::endl;


   
    return 0;   
}
 


