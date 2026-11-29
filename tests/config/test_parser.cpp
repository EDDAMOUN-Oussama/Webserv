#include "config/ConfigParser.hpp"
#include <fstream>
#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>

static int tests = 0;
static void require(bool ok, const std::string &message)
{
    ++tests;
    if (!ok) { std::cerr << "FAIL " << tests << ": " << message << "\n"; std::exit(1); }
}
static bool parseString(const std::string &config, std::vector<ServerConfig> &out, std::string &error)
{
    const char *file = "/tmp/webserv_parser_lesson_test.conf";
    std::ofstream f(file, std::ios::binary | std::ios::trunc);
    f.write(config.data(), static_cast<std::streamsize>(config.size()));
    f.close();
    ConfigParser parser;
    return parser.parseFile(file, out, error);
}
static void accept(const std::string &text)
{
    std::vector<ServerConfig> parsed; std::string error;
    if (!parseString(text, parsed, error)) { std::cerr << "Unexpected rejection: " << error << std::endl; std::exit(1); }
    require(!parsed.empty(), "accepted config has at least 1 listener");
    require(error.empty(), "success clears error");
}
static void reject(const std::string &text, const std::string &reason)
{
    std::vector<ServerConfig> parsed(1); std::string error;
    if (parseString(text, parsed, error)) { std::cerr << "Unexpected acceptance: " << reason << std::endl; std::exit(1); }
    require(parsed.empty(), reason + ": output must be empty on failure");
    require(!error.empty(), reason + ": explanation must be returned");
}
int main()
{
    std::vector<ServerConfig> v; std::string error;
    const std::string sample =
        "# sample\n"
        "server {\n listen 127.0.0.1:8080; root ./www/site1; client_max_body_size 1048576;\n"
        " error_page 404 ./www/errors/404.html;\n"
        " location / { methods GET; index index.html; autoindex off; }\n"
        " location /upload { methods GET POST DELETE; root ./www/uploads; upload_store ./www/uploads; }\n"
        " location /cgi { methods GET POST; root ./www/cgi; cgi .py /usr/bin/python3; }\n"
        "}\n"
        "server { listen 127.0.0.1:8081; root ./www/site2;\n"
        " location / { methods GET; index index.html; autoindex off; } }\n";
    require(parseString(sample,v,error),"existing default.conf grammar");
    require(v.size()==2,"multiple servers");
    require(v[0].port==8080 && v[1].port==8081,"ports");
    require(v[0].maxBodySize==1048576,"size");
    require(v[0].locations.size()==3,"3 paths");
    require(v[0].locations[2].cgiByExtension[".py"]=="/usr/bin/python3","CGI mapping");
    require(v[0].locations[1].uploadEnabled,"upload active");
    require(v[0].errorPages[404]=="./www/errors/404.html","error page");

    require(parseString("server { root /ok; listen 8080; listen 127.0.0.1:8081; location /a { methods GET POST DELETE; } }",v,error),"multiple listeners");
    require(v.size()==2 && v[0].host=="0.0.0.0" && v[1].host=="127.0.0.1","listen clone");
    require(v[0].locations[0].root=="/ok","root inherit");
    require(v[0].locations.size()==2,"default root location inserted");
    require(v[0].locations[0].indexFile=="index.html","default index");
    accept("server { root '/my web#site'; location /cgi { cgi .py /usr/bin/python3; cgi .php /usr/bin/php-cgi; } }");
    accept("server { client_max_body_size 20M; error_page 404 403 /errors/default.html; location /old { return 301 https://example.org/new; } }");
    reject(
    "server { location /old { redirect 308 /new; } }",
    "redirect alias is not supported"
);
    accept("server { location /a/ { root /tmp; } }");
    accept("server { location / { index index.html; autoindex on; } }");
    accept("server { listen localhost:8000; }");
    accept("server { client_max_body_size 0; }");
    reject("", "no server");
    reject("root /tmp;", "unknown top-level directive");
    reject("server", "no opening brace");
    reject("server {", "no closing brace");
    reject("server { listen 8080 }", "missing semicolon");
    reject("server {};", "unexpected trailing semicolon");
    reject("server { listen 0; }", "zero port");
    reject("server { listen 65536; }", "out of range port");
    reject("server { listen -1; }", "negative port");
    reject("server { listen abc:8080:80; }", "malformed host");
    reject("server { listen :8080; }", "empty host");
    reject("server { listen 999.999.999.999:8080; }", "invalid IPv4 host");
    reject("server { listen 127.0.0:8080; }", "incomplete IPv4 host");
    reject("server { listen 127.0.0.1.2:8080; }", "extra IPv4 octet");
    reject("server { listen 999999999999999999999999999999999999; }", "overflow port");
    reject("server { listen 8080; listen 8080; }", "duplicate listener in block");
    reject("server { listen 8080; listen 127.0.0.1:8080; }", "wildcard bind conflict");
    reject("server { listen 8080; } server { listen 8080; }", "duplicate listener across servers");
    reject("server { root /tmp; root /var; }", "duplicate root");
    reject("server { foo bar; }", "unknown directive");
    reject("server { client_max_body_size nope; }", "bad size");
    reject("server { client_max_body_size 999999999999999999999999999999999999G; }", "overflow size");
    reject("server { error_page 200 /tmp; }", "non-error status");
    reject("server { error_page 404; }", "missing error file");
    reject("server { error_page 404 /a; error_page 404 /b; }", "duplicate error status");
    reject("server { location /a { methods GET MISSING; } }", "wrong HTTP method");
    reject("server { location /a { methods GET GET; } }", "duplicate HTTP method");
    reject("server { location /a { methods; } }", "empty method list");
    reject("server { location /a { autoindex maybe; } }", "invalid autoindex");
    reject("server { location /a { cgi py /bin/python3; } }", "missing dot in CGI extension");
    reject("server { location /a { cgi .py /x; cgi .py /y; } }", "duplicate CGI extension");
    reject("server { location /a { return 200 /b; } }", "redirect must be 3xx");
    reject(
    "server { location /a { return 301 /b; return 302 /c; } }",
    "duplicate return"
);
    reject("server { location /a { listen 8080; } }", "wrong context");
    reject("server { location /a {} location /a {} }", "duplicate path");
    reject("server { location a { index index.html; } }", "path must start slash");
    reject("server { location /../secret {} }", "unsafe parent traversal");
    reject("server { location /a//b {} }", "double slash path");
    reject("server { location /a { location /b {} } }", "nested location");
    reject("server { server { } }", "nested server");
    reject("server { location /a { index; } }", "missing index arg");
    reject("server { root \"unfinished; }", "unclosed quote");
    reject("server { root \"two\nlines\"; }", "multiline quote unsupported");
    reject("server { root \"\"; }", "empty root");
    reject("server { location /a { upload_store \"\"; } }", "empty upload path");
    std::cout << "PASS: " << tests << " assertions\n";
    return 0;
}
