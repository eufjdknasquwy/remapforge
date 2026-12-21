#pragma once
#include <string>
namespace core
{
    std::string get_home_dir();

    inline constexpr std::string PROJECT_NAME_STRING = std::string(PROJECT_NAME);
    inline constexpr std::string PROJECT_GENERIC_NAME_STRING = std::string(PROJECT_GENERIC_NAME);
    inline constexpr std::string PROJECT_VERSION_STRING = std::string(PROJECT_VERSION);

    inline constexpr const char *DEFAULT_CONFIG_PATH = "/org/example/remapforge/default_config.json";
} // namespace core
