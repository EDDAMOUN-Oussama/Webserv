
#include "config/ConfigLexer.hpp"
#include <cctype>
#include <sstream>

static bool isConfigSpace(char c)
{
    return (std::isspace(static_cast<unsigned char>(c)));
}

static bool isDelimiter(char c)
{
    return (c == '{' || c == '}' || c == ';');
}

static bool isEscapable(char c)
{
    return (c == '\\' || c == '\'' || c == '"' || c == '#' || isDelimiter(c) || (isConfigSpace(c) && c != '\n'));
}

static bool lexerError(std::string &error, std::size_t line, const std::string &reason)
{
    std::ostringstream stream;
    stream << "ConfigLexer: line " << line << ": " << reason;
    error = stream.str();
    return (false);
}

bool ConfigLexer::tokenize(const std::string &input, std::vector<ConfigToken> &tokens, std::string &error) const
{
    std::vector<ConfigToken> result;
    std::size_t i = 0;
    std::size_t line = 1;

    tokens.clear();
    error.clear();
    while (i < input.size())
    {
        const char c = input[i];
        if (c == '\0')
            return (lexerError(error, line, "NULL character is not allowed"));
        if (c == '\n')
        {
            ++line;
            ++i;
        }
        else if (isConfigSpace(c))
            ++i;
        else if (c == '#')
        {
            while (i < input.size() && input[i] != '\n')
            {
                if (input[i] == '\0')
                    return (lexerError(error, line, "NULL character is not allowed"));
                ++i;
            }
        }
        else if (isDelimiter(c))
        {
            ConfigTokenType type = CFG_SEMICOLON;

            if (c == '{')
                type = CFG_OPEN_BRACE;
            else if (c == '}')
                type = CFG_CLOSE_BRACE;
            result.push_back(ConfigToken(type, std::string(1, c), line));
            ++i;
        }
        else
        {
            std::string value;
            const std::size_t tokenLine = line;
            char quote = '\0';

            while (i < input.size())
            {
                const char ch = input[i];

                if (ch == '\0')
                    return (lexerError(error, line, "NULL character is not allowed"));
                if (quote == '\0' && (isConfigSpace(ch) || ch == '#' || isDelimiter(ch)))
                    break;

                if (ch == '\'' || ch == '"')
                {
                    if (quote == '\0')
                    {
                        quote = ch;
                        ++i;
                        continue;
                    }

                    if (quote == ch)
                    {
                        quote = '\0';
                        ++i;
                        continue;
                    }
                }
                if (ch == '\\')
                {
                    if (i + 1 >= input.size() || input[i + 1] == '\n')
                        return (lexerError(error, line, "unfinished escape sequence"));

                    const char next = input[i + 1];

                    if (next == '\0')
                        return (lexerError(error, line, "NULL character is not allowed"));

                    if (isEscapable(next))
                    {
                        value += next;
                        i += 2;
                    }
                    else
                    {
                        value += '\\';
                        ++i;
                    }
                    continue;
                }
                if (ch == '\n' && quote != '\0')
                    return (lexerError(error, line, "newline inside quoted value"));
                value += ch;
                ++i;
            }
            if (quote != '\0')
                return (lexerError(error, tokenLine, "unclosed quoted value"));
            result.push_back(ConfigToken(CFG_WORD, value, tokenLine));
        }
    }
    tokens.swap(result);
    return (true);
}
