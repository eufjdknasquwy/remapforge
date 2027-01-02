#include "core/config_loader.h"
#include "core/constants.h"
#include "core/enums.h"
#include "core/structs.h"
#include "utils/logger.h"
#include <exception>
#include <filesystem>
#include <fstream>
#include <giomm.h>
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
        utils::Logger::log(core::LogLevel::Error, "Failed to load JSON");
        utils::Logger::log(core::LogLevel::Error, "Message: " + std::string(e.what()));

        utils::Logger::flush_err_buffer();
    }
}
void core::ConfigLoader::load_remaps()
{
    core::ConfigLoader::ensure_config_exists();

    const std::string config_dir = core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/";

    std::vector<std::string> devices;
    std::vector<std::string> configs;
    std::map<std::string, std::vector<std::string>> device_configs;

    for (const auto &entry : fs::directory_iterator(config_dir))
    {
        if (entry.is_directory())
        {
            const std::string device_name = entry.path().filename().string();
            devices.push_back(entry.path().filename().string());

            for (const auto &config : fs::directory_iterator(entry))
            {
                const std::string config_name = config.path().filename().string();
                device_configs[device_name].push_back(config_name);
                if (config.is_regular_file()) configs.push_back(config_name);
            }
        }
    }

    for (auto &device :
         core::all_devices) // clear every remap and config device has to ensure that there will be no duplicates
    {
        device.all_remaps.all_input_codes.clear();
        device.all_remaps.all_input_strings.clear();
        device.all_remaps.all_output_codes.clear();
        device.all_remaps.all_output_strings.clear();
        device.all_remaps.all_remap_codes.clear();
        device.all_remaps.all_remap_strings.clear();

        device.configs.clear();
    }

    json json_remaps; // caching json so it won't be created every cycle
    for (const std::string &device_name : devices)
    {
        for (const std::string config_name : device_configs[device_name])
        {
            json_remaps = nullptr; // clear out previous json
            load_json(json_remaps, config_dir + sanitize_filename(device_name) + "/" + config_name);

            struct core::Config config;

            std::string remap_config_name = config_name;

            if (remap_config_name.find(".json") != std::string::npos)    // find only .json files
                remap_config_name.erase(remap_config_name.length() - 5); // remove ".json"

            config.config_name = remap_config_name;

            for (const auto &remap_entry : json_remaps)
            {
                const std::string remap_name_string = remap_entry.value("name", "");
                const std::string input_string = remap_entry.value("input", "");
                const std::string output_string = remap_entry.value("output", "");
                const std::string simulation_mode_string =
                    remap_entry.value("simulation_mode", std::string(core::SIMULATION_MODE_PRESS));
                const std::string target_uinput_string = remap_entry.value("target_uinput", "keyboard + mouse");
                const int repeat_interval_string = remap_entry.value("repeat_interval", 100);

                for (auto &device : core::all_devices)
                {
                    if (sanitize_filename(device.name) != device_name) continue;

                    device.all_remaps.all_input_strings.insert(input_string);
                    device.all_remaps.all_output_strings.insert(output_string);
                    device.all_remaps.all_remap_strings[input_string] = output_string;

                    struct core::Remap remap;

                    remap.config_name = remap_config_name;
                    remap.remap_name = remap_name_string;

                    remap.input_string = input_string;
                    remap.output_string = output_string;

                    config.simulation_mode_string = simulation_mode_string;
                    config.simulation_mode = string_sim_mode_to_enum(simulation_mode_string);

                    config.target_uinput_string = target_uinput_string;
                    config.target_uinput = string_target_to_enum(target_uinput_string);

                    config.repeat_interval = repeat_interval_string;

                    config.remaps.push_back(std::move(remap));
                }
            }
            for (auto &device : core::all_devices)
            {
                if (sanitize_filename(device.name) != device_name) continue;

                if (!config.remaps.empty())
                {
                    device.configs.push_back(std::move(config));
                }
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
            std::ofstream config_file{dev_config_dir + "/config.json"};

            if (!config_file.is_open())
            {
                utils::Logger::log(core::LogLevel::Error,
                                   "Failed to create default config file for device " + dev.name);
                utils::Logger::flush_err_buffer();
                return;
            }

            std::string text = load_default_config();
            config_file << text;
        }
    }
}
void core::ConfigLoader::load_settings()
{
    core::ConfigLoader::ensure_settings_exist();

    const std::string config_dir = core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/";
    const std::string settings_dir = config_dir + "settings.json";

    json json;
    load_json(json, settings_dir);

    struct core::Settings settings;

    settings.colorful_output = json.value("colorful_output", true);
    settings.create_pair = json.value("create_pair", true);
    settings.record_timeout = json.value("record_timeout", 3);
    settings.block_original_input = json.value("block_original_input", true);

    core::settings = settings;
}
void core::ConfigLoader::ensure_settings_exist()
{
    const std::string config_dir = core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/";
    const std::string settings_path = config_dir + "settings.json";

    if (!fs::exists(config_dir)) fs::create_directory(config_dir);

    if (fs::exists(settings_path)) return;

    std::ofstream settings_file{settings_path};

    if (!settings_file.is_open())
    {
        utils::Logger::log(core::LogLevel::Error, "Failed to create default settings file");
        utils::Logger::flush_err_buffer();
        return;
    }

    std::string text = load_default_settings();
    settings_file << text;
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
    return load_embedded_string(std::string(core::DEFAULT_CONFIG_PATH).c_str());
}
std::string core::ConfigLoader::load_default_settings()
{
    return load_embedded_string(std::string(core::DEFAULT_SETTINGS_PATH).c_str());
}
std::string core::ConfigLoader::load_embedded_string(const char *path)
{
    GError *error = nullptr;
    GBytes *bytes = g_resources_lookup_data(path, G_RESOURCE_LOOKUP_FLAGS_NONE, &error);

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
void core::ConfigLoader::export_remaps(const struct core::Device &dev, const std::string &config_name)
{
    using ojson = nlohmann::ordered_json;

    ojson j = ojson::array();

    for (const auto &config : dev.configs)
    {
        if (dev.current_config_name != config.config_name) continue;

        for (const auto &remap : config.remaps)
        {
            j.push_back(ojson{{"name", remap.remap_name},
                              {"input", remap.input_string},
                              {"output", remap.output_string},
                              {"simulation_mode", config.simulation_mode_string},
                              {"target_uinput", config.target_uinput_string},
                              {"repeat_interval", config.repeat_interval}});
        }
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
void core::ConfigLoader::export_settings(const struct core::Settings &settings)
{
    using ojson = nlohmann::ordered_json;

    ojson j = ojson::object();

    j["colorful_output"] = core::settings.colorful_output;
    j["create_pair"] = core::settings.create_pair;
    j["record_timeout"] = core::settings.record_timeout;
    j["block_original_input"] = core::settings.block_original_input;

    const std::string config_path = core::get_home_dir() + "/.config/" + core::PROJECT_NAME_STRING + "/settings.json";
    auto file = std::ofstream{config_path};

    file << j.dump(4);
}
