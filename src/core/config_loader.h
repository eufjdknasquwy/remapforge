#include "core/structs.h"
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>
using json = nlohmann::json;
namespace core
{
    class ConfigLoader
    {
        public:
            ConfigLoader() = delete;

            static void load_json(json &json_config, const std::string &path);
            static void load_remaps();
            static void ensure_config_exists();
            static std::string sanitize_filename(const std::string &name);
            static std::vector<std::string> get_configs(const std::string &device);
            static void export_remaps(const struct core::Device &dev, std::string &config_name);
            static void export_settings(const struct core::Settings &settings);

        private:
            static std::string load_default_config();
    };
} // namespace core
