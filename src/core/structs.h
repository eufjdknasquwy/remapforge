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
            std::unordered_map<std::string, std::string> all_remap_strings; // from_key : to_key (strings)
            std::unordered_map<int, int> all_remap_codes;                   // from_key : to_key (evdev codes)

            std::unordered_set<std::string> all_input_strings;
            std::unordered_set<std::string> all_output_strings;

            std::unordered_set<int> all_input_codes;
            std::unordered_set<int> all_output_codes;
    };

    struct Remap
    {
            std::string config_name = ""; // name of a config
            std::string remap_name = "";  // name of a remap

            std::string input_string = "";
            std::string output_string = "";

            std::unordered_set<int> input_code;
            std::unordered_set<int> output_code;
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
