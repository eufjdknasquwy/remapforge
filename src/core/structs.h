#pragma once
#include <unordered_map>
#include <unordered_set>
// #include <vector>
namespace core
{
    struct Remaps
    {
            std::unordered_map<int, int> remaps;
            std::unordered_set<int> from_keys;
            std::unordered_set<int> to_keys;
            // std::vector<std::unordered_map<std::string, std::unordered_map<std::string, std::string>>> remaps;
    };
    inline Remaps remaps;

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
