#include "core/cli.h"
#include "core/config_loader.h"
#include "core/device_handler.h"
#include "core/enums.h"
#include "core/remapper.h"
#include "core/structs.h"
#include "utils/logger.h"
void core::CLI::list_devices()
{
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    for (const struct core::Device &dev : core::all_devices)
    {
        utils::Logger::log(core::LogLevel::Info, dev.name);
    }

    utils::Logger::flush_buffer();
}
void core::CLI::list_configs()
{
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    for (const struct core::Device &dev : core::all_devices)
    {
        if (dev.name == core::args.device)
        {
            for (const auto &config : dev.configs)
            {
                utils::Logger::log(core::LogLevel::Info, config.config_name);
            }
        }
    }

    utils::Logger::flush_buffer();
}
void core::CLI::apply_remaps()
{
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    struct Device current_dev;

    for (const struct Device &device : core::all_devices)
    {
        if (device.name == core::args.device)
        {
            current_dev = device;
        }
    }
    for (struct Config &config : current_dev.configs)
    {
        if (config.config_name == core::args.config)
        {
            current_dev.current_config = &config;
            current_dev.current_config_name = config.config_name;
        }
    }

    try
    {
        core::Remapper::setup_remapping(current_dev);
    }
    catch (const std::runtime_error &e)
    {
        utils::Logger::log(core::LogLevel::Error, "Error occured: ");
        utils::Logger::log(core::LogLevel::Error, "Message: " + std::string(e.what()));

        utils::Logger::flush_err_buffer();
    }
    catch (const std::exception &e)
    {
        utils::Logger::log(core::LogLevel::Error, "Unexpected error occured: ");
        utils::Logger::log(core::LogLevel::Error, "Message: " + std::string(e.what()));

        utils::Logger::flush_err_buffer();
    }
}
void core::CLI::stop_remaps()
{
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    struct Device current_dev;

    for (const struct Device &device : core::all_devices)
    {
        if (device.name == core::args.device)
        {
            current_dev = device;
        }
    }
    for (struct Config &config : current_dev.configs)
    {
        if (config.config_name == core::args.config)
        {
            current_dev.current_config = &config;
            current_dev.current_config_name = config.config_name;
        }
    }

    core::Remapper::stop_remapping(current_dev);
}
