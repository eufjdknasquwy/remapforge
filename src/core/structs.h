#pragma once
#include "core/enums.h"
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace core
{
    struct MacroAction
    {
            unsigned int type = EV_KEY;
            unsigned int code = 0;
            int value = 1;
            int delay_ms = 0;

            bool operator==(const struct core::MacroAction &) const = default;
    };

    struct Macro
    {
            std::vector<MacroAction> actions;

            bool operator==(const struct core::Macro &) const = default;
    };

    struct EventKey
    {
            unsigned int type;
            unsigned int code;

            bool operator==(const struct core::EventKey &) const = default;
    };

} // namespace core

namespace std
{
    template <> struct hash<struct core::MacroAction>
    {
            std::size_t operator()(const struct core::MacroAction &ma) const noexcept
            {
                std::size_t h = 0;

                h ^= std::hash<unsigned int>{}(ma.type) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
                h ^= std::hash<unsigned int>{}(ma.code) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
                h ^= std::hash<int>{}(ma.value) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
                h ^= std::hash<int>{}(ma.delay_ms) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);

                return h;
            }
    };

    template <> struct hash<struct core::Macro>
    {
            std::size_t operator()(const struct core::Macro &m) const noexcept
            {
                std::size_t h = 0;

                for (const struct core::MacroAction &ma : m.actions)
                {
                    std::size_t ha = std::hash<struct core::MacroAction>{}(ma);
                    h ^= ha + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
                }

                return h;
            }
    };

    template <> struct hash<struct core::EventKey>
    {
            std::size_t operator()(const struct core::EventKey &e) const noexcept
            {
                std::size_t h = 0;

                h ^= std::hash<unsigned int>{}(e.type) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
                h ^= std::hash<unsigned int>{}(e.code) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);

                return h;
            }
    };
} // namespace std

namespace core
{
    struct Remaps
    {
            std::unordered_map<std::string, std::string> all_remap_strings; // input : output (strings)
            std::unordered_map<struct core::EventKey, struct core::Macro>
                all_remap_codes; // input : output (macros/scripts)

            std::unordered_set<std::string> all_input_strings;
            std::unordered_set<std::string> all_output_strings;

            std::unordered_set<struct core::EventKey> all_input_codes;
            std::unordered_set<struct core::Macro> all_output_codes;
    };

    struct Remap
    {
            std::string config_name = ""; // name of a config
            std::string remap_name = "";  // name of a remap

            std::string input_string = "";
            std::string output_string = "";

            struct core::EventKey input_code;
            struct core::Macro output_code;
    };

    struct Config
    {
            std::vector<struct core::Remap> remaps;

            std::string config_name = "";

            std::string simulation_mode_string = "";
            enum core::SimulationMode simulation_mode = core::SimulationMode::Press;

            std::string target_uinput_string = "";
            enum core::TargetUInput target_uinput = core::TargetUInput::KeyboardMouse;

            unsigned int repeat_interval = 100;
    };

    struct DeviceCapabilities
    {
            std::unordered_set<unsigned int> types; // input types that device supports, like EV_KEY, EV_ABS
            std::unordered_map<unsigned int, std::unordered_set<unsigned int>>
                codes; // input codes that device supports, like BTN_LEFT for EV_KEY
    };

    struct VirtualDevice
    {
            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;

            VirtualDevice() = default;
            VirtualDevice(const VirtualDevice &) = delete;
            VirtualDevice &operator=(const VirtualDevice &) = delete;

            ~VirtualDevice()
            {
                destroy();
            }

            void destroy()
            {
                if (uidev)
                {
                    libevdev_uinput_destroy(uidev);
                    uidev = nullptr;
                }
                if (dev)
                {
                    libevdev_free(dev);
                    dev = nullptr;
                }
            }
    };
    inline std::vector<std::shared_ptr<struct core::VirtualDevice>> all_virtual_devices;

    struct Device
    {
            struct core::DeviceCapabilities capabilities; // what types and codes device has

            struct core::Remaps all_remaps;
            std::vector<struct core::Config> configs; // configs that device has

            std::string name = "";
            std::string devnode = "";
            std::string current_config_name = ""; // updates on apply remaps button press
            struct core::Config *current_config;  // updates on apply remaps button press
            enum core::DeviceType type;

            std::shared_ptr<struct core::VirtualDevice> virtual_device = nullptr;

            struct libevdev *dev = nullptr;
            struct libevdev_uinput *uidev = nullptr;

            std::shared_ptr<std::atomic<bool>> remapping_on = std::make_shared<std::atomic<bool>>(false);
    };
    inline std::vector<struct core::Device> all_devices;

    struct RecordResult
    {
            bool done = false;
            struct input_event ev{};
    };

    struct Settings
    {
            bool colorful_output = true;
            bool create_pair = true;
            int record_timeout = 3;
            bool block_original_input = true;
    };
    inline struct core::Settings settings;

    struct Args
    {
            bool tray = false;

            bool verbose = false;
            bool quiet = false;

            bool cli = false;
            bool interactive = false;

            bool list_devices = false;
            bool list_configs = false;

            std::string device = "";
            std::string config = "";

            bool apply_remaps = false;
            bool stop_remapping = false;
    };
    inline struct core::Args args;
} // namespace core
