#include "core/args_parser.h"
#include "core/cli.h"
#include "core/config_loader.h"
#include "core/constants.h"
#include "core/device_handler.h"
#include "core/enums.h"
#include "core/structs.h"
#include "utils/logger.h"
#include <iostream>
void core::ArgsParser::parse(int argc, char *argv[])
{
    for (std::size_t i = 1; i < argc; ++i)
    {
        std::string arg = std::string(argv[i]);

        if (arg == "-h" || arg == "--help")
        {
            print_help();
            std::exit(0);
        }
        else if (arg == "-v" || arg == "--version")
        {
            std::cout << core::PROJECT_NAME_STRING << " v" << core::PROJECT_VERSION_STRING << std::endl;
            std::exit(0);
        }
        else if (arg == "-t" || arg == "--tray") core::args.tray = true;
        else if (arg == "-V" || arg == "--verbose") core::args.verbose = true;
        else if (arg == "-q" || arg == "--quiet") core::args.quiet = true;
        else if (arg == "-i" || arg == "--interactive") core::args.interactive = true;
        else if (arg == "--list-devices") core::args.list_devices = true;
        else if (arg == "--list-configs") core::args.list_configs = true;
        else if (arg == "--device")
        {
            if (i + 1 < argc) core::args.device = std::string(argv[i + 1]);
        }
        else if (arg == "--config")
        {
            if (i + 1 < argc) core::args.config = std::string(argv[i + 1]);
        }
        else if (arg == "--apply") core::args.apply_remaps = true;
        else if (arg == "--stop") core::args.stop_remapping = true;
        else if (arg == core::args.device || arg == core::args.config) continue;
        else
        {
            std::cout << "Unknown parameter '" << arg << "', see --help or -h" << std::endl;
            std::exit(1);
        }
    }

    core::args.cli = (core::args.interactive || core::args.list_devices || core::args.list_configs ||
                      !core::args.device.empty() || !core::args.config.empty() || core::args.apply_remaps ||
                      core::args.stop_remapping); // if any cli option is on turn on cli mode

    core::ConfigLoader::load_settings();
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    if (!core::args.cli) return; // if it's not cli mode go into gui mode

    if (core::args.interactive)
    {
        core::CLI::run_interactive();
    }
    if (core::args.list_devices)
    {
        core::CLI::list_devices();
        std::exit(0); // exit manually
    }
    if (core::args.list_configs)
    {
        if (!core::args.device.empty())
        {
            core::CLI::list_configs(core::args.device);
        }
        else
        {
            utils::Logger::log(core::LogLevel::Error, "--list-configs used without specifying the device");
            utils::Logger::flush_err_buffer();
            std::exit(1);
        }
        std::exit(0); // exit manually
    }
    if (core::args.apply_remaps)
    {
        if (!core::args.device.empty() && !core::args.config.empty())
        {
            core::CLI::apply_remaps(core::args.device, core::args.config);
        }
        else
        {
            utils::Logger::log(core::LogLevel::Error, "--apply used without specifying the device and/or config");
            utils::Logger::flush_err_buffer();
            std::exit(1);
        }
        std::exit(0); // exit manually
    }
    if (core::args.stop_remapping)
    {
        if (!core::args.device.empty() && !core::args.config.empty())
        {
            core::CLI::stop_remapping(core::args.device, core::args.config);
        }
        else
        {
            utils::Logger::log(core::LogLevel::Error, "--stop used without specifying the device and/or config");
            utils::Logger::flush_err_buffer();
            std::exit(1);
        }
        std::exit(0); // exit manually
    }

    std::exit(0); // exit after completing every cli mode command
}
void core::ArgsParser::print_help()
{
    constexpr int DEFAULT_HELP_FLAG_WIDTH = 25;

    std::cout << "Usage: " << PROJECT_NAME << " [OPTION...]\n";
    std::cout << "\n";
    std::cout << "Options:";

    std::cout << "\n";
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "General options:", "");
    std::cout << "\n";

    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-h, --help", "Show this help message");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-v, --version", "Show cache cleaner version");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-t, --tray", "Launch program in tray");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-V, --verbose", "Include debug messages in logs");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-q, --quiet", "Do not log info");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-i, --interactive", "Interactive mode");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "--list-devices", "List all devices");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "--list-configs", "List all configs of a device");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "--device", "Select device");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "--config", "Select config");

    std::cout << "\n";
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "Remap options:", "");
    std::cout << "\n";

    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "--apply",
                   "Apply remaps (choose device and config using --device and --config)");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "--stop",
                   "Stop remapping (choose device and config using --device and --config)");

    std::cout << "\n";

    std::cout.flush();
}
void core::ArgsParser::print_help_msg(const int indent, std::string_view arg, std::string_view desc)
{
    std::cout << "  " << std::left << std::setw(indent) << arg << "  " << desc << "\n";
}
