
#ifndef CONFIGLEXER_HPP
#define CONFIGLEXER_HPP

#include <cstddef>
#include <string>
#include <vector>

enum ConfigTokenType
{
    WORD,
    OPEN_BRACE,
    CLOSE_BRACE,
    SEMICOLON
};

class ConfigToken
{
    private:
        ConfigTokenType _type;
        std::string _value;
        std::size_t _line;

    public:
        ConfigToken(ConfigTokenType type, const std::string &value, std::size_t line): _type(type), _value(value), _line(line){}

        ConfigTokenType getType() const
        {
            return (_type);
        }

        const std::string &getValue() const
        {
            return (_value);
        }

        std::size_t getLine() const
        {
            return (_line);
        }
};

class ConfigLexer
{
    public:
        bool tokenize(const std::string &input, std::vector<ConfigToken> &tokens, std::string &error) const;
};

#endif