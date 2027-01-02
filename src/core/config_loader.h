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
            static void load_settings();
            static void ensure_settings_exist();
            static std::string sanitize_filename(const std::string &name);
            static std::vector<std::string> get_configs(const std::string &device);
            static void export_remaps(const struct core::Device &dev, const std::string &config_name);
            static void export_settings(const struct core::Settings &settings);

        private:
            static std::string load_default_config();
            static std::string load_default_settings();
            static std::string load_embedded_string(const char *path);
    };
} // namespace core
