#include "core/enums.h"
#include <iostream>
#include <mutex>
#include <string>
namespace utils
{
    class Logger
    {
        public:
            Logger() = delete;

            static void log(core::LogLevel level, const std::string &msg);
            static inline void flush_buffer()
            {
                std::cout.flush();
            }
            static inline void flush_err_buffer()
            {
                std::cerr.flush();
                s_err_buffer.clear();
            }

        private:
            static constexpr const char *DEFAULT_TIMESTAMP_FORMAT = "%Y-%m-%d %H:%M:%S";

            static constexpr const char *GREEN = "\033[32m";
            static constexpr const char *YELLOW = "\033[33m";
            static constexpr const char *RED = "\033[91m";
            static constexpr const char *RESET = "\033[0m";

            static std::mutex s_log_mutex;
            static std::string s_err_buffer;

            static std::string timestamp(const std::string &format);
            static std::string level_to_str(const core::LogLevel level);
    };
} // namespace utils
