#include "core/structs.h"
#include <sstream>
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
                ACTION, // press or release
                PRESS,
                RELEASE,
                KEY,   // key to do action with
                PLUS,  // chain of actions
                STAR,  // repeat one action x times
                DELAY, // delay
                NUM,   // number
                LOOP   // repeat a block of actions x times
            };

            struct Token
            {
                    TokenType type;
                    std::string text;
            };

            static void line_iterate(const std::string &output_string);
            static std::vector<Token> tokenize_line(std::istringstream &line);

            static bool is_number(const std::string &s);
    };
} // namespace core
