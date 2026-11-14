#include <nlohmann/json_fwd.hpp>
using json = nlohmann::json;
// namespace fs = std::filesystem;
namespace core
{
    class ConfigLoader
    {
        public:
            static void load_json(json &json_config, const std::string &path);

        private:
    };
} // namespace core
