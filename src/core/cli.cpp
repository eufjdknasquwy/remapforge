#include "core/cli.h"
#include "core/config_loader.h"
#include "core/device_handler.h"
#include "core/enums.h"
#include "core/structs.h"
#include "utils/logger.h"
void core::CLI::list_devices()
{
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    for (const auto &device : core::all_devices)
    {
        utils::Logger::log(core::LogLevel::Info, device.name);
    }

    utils::Logger::flush_buffer();
}
void core::CLI::list_configs(std::string &device)
{
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    for (const auto &dev : core::all_devices)
    {
        if (dev.name == device)
        {
            for (const auto &config : dev.configs)
            {
                utils::Logger::log(core::LogLevel::Info, config.config_name);
            }
        }
    }

    utils::Logger::flush_buffer();
}
