#include "core/output_parser.h"
#include "core/structs.h"
#include <iostream>
#include <libevdev/libevdev.h>
#include <linux/input-event-codes.h>
#include <sstream>
#include <stdexcept>
#include <string>
void core::OutputParser::parse_string_remaps(core::Device &dev)
{
    std::cout << "Parsing output macros ...\n";

    for (const std::string &output_string : dev.all_remaps.all_output_strings)
    {
        const std::vector<std::vector<Token>> &all_tokens = collect_all_tokens(output_string);

        struct core::Macro macros;

        for (const std::vector<Token> &token_line : all_tokens)
        {
            std::size_t i = 0;
            while (i < token_line.size())
            {
                struct core::MacroAction macro;

                const Token &token = token_line[i];

                if (token.type == TokenType::PRESS || token.type == TokenType::RELEASE)
                {
                    macro.value = token.type == TokenType::RELEASE ? 0 : 1;
                    ++i;

                    if (i >= token_line.size() || token_line[i].type != TokenType::KEY) // expected key after action
                    {
                        throw std::runtime_error("Expected key after 'press' or 'release'");
                    }

                    macro.type = EV_KEY;
                    macro.code = libevdev_event_code_from_name(macro.type, token_line[i].text.c_str());

                    if (macro.code == 0) throw std::runtime_error("Unknown key: " + token_line[i].text);

                    ++i;

                    if (i < token_line.size() && token_line[i].type == TokenType::STAR)
                    {
                        if (i + 1 >= token_line.size() ||
                            token_line[i + 1].type != TokenType::NUM) // no times to repeat one key after key word '*'
                        {
                            throw std::runtime_error("Expected times to repeat one key after key word '*'");
                        }

                        int repeats = std::stoi(token_line[i + 1].text);

                        macro.repeats = repeats;

                        i += 2;
                    }

                    macros.actions.push_back(std::move(macro));

                    continue;
                }
                if (token.type == TokenType::KEY)
                {
                    macro.type = EV_KEY;
                    macro.code = libevdev_event_code_from_name(macro.type, token.text.c_str());

                    if (macro.code == 0) throw std::runtime_error("Unknown key: " + token_line[i].text);

                    macro.value = 1;

                    macros.actions.push_back(macro);

                    macro.value = 0;

                    macros.actions.push_back(std::move(macro));

                    ++i;

                    continue;
                }
                if (token.type == TokenType::STAR)
                {
                    if (i + 1 >= token_line.size() ||
                        token_line[i + 1].type != TokenType::NUM) // no times to repeat one key after key word '*'
                    {
                        throw std::runtime_error("Expected times to repeat one key after key word '*'");
                    }
                    if (macros.actions.empty()) // no actions to do '*' with
                    {
                        throw std::runtime_error("'*' without an action");
                    }

                    macros.actions.back().repeats = std::stoi(token_line[i + 1].text);

                    i += 2;

                    continue;
                }
                if (token.type == TokenType::DELAY)
                {
                    if (i + 1 >= token_line.size() ||
                        token_line[i + 1].type != TokenType::NUM) // no delay in ms after key word 'delay'
                    {
                        throw std::runtime_error("Expected delay in milliseconds after key word 'delay'");
                    }

                    macros.actions.push_back({EV_KEY, 0, 0, std::stoi(token_line[i + 1].text), 1});

                    i += 2;

                    continue;
                }
                if (token.type == TokenType::LOOP)
                {
                    throw std::runtime_error("Loop is not implemented");
                }
                if (token.type == TokenType::PLUS) // after '+' add a new macro
                {
                    ++i;
                    continue;
                }

                throw std::runtime_error("Unexpected token: " + token_line[i].text);
            }
        }

        dev.all_remaps.all_output_codes.insert(macros);
    }
}
std::vector<std::vector<core::OutputParser::Token>> core::OutputParser::collect_all_tokens(const std::string &output)
{
    std::istringstream ss{output};
    std::string line = "";
    constexpr char delim = '\n'; // line ends at \n

    std::vector<std::vector<Token>> all_tokens;

    while (std::getline(ss, line, delim))
    {
        std::vector<Token> tokens = tokenize_line(line);

        if (!tokens.empty()) all_tokens.push_back(std::move(tokens));
    }

    return all_tokens;
}
std::vector<struct core::OutputParser::Token> core::OutputParser::tokenize_line(std::string &line)
{
    std::istringstream ls{line};

    std::string word = "";            // one word
    std::vector<struct Token> tokens; // list of tokens which contain token type and word

    while (ls >> word)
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
}
bool core::OutputParser::is_number(const std::string &s)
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
