#include "core/cli.h"
#include "core/config_loader.h"
#include "core/constants.h"
#include "core/device_handler.h"
#include "core/enums.h"
#include "core/remapper.h"
#include "core/structs.h"
#include "utils/logger.h"
#include <cstdlib>
#include <readline/history.h>
#include <readline/readline.h>
#include <thread>
void core::CLI::run_interactive()
{
    const std::string prompt = "[" + PROJECT_NAME_STRING + "] > ";

    char *line;
    std::string input = "";
    std::string command = "";
    std::string arg = "";
    std::vector<std::string> args;

    while (true)
    {
        line = readline(prompt.c_str());

        if (!line) continue;

        input = line;
        free(line);

        if (input.empty()) continue;
        add_history(input.c_str());

        auto tokens = split_args(input);
        if (tokens.empty()) continue;

        const std::string &command = tokens[0];
        std::vector<std::string> args(tokens.begin() + 1, tokens.end());

        if (command == "list-devices") list_devices();
        else if (command == "list-configs")
        {
            if (args.size() < 1)
            {
                utils::Logger::log(core::LogLevel::Error, "Usage: list-configs <device>");
                utils::Logger::flush_err_buffer();
                continue;
            }
            const std::string device = args[0];
            list_configs(device);
        }
        else if (command == "apply")
        {
            if (args.size() < 2)
            {
                utils::Logger::log(core::LogLevel::Error, "Usage: apply <device> <config>");
                utils::Logger::flush_err_buffer();
                continue;
            }
            const std::string device = args[0];
            const std::string config = args[1];
            std::thread(apply_remaps, device, config).detach(); // launch in another thread so it doesn't block input
        }
        else if (command == "stop")
        {
            if (args.size() < 2)
            {
                utils::Logger::log(core::LogLevel::Error, "Usage: stop <device> <config>");
                utils::Logger::flush_err_buffer();
                continue;
            }
            const std::string device = args[0];
            const std::string config = args[1];
            stop_remapping(device, config);
        }
        else if (command == "quit" || command == "exit")
        {
            utils::Logger::log(core::LogLevel::Info, "Exiting ...");
            std::exit(0);
        }
        else
        {
            utils::Logger::log(core::LogLevel::Error, "Unknown parameter '" + command + "'");
        }
    }
}
std::vector<std::string> core::CLI::split_args(const std::string &s)
{
    std::vector<std::string> out;
    std::string cur;

    bool in_single = false;
    bool in_double = false;
    bool escape = false;

    for (char c : s)
    {
        if (escape)
        {
            cur += c;
            escape = false;
            continue;
        }
        if (c == '\\' && !in_single)
        {
            escape = true;
            continue;
        }
        if (c == '\'' && !in_double)
        {
            in_single = !in_single;
            continue;
        }
        if (c == '"' && !in_single)
        {
            in_double = !in_double;
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(c)) && !in_single && !in_double)
        {
            if (!cur.empty())
            {
                out.push_back(cur);
                cur.clear();
            }
            continue;
        }
        cur += c;
    }
    if (!cur.empty()) out.push_back(cur);

    return out;
}
void core::CLI::list_devices()
{
    for (const struct core::Device &dev : core::all_devices)
    {
        utils::Logger::log(core::LogLevel::Info, dev.name);
    }

    utils::Logger::flush_buffer();
}
void core::CLI::list_configs(const std::string &dev_name)
{
    for (const struct core::Device &device : core::all_devices)
    {
        if (device.name == dev_name)
        {
            for (const auto &config : device.configs)
            {
                utils::Logger::log(core::LogLevel::Info, config.config_name);
            }
        }
    }

    utils::Logger::flush_buffer();
}
void core::CLI::apply_remaps(const std::string &dev_name, const std::string &config_name)
{
    struct Device *current_dev;

    for (struct Device &device : core::all_devices)
    {
        if (device.name == dev_name)
        {
            current_dev = &device;
        }
    }

    if (!current_dev)
    {
        utils::Logger::log(core::LogLevel::Error,
                           "Couldn't find device to remap: check if the name is correct, including spaces");
        utils::Logger::flush_err_buffer();
        return;
    }

    for (struct Config &config : current_dev->configs)
    {
        if (config.config_name == config_name)
        {
            current_dev->current_config = &config;
            current_dev->current_config_name = config.config_name;
        }
    }

    try
    {
        core::Remapper::setup_remapping(*current_dev);
    }
    catch (const std::runtime_error &e)
    {
        utils::Logger::log(core::LogLevel::Error, "\nError occured: ");
        utils::Logger::log(core::LogLevel::Error, "Message: " + std::string(e.what()));

        utils::Logger::flush_err_buffer();
    }
    catch (const std::exception &e)
    {
        utils::Logger::log(core::LogLevel::Error, "\nUnexpected error occured: ");
        utils::Logger::log(core::LogLevel::Error, "Message: " + std::string(e.what()));

        utils::Logger::flush_err_buffer();
    }
}
void core::CLI::stop_remapping(const std::string &dev_name, const std::string &config_name)
{
    struct Device *current_dev;

    for (struct Device &device : core::all_devices)
    {
        if (device.name == dev_name)
        {
            current_dev = &device;
        }
    }

    if (!current_dev)
    {
        utils::Logger::log(core::LogLevel::Error,
                           "Couldn't find device to remap: check if the name is correct, including spaces");
        utils::Logger::flush_err_buffer();
        return;
    }

    for (struct Config &config : current_dev->configs)
    {
        if (config.config_name == config_name)
        {
            current_dev->current_config = &config;
            current_dev->current_config_name = config.config_name;
        }
    }

    core::Remapper::stop_remapping(*current_dev);
}
