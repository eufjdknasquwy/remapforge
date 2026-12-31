#pragma once
namespace core
{
    enum class LogLevel
    {
        Info,
        Warning,
        Error,
        Debug
    };

    enum class DeviceType
    {
        Keyboard,
        Mouse,
        Gamepad
    };

    enum class SimulationMode
    {
        Press = 1,
        Release = 0,
        PressRelease,
        Repeat,
        StickyRepeat,
        StickyHold,
        Unknown
    };

    enum class TargetUInput
    {
        Keyboard,
        Mouse,
        Gamepad,
        KeyboardMouse,
        All,
        Unknown
    };
} // namespace core
