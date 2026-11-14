#include "core/config_loader.h"
#include <fstream>
#include <nlohmann/json.hpp>
void core::ConfigLoader::load_json(json &json_config, const std::string &path)
{
    std::ifstream config_file;
    config_file.open(path);
    if (!config_file.is_open()) throw std::runtime_error("Failed openning config");
    json_config = json::parse(config_file, nullptr, true, true);
}
