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
                DELAY,   // delay
                NUM,     // number
                LOOP     // repeat a block of actions x times
            };

            struct Token
            {
                    TokenType type;
                    std::string text;
            };

            static std::vector<std::vector<Token>> collect_all_tokens(const std::string &output);
            static std::vector<Token> tokenize_line(std::string &line);

            static bool is_number(const std::string &s);
    };
} // namespace core
