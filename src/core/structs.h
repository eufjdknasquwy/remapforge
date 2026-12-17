#pragma once
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace core
{
    struct Remaps
    {
            std::unordered_map<int, int> remaps; // from_key : to_key
            std::unordered_set<int> from_keys;
            std::unordered_set<int> to_keys;
    };

    struct VirtualDevice
    {
            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;
    };
    inline std::vector<core::VirtualDevice> all_virtual_devices;

    struct Device
    {
            std::string name = "";
            std::string devnode = "";

            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;

            struct core::Remaps remaps;
            struct core::VirtualDevice *virtual_device = nullptr;
    };
    inline std::vector<core::Device> all_devices;

    struct Settings
    {
            int window_width = 800;
            int window_height = 550;
            bool window_maximized = true;
    };
    inline core::Settings settings;

    struct Args
    {
            bool tray = false;
    };
    inline core::Args args;
} // namespace core
