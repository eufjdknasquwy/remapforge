#include "core/constants.h"
#include "core/enums.h"
#include <glibmm.h>
// namespace fs = std::filesystem;
std::string core::get_home_dir()
{
    return Glib::get_home_dir();
}
enum core::SimulationMode core::string_sim_mode_to_enum(const std::string &mode)
{
    if (mode == core::SIMULATION_MODE_PRESS) return core::SimulationMode::Press;
    if (mode == core::SIMULATION_MODE_RELEASE) return core::SimulationMode::Release;
    if (mode == core::SIMULATION_MODE_PRESS_AND_RELEASE) return core::SimulationMode::PressRelease;
    if (mode == core::SIMULATION_MODE_REPEAT) return core::SimulationMode::Repeat;
    if (mode == core::SIMULATION_MODE_STICKY_REPEAT) return core::SimulationMode::StickyRepeat;
    if (mode == core::SIMULATION_MODE_STICKY_HOLD) return core::SimulationMode::StickyHold;

    return core::SimulationMode::Unknown;
}
enum core::TargetUInput core::string_target_to_enum(const std::string &target)
{
    if (target == core::KEYBOARD_TARGET_UINPUT) return core::TargetUInput::Keyboard;
    if (target == core::MOUSE_TARGET_UINPUT) return core::TargetUInput::Mouse;
    if (target == core::GAMEPAD_TARGET_UINPUT) return core::TargetUInput::Gamepad;
    if (target == core::KEYBOARD_MOUSE_TARGET_UINPUT) return core::TargetUInput::KeyboardMouse;
    if (target == core::ALL_TARGET_UINPUT) return core::TargetUInput::All;

    return core::TargetUInput::Unknown;
}
