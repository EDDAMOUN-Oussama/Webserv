#include "../../include/http/requestparser.hpp"
#include "../../include/http/httpResponse.hpp"
#include "../../include/http/httpRequest.hpp"
#include "../../include/shared/ConfigTypes.hpp"


int main()
{
    std::string req ="GET /site/index1.html HTTP/1.1\r\n"
                     "Host: localhost:8080\r\n\r\n";

    HttpRequest request;
    RequestParser parse;
    size_t pos;

    int StatusParseRequest = parse.ParseRequest(req,request,pos);
    if(StatusParseRequest != 1)
    {
        std::cout << "Error: raison is >>  " << StatusParseRequest  << std::endl;
        return 1;
    }
    
    Httpresponse response;
    LocationConfig location;
    ServerConfig serv;

    serv.root = "../../www";
    location.path ="/site";
    location.root ="../../www/site";
    location.autoIndex = false;
    

    response = BuildGetResponse(location.root,location.path,request.requestLine,location.autoIndex);
    std::cout << BuildResponse(response) << std::endl;

    return 0;

                    
}