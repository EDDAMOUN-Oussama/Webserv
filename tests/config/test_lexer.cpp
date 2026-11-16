
#include "config/ConfigLexer.hpp"
#include <cassert>
#include <iostream>

int main()
{
    ConfigLexer lexer;
    std::vector<ConfigToken> tokens;
    std::string error;

    // Test 1: Basic configuration
    assert(lexer.tokenize(
        "server { listen 8080; }", tokens, error
    ));

    assert(tokens.size() == 6);
    assert(tokens[0].getValue() == "server");
    assert(tokens[1].getType() == OPEN_BRACE);
    assert(tokens[2].getValue() == "listen");
    assert(tokens[3].getValue() == "8080");
    assert(tokens[4].getType() == SEMICOLON);
    assert(tokens[5].getType() == CLOSE_BRACE);

    // Test 2: Quoted string
    assert(lexer.tokenize(
        "root \"/home/my website\";", tokens, error
    ));

    assert(tokens.size() == 3);
    assert(tokens[1].getValue() == "/home/my website");

    // Test 3: Comments and line tracking
    assert(lexer.tokenize(
        "# comment\nlisten 8080;", tokens, error
    ));

    assert(tokens.size() == 3);
    assert(tokens[0].getLine() == 2);

    // Test 4: Escaped space
    assert(lexer.tokenize(
        "root my\\ website;", tokens, error
    ));

    assert(tokens[1].getValue() == "my website");

    // Test 5: Unclosed quote
    assert(!lexer.tokenize(
        "root \"unfinished;", tokens, error
    ));

    assert(!error.empty());
    assert(tokens.empty());

    // Test 6: Empty input is valid for Lexer
    assert(lexer.tokenize("", tokens, error));
    assert(tokens.empty());

    std::cout << "All ConfigLexer tests passed!"
              << std::endl;

    return 0;
}
