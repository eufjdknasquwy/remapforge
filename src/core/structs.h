#pragma once
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace core
{
    struct Remaps
    {
            std::unordered_map<int, int> all_remaps; // from_key : to_key
            std::unordered_set<int> all_from_keys;
            std::unordered_set<int> all_to_keys;
    };

    struct Remap
    {
            std::string config_name = ""; // name of a config
            std::string remap_name = "";  // name of a remap
            std::unordered_set<int> from_key;
            std::unordered_set<int> to_key;
    };

    struct VirtualDevice
    {
            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;
    };
    inline std::vector<struct core::VirtualDevice> all_virtual_devices;

    struct Device
    {
            struct core::Remaps all_remaps;
            std::vector<struct core::Remap> remaps;

            std::string name = "";
            std::string devnode = "";

            std::shared_ptr<struct core::VirtualDevice> virtual_device = nullptr;

            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;
    };
    inline std::vector<struct core::Device> all_devices;

    struct Settings
    {
            int window_width = 800;
            int window_height = 550;
            bool window_maximized = true;
    };
    inline struct core::Settings settings;

    struct Args
    {
            bool tray = false;
    };
    inline struct core::Args args;
} // namespace core
