#include "core/config_loader.h"
#include "core/constants.h"
#include "core/structs.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <libevdev/libevdev.h>
#include <nlohmann/json.hpp>
#include <string>
using json = nlohmann::json;
namespace fs = std::filesystem;
void core::ConfigLoader::load_json(json &json_config, const std::string &path)
{
    std::ifstream config_file;
    config_file.open(path);
    if (!config_file.is_open()) throw std::runtime_error("Failed to open config");
    json_config = json::parse(config_file, nullptr, true, true);
}
void core::ConfigLoader::load_remaps()
{
    core::ConfigLoader::ensure_config_exists();

    const std::string config_dir = core::get_home_dir() + "/.config/remapforge/";

    std::vector<std::string> devices;

    for (const auto &entry : fs::directory_iterator(config_dir))
    {
        if (entry.is_directory()) devices.push_back(entry.path().filename().string());
    }

    json json_remaps;
    for (const std::string &device : devices)
    {
        json_remaps = nullptr;
        load_json(json_remaps, config_dir + "config.json");

        const auto &remaps_entries = json_remaps["remaps"];
        for (const auto &remap_entry : remaps_entries)
        {
            const std::string from_key = remap_entry.value("from", "");
            const std::string to_key = remap_entry.value("to", "");

            const int from_key_code = libevdev_event_code_from_name(EV_KEY, from_key.c_str());
            const int to_key_code = libevdev_event_code_from_name(EV_KEY, to_key.c_str());

            for (auto &d : core::all_devices)
            {
                if (d.name == device)
                {
                    d.remaps.remaps[from_key_code] = to_key_code;
                    d.remaps.from_keys.insert(from_key_code);
                    d.remaps.to_keys.insert(to_key_code);
                }
            }
        }
    }
}
void core::ConfigLoader::ensure_config_exists()
{
    const std::string config_dir = core::get_home_dir() + "/.config/remapforge/";

    if (!fs::exists(config_dir))
    {
        fs::create_directory(config_dir);
    }

    std::string dev_config_dir = "";
    for (const auto &dev : core::all_devices)
    {
        dev_config_dir = config_dir + dev.name;

        if (!fs::exists(dev_config_dir)) fs::create_directory(dev_config_dir);

        if (fs::is_empty(dev_config_dir))
        {
            std::ofstream config_file(dev_config_dir + "config.json");

            if (!config_file.is_open())
            {
                std::cerr << "Failed to create default config file for device " << dev.name << " \n";
                return;
            }

            config_file << "{\n}";
        }
    }
}
