#pragma once
#include <string>
namespace core
{
    std::string get_home_dir();

    inline constexpr std::string PROJECT_NAME_STRING = std::string(PROJECT_NAME);
    inline constexpr std::string PROJECT_GENERIC_NAME_STRING = std::string(PROJECT_GENERIC_NAME);
    inline constexpr std::string PROJECT_VERSION_STRING = std::string(PROJECT_VERSION);

    inline constexpr std::string_view KEYBOARD_TARGET_UINPUT = "keyboard";
    inline constexpr std::string_view MOUSE_TARGET_UINPUT = "mouse";
    inline constexpr std::string_view GAMEPAD_TARGET_UINPUT = "gamepad";
    inline constexpr std::string_view KEYBOARD_MOUSE_TARGET_UINPUT = "keyboard + mouse";
    inline constexpr std::string_view ALL_TARGET_UINPUT = "keyboard + mouse + gamepad";

    inline constexpr const char *DEFAULT_CONFIG_PATH = "/org/example/remapforge/default_config.json";
} // namespace core
