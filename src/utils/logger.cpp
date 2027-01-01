#include "utils/logger.h"
#include "core/enums.h"
#include "core/structs.h"
#include <chrono>
#include <ctime>
#include <iostream>
std::shared_ptr<ui::ErrorWindow> utils::Logger::s_err_dialog{nullptr};
std::mutex utils::Logger::s_log_mutex;
std::string utils::Logger::s_err_buffer;
void utils::Logger::init(std::shared_ptr<ui::ErrorWindow> err_dialog)
{
    s_err_dialog = std::move(err_dialog);
}
void utils::Logger::log(core::LogLevel level, const std::string &msg)
{
    std::string full_msg = msg;
    if (!core::args.cli)
    {
        full_msg = "[" + timestamp("") + "] " + "[" + level_to_str(level) + "] " + std::string(msg);
    }

    switch (level)
    {
        case core::LogLevel::Info:
        {
            if (core::args.quiet && !core::args.verbose) return;

            if (core::settings.colorful_output) std::cerr << GREEN << full_msg << RESET << "\n";
            else std::cerr << RESET << full_msg << RESET << "\n";

            break;
        }
        case core::LogLevel::Warning:
        {
            if (core::settings.colorful_output) std::cerr << YELLOW << full_msg << RESET << "\n";
            else std::cerr << RESET << full_msg << RESET << "\n";

            break;
        }
        case core::LogLevel::Error:
        {
            std::lock_guard<std::mutex> lock(s_log_mutex);

            if (core::settings.colorful_output) std::cerr << RED << full_msg << RESET << "\n";
            else std::cerr << RESET << full_msg << RESET << "\n";

            s_err_buffer += full_msg + "\n";

            break;
        }
        case core::LogLevel::Debug:
        {
            constexpr std::string_view build_type = PROJECT_BUILD_TYPE;
            if (build_type != "Debug" && !core::args.verbose) return;

            std::cout << RESET << full_msg << RESET << "\n";
            break;
        }
        default: std::cout << RESET << full_msg << RESET << "\n"; break;
    }
}
std::string utils::Logger::timestamp(const std::string &format)
{
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);

    std::tm tm = *std::localtime(&t);

    char buf[32];

    const char *final_format = format.empty() ? DEFAULT_TIMESTAMP_FORMAT : format.c_str();

    std::strftime(buf, sizeof(buf), final_format, &tm);

    return buf;
}
std::string utils::Logger::level_to_str(const core::LogLevel level)
{
    switch (level)
    {
        case core::LogLevel::Info:    return "INFO";
        case core::LogLevel::Warning: return "WARNING";
        case core::LogLevel::Error:   return "ERROR";
        case core::LogLevel::Debug:   return "DEBUG";
        default:                      return "UNKNOWN";
    }
    return "UNKNOWN";
}
