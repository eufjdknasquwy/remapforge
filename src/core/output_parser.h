#include "core/structs.h"
namespace core
{
    class OutputParser
    {
        public:
            static void parse_string_remaps(core::Device &dev);

        private:
            enum class TokenType
            {
                // ACTION, // press or release
                KEY,  // key to do action with
                PLUS, // chain of actions
                STAR, // repeat one action x times
                NUM,
                LOOP // repeat x times
            };

            static bool is_number(const std::string &s);
    };
} // namespace core
