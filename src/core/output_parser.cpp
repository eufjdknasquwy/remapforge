#include "core/output_parser.h"
#include "core/structs.h"
#include <iostream>
#include <sstream>
#include <string>
void core::OutputParser::parse_string_remaps(core::Device &dev)
{
    std::cout << "Parsing output macros ...\n";

    for (const auto &output_string : dev.all_remaps.all_output_strings)
    {
        line_iterate(output_string);
    }
}
void core::OutputParser::line_iterate(const std::string &output_string)
{
    std::istringstream ss{output_string};
    std::string line = "";
    constexpr char delim = '\n'; // line ends at \n

    while (std::getline(ss, line, delim))
    {
        std::istringstream ls{line};
        tokenize_line(ls);
    }
}
std::vector<struct core::OutputParser::Token> core::OutputParser::tokenize_line(std::istringstream &line)
{
    std::string word = "";            // one word
    std::vector<struct Token> tokens; // list of tokens which contain token type and word

    word = "";
    while (line >> word)
    {
        if (word == "//") break;
        if (word == "press")
        {
            tokens.push_back({TokenType::PRESS, word});
            continue;
        }
        if (word == "release")
        {
            tokens.push_back({TokenType::RELEASE, word});
            continue;
        }
        if (libevdev_event_code_from_code_name(word.c_str()))
        {
            tokens.push_back({TokenType::KEY, word});
            continue;
        }
        if (word == "+")
        {
            tokens.push_back({TokenType::PLUS, word});
            continue;
        }
        if (word == "*")
        {
            tokens.push_back({TokenType::STAR, word});
            continue;
        }
        if (word == "delay")
        {
            tokens.push_back({TokenType::DELAY, word});
            continue;
        }
        if (is_number(word))
        {
            tokens.push_back({TokenType::NUM, word});
            continue;
        }
        if (word == "repeat")
        {
            tokens.push_back({TokenType::LOOP, word});
            continue;
        }

        throw std::runtime_error("Unknown token: " + word);
    }

    return tokens;

    // for (const auto &line : lines_token_types)
    // {
    //     for (std::size_t i = 0; i < line.size(); ++i)
    //     {
    //         struct core::MacroAction macro;
    //         switch (line[i])
    //         {
    //             case TokenType::PRESS:  ;
    //             case TokenType::RELEASE:;
    //             case TokenType::KEY:    ;
    //             case TokenType::PLUS:   ;
    //             case TokenType::STAR:   ;
    //             case TokenType::DELAY:  ;
    //             case TokenType::NUM:    ;
    //             case TokenType::LOOP:   ;
    //             default:                ;
    //         }
    //     }
    // }
}
bool is_number(const std::string &s)
{
    if (s.empty()) return false;

    std::size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;

    if (i == s.size()) return false;

    for (; i < s.size(); ++i)
    {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }

    return true;
}
