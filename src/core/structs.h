#pragma once
namespace core
{
    struct RealDevice
    {
            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;
    };
    inline RealDevice real_device;

    struct VirtualDevice
    {
            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;
    };
    inline VirtualDevice virtual_device;

    struct Settings
    {
    };
    inline Settings settings;

    struct Args
    {
            bool tray = false;
    };
    inline Args args;
} // namespace core
