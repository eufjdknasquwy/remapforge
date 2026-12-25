#include "core/output_parser.h"
#include "core/structs.h"
#include <iostream>
#include <sstream>
#include <string>
void core::OutputParser::parse_string_remaps(core::Device &dev)
{
    // TODO: make parser

    std::cout << "Parsing output macros ...\n";

    for (const auto &output_string : dev.all_remaps.all_output_strings)
    {
        std::istringstream ss{output_string};
        std::string line = "";
        constexpr char delim = '\n'; // line ends at \n

        std::vector<std::vector<std::string>> lines; // all lines
        std::vector<std::string> line_tokens;        // one line with words
        std::string token = ""; // 1 word (needed to get words for lines, use only line_tokens and lines)

        std::vector<std::vector<TokenType>> lines_token_types;
        std::vector<TokenType> line_token_types;

        while (std::getline(ss, line, delim))
        {
            token = "";
            std::istringstream ls{line};
            while (ls >> token)
            {
                line_tokens.push_back(token);
            }
            lines.push_back(line_tokens);
        }

        for (std::vector<std::string> &line_tokens : lines) // remove comments (//)
        {
            for (std::size_t i = 0; i < line_tokens.size(); ++i)
            {
                if (line_tokens[i] == "//")
                {
                    line_tokens.erase(line_tokens.begin() + i, line_tokens.end());
                    break;
                }
            }
        }

        for (const auto &line : lines)
        {
            for (const auto &token : line)
            {
                // if (token == "press" || token == "release")
                // {
                //     line_token_types.push_back(TokenType::ACTION);
                // }
                if (libevdev_event_code_from_code_name(token.c_str()))
                {
                    line_token_types.push_back(TokenType::KEY);
                }
                if (token == "+")
                {
                    line_token_types.push_back(TokenType::PLUS);
                }
                if (token == "*")
                {
                    line_token_types.push_back(TokenType::STAR);
                }
                if (is_number(token))
                {
                    line_token_types.push_back(TokenType::NUM);
                }
                if (token == "repeat")
                {
                    line_token_types.push_back(TokenType::LOOP);
                }

                lines_token_types.push_back(line_token_types);
            }
        }
    }
}
bool is_number(const std::string &s)
{
    if (s.empty()) return false;
    std::size_t i = (s[0] == '-' || s[0] == '+') ? 1 : 0;
    if (i == s.size()) return false;
    for (; i < s.size(); ++i)
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    return true;
}
