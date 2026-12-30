#include "core/structs.h"
#include <string>
namespace core
{
    class OutputParser
    {
        public:
            static void parse_string_remaps(core::Device &dev);

        private:
            enum class TokenType
            {
                PRESS,   // press key (value 1)
                RELEASE, // release key (value 0)
                KEY,     // key to do action with
                PLUS,    // chain of actions
                STAR,    // repeat one action x times
                DELAY,   // a delay
                NUM,     // a number
                LOOP,    // repeat a block of actions x times
                BEGIN,   // begin block - '{'
                END      // end block - '}'
            };

            struct Token
            {
                    TokenType type;
                    std::string text;

                    bool operator==(const Token &) const = default;
            };

            static struct core::EventKey parse_input_code(struct core::Device &dev, const std::string &input);
            static struct core::Macro parse_output_macro(struct core::Device &dev, const std::string &output_string);
            static std::size_t parse_sequence(struct core::Device &dev, const std::vector<struct Token> &tokens,
                                              std::size_t i, std::vector<struct core::MacroAction> &out, int depth = 0);

            static std::vector<std::vector<struct Token>> collect_all_tokens(const std::string &output);
            static std::vector<struct Token> tokenize_line(std::string &line);

            static bool is_number(const std::string &s);
    };
} // namespace core
