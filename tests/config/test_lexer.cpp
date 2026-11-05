
#include "config/ConfigLexer.hpp"
#include <cassert>
#include <iostream>

int main()
{
    const std::string config =
        "server {\n"
        " listen 127.0.0.1:8080; # server\n"
        " location /cgi {\n"
        "   cgi .py '/usr/bin/python3';\n"
        " }\n"
        "}\n";

    ConfigLexer lexer;
    std::vector<ConfigToken> tokens;
    std::string error;

    assert(lexer.tokenize(config, tokens, error));
    assert(error.empty());

    assert(tokens.size() == 14);

    assert(tokens[0].getValue() == "server");
    assert(tokens[1].getType() == CFG_OPEN_BRACE);
    assert(tokens[3].getValue() == "127.0.0.1:8080");
    assert(tokens[3].getLine() == 2);
    assert(tokens[9].getValue() == ".py");
    assert(tokens[13].getType() == CFG_CLOSE_BRACE);

    assert(!lexer.tokenize(
        "root \"hello world\";", tokens, error
    ));

    assert(!error.empty());
    assert(tokens.empty());

    std::cout << "ConfigLexer tests: OK\n";
    return 0;
}
