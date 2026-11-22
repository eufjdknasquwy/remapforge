#include "core/config_loader.h"
#include "core/constants.h"
#include "core/structs.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <libevdev/libevdev.h>
#include <nlohmann/json.hpp>
using json = nlohmann::json;
namespace fs = std::filesystem;
void core::ConfigLoader::load_json(json &json_config, const std::string &path)
{
    std::ifstream config_file;
    config_file.open(path);
    if (!config_file.is_open()) throw std::runtime_error("Failed openning config");
    json_config = json::parse(config_file, nullptr, true, true);
}
void core::ConfigLoader::load_remaps()
{
    core::ConfigLoader::ensure_config_exists();

    json json_remaps;
    load_json(json_remaps, core::get_home_dir() + "/.config/remapforge/remap.json");

    const auto remaps_entries = json_remaps["remaps"];
    for (const auto &remap_entry : remaps_entries)
    {
        const std::string from_key = remap_entry.value("from", "");
        const std::string to_key = remap_entry.value("to", "");

        const int from_key_code = libevdev_event_code_from_name(EV_KEY, from_key.c_str());
        const int to_key_code = libevdev_event_code_from_name(EV_KEY, to_key.c_str());

        core::remaps.remaps[from_key_code] = to_key_code;
        core::remaps.from_keys.insert(from_key_code);
        core::remaps.to_keys.insert(to_key_code);
    }
}
void core::ConfigLoader::ensure_config_exists()
{
    const auto config_directory = core::get_home_dir() + "/.config/remapforge";
    const auto config_file_path = config_directory + "/remap.json";

    if (!fs::exists(config_directory))
    {
        fs::create_directory(config_directory);
    }
    if (!fs::exists(config_file_path))
    {
        std::ofstream config_file(config_file_path);

        if (!config_file.is_open())
        {
            std::cerr << "Failed to create config file\n";
            return;
        }

        config_file << "{\n}";
    }
}
