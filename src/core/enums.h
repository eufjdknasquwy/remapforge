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
        Press,
        Release,
        PressRelease,
        Repeat,
        StickyRepeat,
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
