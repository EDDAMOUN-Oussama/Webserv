#include "ParseRequest.hpp"


int  ParseRequestline(std::string req, HttpRequestLine &line)
{

    size_t pos = req.find("\r\n");
    if(pos == std::string::npos)
        return 0;

    std::string Requestline = req.substr(0,pos);

    std::cout << Requestline << std::endl;
    size_t first_space = Requestline.find(' ');
    if(first_space == std::string::npos)
        return -1;
    line.Method = Requestline.substr(0,first_space);
    size_t second_space = Requestline.find(' ',first_space + 1);
    if(second_space == std::string::npos)
        return -1;
    line.Target = Requestline.substr(first_space + 1, second_space - first_space - 1);

    line.Version = Requestline.substr(second_space + 1);
    
    if(line.Method.empty() || line.Target.empty() || line.Version.empty())
        return -1;

    if(line.Version != "HTTP/1.1")
        return -1;
    size_t thrid_space = Requestline.find(' ',second_space + 1);

    if(thrid_space != std::string::npos)
        return -1;

    size_t pospath = line.Target.find('?');
    if(pospath != std::string::npos)
    {
        line.path = line.Target.substr(0,pospath);
        line.Query = line.Target.substr(pospath + 1);    
    }
        

    return 1;
}

int main()
{
  std::string req = "GET /index.html HTTP/1.1\r\n"
                  "Host: localhost:8080\r\n"
                  "Content-Type: application/x-www-form-urlencoded\r\n"
                  "Content-Length: 13\r\n"
                  "Connection: keep-alive\r\n"
                  "\r\n"
                  "username=test";

    HttpRequestLine line;
    if(ParseRequestline(req,line) != 1)
    {
        std::cout << "Erreur: Incomplete\n";
        return 1;
    }

    std::cout << line.path << std::endl;
    std::cout << line.Query << std::endl;

    return 0;
}