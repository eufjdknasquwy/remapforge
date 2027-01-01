#include "core/output_parser.h"
#include "core/enums.h"
#include "core/input_codes.h"
#include "core/structs.h"
#include "utils/logger.h"
#include <algorithm>
#include <libevdev/libevdev.h>
#include <linux/input-event-codes.h>
#include <sstream>
#include <stdexcept>
#include <string>
void core::OutputParser::parse_string_remaps(core::Device &dev)
{
    utils::Logger::log(core::LogLevel::Info, "Parsing output macros ...");
    utils::Logger::flush_buffer();

    dev.all_remaps.all_input_codes.clear();
    dev.all_remaps.all_output_codes.clear();
    dev.all_remaps.all_remap_codes.clear();

    for (core::Config &config : dev.configs)
    {
        for (core::Remap &remap : config.remaps)
        {
            if (remap.input_string.empty() || remap.output_string.empty()) continue;

            struct core::EventKey input_code = parse_input_code(dev, remap.input_string);
            remap.input_code = input_code;

            core::Macro macro = parse_output_macro(dev, remap.output_string);
            remap.output_code = macro;

            dev.all_remaps.all_input_codes.insert(input_code);
            dev.all_remaps.all_output_codes.insert(macro);
            dev.all_remaps.all_remap_codes[input_code] = std::move(macro);
        }
    }
}
struct core::EventKey core::OutputParser::parse_input_code(struct core::Device &dev, const std::string &input)
{
    if (input == "WHEEL_UP") return {EV_REL, core::WHEEL_UP};
    if (input == "WHEEL_DOWN") return {EV_REL, core::WHEEL_DOWN};
    if (input == "WHEEL_LEFT") return {EV_REL, core::WHEEL_LEFT};
    if (input == "WHEEL_RIGHT") return {EV_REL, core::WHEEL_RIGHT};
    if (input == "WHEEL_HI_RES_UP") return {EV_REL, core::WHEEL_HI_RES_UP};
    if (input == "WHEEL_HI_RES_DOWN") return {EV_REL, core::WHEEL_HI_RES_DOWN};
    if (input == "WHEEL_HI_RES_LEFT") return {EV_REL, core::WHEEL_HI_RES_LEFT};
    if (input == "WHEEL_HI_RES_RIGHT") return {EV_REL, core::WHEEL_HI_RES_RIGHT};

    for (unsigned int type : dev.capabilities.types)
    {
        int code = libevdev_event_code_from_name(type, input.c_str());
        if (code >= 0) return {type, static_cast<unsigned int>(code)};
    }

    throw std::runtime_error("Unknown input event: " + input);
}
struct core::Macro core::OutputParser::parse_output_macro(struct core::Device &dev, const std::string &output_string)
{
    const std::vector<std::vector<struct Token>> &all_tokens = collect_all_tokens(output_string);

    struct core::Macro macros;

    for (const std::vector<Token> &token_line : all_tokens)
    {
        parse_sequence(dev, token_line, 0, macros.actions);
    }

    return macros;
}
std::size_t core::OutputParser::parse_sequence(struct core::Device &dev, const std::vector<struct Token> &tokens,
                                               std::size_t i, std::vector<struct core::MacroAction> &out, int depth)
{
    constexpr int MAX_DEPTH = 5;
    constexpr int MAX_REPEATS = 10000;

    const std::string too_much_depth_text = "Repeat nesting is too deep (max is " + std::to_string(MAX_DEPTH) + ")";
    if (depth > MAX_DEPTH) throw std::runtime_error(too_much_depth_text);

    const auto resolve_event = [&](const std::string &name) -> std::pair<unsigned int, unsigned int>
    {
        for (unsigned int type : dev.capabilities.types)
        {
            int code = libevdev_event_code_from_name(type, name.c_str());
            if (code >= 0) return {type, static_cast<unsigned int>(code)};
        }

        throw std::runtime_error("Unknown output event: " + name);
    };

    while (i < tokens.size())
    {
        struct core::MacroAction macro;

        const Token &token = tokens[i];

        const auto has_pair = [token, tokens]() -> bool
        {
            enum TokenType inverted_token_type = token.type == TokenType::PRESS ? TokenType::RELEASE : TokenType::PRESS;
            std::string inverted_token_text = inverted_token_type == TokenType::PRESS ? "press" : "release";
            struct Token inverted_token{inverted_token_type, inverted_token_text};

            auto it = std::find(tokens.begin(), tokens.end(), inverted_token);
            if (it != tokens.end())
            {
                return true; // has pair
            }
            return false; // has no pair
        };

        if (token.type == TokenType::PRESS || token.type == TokenType::RELEASE)
        {
            macro.value = token.type == TokenType::RELEASE ? 0 : 1;
            ++i;

            if (i >= tokens.size() || tokens[i].type != TokenType::KEY) // no key specified after action
            {
                throw std::runtime_error("Expected key after 'press' or 'release'");
            }

            const auto [type, code] = resolve_event(tokens[i].text);
            macro.type = type;
            macro.code = code;

            if (macro.code == 0 && macro.type == EV_KEY)
            {
                throw std::runtime_error("Unknown key: " + tokens[i].text);
            }

            ++i;

            int repeats = 1;

            if (i < tokens.size() && tokens[i].type == TokenType::STAR) // check if there is a '*' after key
            {
                if (i + 1 >= tokens.size() || tokens[i + 1].type != TokenType::NUM) // no number found after '*'
                {
                    throw std::runtime_error("Expected number after '*'");
                }
                repeats = std::stoi(tokens[i + 1].text);
                i += 2;
            }

            for (int r = 0; r < repeats; ++r)
            {
                struct core::MacroAction m = macro;
                out.push_back(std::move(m));

                if (!has_pair()) // make sure press/release has a pair
                {
                    if (core::settings.create_pair)
                    {
                        struct core::MacroAction im = macro;
                        im.value = im.value ^ 1;
                        out.push_back(std::move(im));

                        utils::Logger::log(
                            core::LogLevel::Warning,
                            "Output has press/release key without a pair. A pair has been created automatically");
                    }
                    // else
                    // {
                    //     utils::Logger::log(core::LogLevel::Warning,
                    //                        "Output has press/release key without a pair. A pair has not been
                    //                        created");
                    // }
                }
            }

            continue;
        }
        if (token.type == TokenType::KEY)
        {
            const auto [type, code] = resolve_event(tokens[i].text);
            macro.type = type;
            macro.code = code;

            if (macro.code == 0 && macro.type == EV_KEY) throw std::runtime_error("Unknown key: " + tokens[i].text);

            ++i;

            int repeats = 1;
            if (i < tokens.size() && tokens[i].type == TokenType::STAR)
            {
                if (i + 1 >= tokens.size() || tokens[i + 1].type != TokenType::NUM)
                {
                    throw std::runtime_error("Expected number after '*'");
                }
                repeats = std::stoi(tokens[i + 1].text);
                i += 2;
            }

            for (int r = 0; r < repeats; ++r)
            {
                macro.value = 1;
                out.push_back(macro);

                macro.value = 0;
                out.push_back(std::move(macro));
            }

            continue;
        }
        if (token.type == TokenType::DELAY)
        {
            if (i + 1 >= tokens.size() || tokens[i + 1].type != TokenType::NUM) // no delay in ms after key word 'delay'
            {
                throw std::runtime_error("Expected delay in milliseconds after key word 'delay'");
            }

            int ms = std::stoi(tokens[i + 1].text);
            out.push_back({EV_KEY, 0, 0, ms});

            i += 2;

            continue;
        }
        if (token.type == TokenType::LOOP)
        {
            int repeats = 1;

            if (i + 1 >= tokens.size() || tokens[i + 1].type != TokenType::NUM) // no loop repeats
            {
                throw std::runtime_error("Expected number after 'repeat'");
            }

            repeats = std::stoi(tokens[i + 1].text);
            i += 2;

            const std::string too_much_repeats_text = "Too much repeats (max is " + std::to_string(MAX_REPEATS) + ")";
            if (repeats > MAX_REPEATS) throw std::runtime_error(too_much_repeats_text);

            if (i >= tokens.size() || tokens[i].type != TokenType::BEGIN) // no start of loop
            {
                throw std::runtime_error("Expected a beginning of loop ('{')");
            }

            std::vector<struct Token> loop_tokens;

            std::size_t j = i + 1;
            for (; j < tokens.size() && tokens[j].type != TokenType::END; ++j)
            {
                loop_tokens.push_back(tokens[j]);
            }
            if (j >= tokens.size()) // no end of loop
            {
                throw std::runtime_error("Expected an end of loop ('}')");
            }
            i = j + 1;

            for (int r = 0; r < repeats; ++r)
            {
                parse_sequence(dev, loop_tokens, 0, out, depth + 1);
            }

            continue;
        }
        if (token.type == TokenType::BEGIN)
        {
            ++i;
            continue;
        }
        if (token.type == TokenType::END)
        {
            ++i;
            continue;
        }
        if (token.type == TokenType::PLUS) // after '+' add a new macro. TODO: '+' should make a chord: send
                                           // connected packages at once, and a SYN_REPORT after them
        {
            ++i;
            continue;
        }

        throw std::runtime_error("Unexpected token: " + tokens[i].text);
    }
    return i;
}
std::vector<std::vector<struct core::OutputParser::Token>> core::OutputParser::collect_all_tokens(
    const std::string &output)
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
        if (word == "{")
        {
            tokens.push_back({TokenType::BEGIN, word});
            continue;
        }
        if (word == "}")
        {
            tokens.push_back({TokenType::END, word});
            continue;
        }
        if (libevdev_event_code_from_code_name(word.c_str()) >= 0)
        {
            tokens.push_back({TokenType::KEY, word});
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
