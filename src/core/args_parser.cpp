#include "core/args_parser.h"
#include "core/constants.h"
#include "core/structs.h"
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
        else if (arg == "-v" || arg == "--verbose") core::args.verbose = true;
        else if (arg == "-q" || arg == "--quiet") core::args.quiet = true;
        else
        {
            std::cout << "Unknown parameter '" << arg << "', see --help or -h" << std::endl;
            std::exit(1);
        }
    }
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
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-v, --verbose", "Include debug messages in logs");
    print_help_msg(DEFAULT_HELP_FLAG_WIDTH, "-q, --quiet", "Do not log info");

    std::cout << "\n";

    std::cout.flush();
}
void core::ArgsParser::print_help_msg(const int indent, std::string_view arg, std::string_view desc)
{
    std::cout << "  " << std::left << std::setw(indent) << arg << "  " << desc << "\n";
}
