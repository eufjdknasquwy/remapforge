#include "core/config_loader.h"
#include "core/constants.h"
#include "core/structs.h"
#include <exception>
#include <filesystem>
#include <fstream>
#include <giomm.h>
#include <iostream>
#include <libevdev/libevdev.h>
#include <nlohmann/json.hpp>
#include <string>
using json = nlohmann::json;
namespace fs = std::filesystem;
void core::ConfigLoader::load_json(json &json_config, const std::string &path)
{
    try
    {
        std::ifstream config_file{path};
        if (!config_file.is_open()) throw std::runtime_error("Failed to open config");
        json_config = json::parse(config_file, nullptr, true, true);
    }
    catch (std::exception &e)
    {
        std::cout << "Failed to load JSON: " << std::endl;
        std::cout << "Message: " << e.what() << std::endl;
    }
}
void core::ConfigLoader::load_remaps()
{
    core::ConfigLoader::ensure_config_exists();

    const std::string config_dir = core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/";

    std::vector<std::string> devices;

    for (const auto &entry : fs::directory_iterator(config_dir))
    {
        if (entry.is_directory())
        {
            devices.push_back(entry.path().filename().string());
        }
    }

    json json_remaps;
    for (const std::string &device : devices)
    {
        json_remaps = nullptr;
        load_json(json_remaps, config_dir + sanitize_filename(device) + "/config.json");

        for (const auto &remap_entry : json_remaps)
        {
            const std::string remap_name_string = remap_entry.value("name", "");
            const std::string input_string = remap_entry.value("input", "");
            const std::string output_string = remap_entry.value("output", "");

            for (auto &d : core::all_devices)
            {
                if (sanitize_filename(d.name) != device) continue;

                d.all_remaps.all_input_strings.insert(input_string);
                d.all_remaps.all_output_strings.insert(output_string);
                d.all_remaps.all_remap_strings[input_string] = output_string;

                struct core::MacroAction macro;

                int input_code = libevdev_event_code_from_name(EV_KEY, input_string.c_str());

                d.all_remaps.all_input_codes.insert(input_code);
                d.all_remaps.all_output_codes.insert(macro);
                d.all_remaps.all_remap_codes[input_code] = macro;

                struct core::Remap remap;

                remap.config_name = "config";
                remap.remap_name = remap_name_string;

                remap.input_string = input_string;
                remap.output_string = output_string;

                remap.input_code = input_code;
                remap.output_code = macro;

                d.remaps.push_back(remap);
            }
        }
    }
}
void core::ConfigLoader::ensure_config_exists()
{
    const std::string config_dir = core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/";

    if (!fs::exists(config_dir)) fs::create_directory(config_dir);

    std::string dev_config_dir = "";
    for (const auto &dev : core::all_devices)
    {
        std::string safe_dev_name = sanitize_filename(dev.name);
        dev_config_dir = config_dir + safe_dev_name;

        if (!fs::exists(dev_config_dir)) fs::create_directory(dev_config_dir);

        if (fs::is_empty(dev_config_dir))
        {
            std::ofstream config_file(dev_config_dir + "/config.json");

            if (!config_file.is_open())
            {
                std::cerr << "Failed to create default config file for device " << dev.name << " \n";
                return;
            }

            // std::string text = "{\n\t\"remaps\":\n\t[\n\t\t{ \"from\": \"BTN_LEFT\", \"to\": \"BTN_RIGHT\"
            // }\n\t]\n}";
            std::string text = load_default_config();
            config_file << text;
        }
    }
}
std::string core::ConfigLoader::sanitize_filename(const std::string &name)
{
    std::string safe_name = name;

    for (char &c : safe_name)
    {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
        {
            c = '_';
        }
    }

    safe_name.erase(safe_name.begin(), std::find_if(safe_name.begin(), safe_name.end(),
                                                    [](unsigned char ch) { return !std::isspace(ch); }));
    safe_name.erase(
        std::find_if(safe_name.rbegin(), safe_name.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(),
        safe_name.end());

    return safe_name;
}
std::vector<std::string> core::ConfigLoader::get_configs(const std::string &device)
{
    const std::string config_dir =
        core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/" + sanitize_filename(device);

    std::vector<std::string> configs;

    std::string config_file_name = "";
    for (const auto &entry : fs::directory_iterator(config_dir))
    {
        if (!entry.is_regular_file()) continue;

        config_file_name = entry.path().filename().string();

        if (config_file_name.find(".json") != std::string::npos)   // find only .json files
            config_file_name.erase(config_file_name.length() - 5); // remove ".json"

        configs.push_back(config_file_name);
    }

    return configs;
}
std::string core::ConfigLoader::load_default_config()
{
    GError *error = nullptr;
    GBytes *bytes = g_resources_lookup_data(core::DEFAULT_CONFIG_PATH, G_RESOURCE_LOOKUP_FLAGS_NONE, &error);

    if (error)
    {
        g_error_free(error);
        return "";
    }

    if (!bytes) return "";

    gsize size;
    gconstpointer data = g_bytes_get_data(bytes, &size);
    std::string result(static_cast<const char *>(data), size);

    g_bytes_unref(bytes);
    return result;
}
void core::ConfigLoader::export_remaps(core::Device &dev, std::string &config_name)
{
    using ojson = nlohmann::ordered_json;

    ojson j = ojson::array();

    for (const auto &remap : dev.remaps)
    {
        j.push_back(ojson{{"name", remap.remap_name}, {"input", remap.input_string}, {"output", remap.output_string}});
    }

    std::string json_extension = ".json";

    if (config_name.find(".json") != std::string::npos)
    {
        json_extension = "";
    }

    const std::string config_path = core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/" +
                                    sanitize_filename(dev.name) + "/" + config_name + json_extension;
    auto file = std::ofstream{config_path};

    file << j.dump(4);
}
