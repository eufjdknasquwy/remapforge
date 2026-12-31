#pragma once
#include "core/enums.h"
#include <string>
#include <string_view>
namespace core
{
    std::string get_home_dir();
    enum core::SimulationMode string_sim_mode_to_enum(const std::string &mode);
    enum core::TargetUInput string_target_to_enum(const std::string &target);

    inline constexpr std::string PROJECT_NAME_STRING = std::string(PROJECT_NAME);
    inline constexpr std::string PROJECT_GENERIC_NAME_STRING = std::string(PROJECT_GENERIC_NAME);
    inline constexpr std::string PROJECT_VERSION_STRING = std::string(PROJECT_VERSION);

    inline constexpr std::string_view SIMULATION_MODE_PRESS = "press";
    inline constexpr std::string_view SIMULATION_MODE_RELEASE = "release";
    inline constexpr std::string_view SIMULATION_MODE_PRESS_AND_RELEASE = "press + release";
    inline constexpr std::string_view SIMULATION_MODE_REPEAT = "repeat while button is down";
    inline constexpr std::string_view SIMULATION_MODE_STICKY_REPEAT = "sticky repeat";
    inline constexpr std::string_view SIMULATION_MODE_STICKY_HOLD = "sticky hold";
    inline constexpr std::string_view ALL_SIMULATION_MODES[6] = {
        SIMULATION_MODE_PRESS,  SIMULATION_MODE_RELEASE,       SIMULATION_MODE_PRESS_AND_RELEASE,
        SIMULATION_MODE_REPEAT, SIMULATION_MODE_STICKY_REPEAT, SIMULATION_MODE_STICKY_HOLD};

    inline constexpr std::string_view KEYBOARD_TARGET_UINPUT = "keyboard";
    inline constexpr std::string_view MOUSE_TARGET_UINPUT = "mouse";
    inline constexpr std::string_view GAMEPAD_TARGET_UINPUT = "gamepad";
    inline constexpr std::string_view KEYBOARD_MOUSE_TARGET_UINPUT = "keyboard + mouse";
    inline constexpr std::string_view ALL_TARGET_UINPUT = "keyboard + mouse + gamepad";
    inline constexpr std::string_view ALL_TARGET_UINPUT_MODES[5] = {KEYBOARD_TARGET_UINPUT, MOUSE_TARGET_UINPUT,
                                                                    GAMEPAD_TARGET_UINPUT, KEYBOARD_MOUSE_TARGET_UINPUT,
                                                                    ALL_TARGET_UINPUT};

    inline constexpr const char *DEFAULT_CONFIG_PATH = "/org/example/remapforge/default_config.json";
} // namespace core
