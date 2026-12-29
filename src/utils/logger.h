#include "core/enums.h"
#include "ui/error_window.h"
#include <glibmm.h>
#include <iostream>
#include <mutex>
#include <string>
namespace utils
{
    class Logger
    {
        public:
            Logger() = delete;

            static void init(std::shared_ptr<ui::ErrorWindow> err_dialog);

            static void log(core::LogLevel level, const std::string &msg);

            static inline void flush_buffer()
            {
                std::cout.flush();
            }
            static inline void flush_err_buffer()
            {
                std::string msg;
                std::shared_ptr<ui::ErrorWindow> dlg;
                {
                    std::lock_guard<std::mutex> lock(s_log_mutex);
                    msg = std::move(s_err_buffer);
                    s_err_buffer.clear();
                    dlg = s_err_dialog;
                }

                if (msg.empty() || !dlg) return;

                std::cerr << "[flush] scheduling show_window, msg_len=" << msg.size() << "\n";

                Glib::MainContext::get_default()->invoke(
                    [dlg, msg]() -> bool
                    {
                        std::cerr << "[invoke callback] running, thread=main\n";
                        dlg->show_window(msg);
                        return false;
                    },
                    Glib::PRIORITY_DEFAULT);
            }

        private:
            static constexpr const char *DEFAULT_TIMESTAMP_FORMAT = "%Y-%m-%d %H:%M:%S";

            static constexpr const char *GREEN = "\033[32m";
            static constexpr const char *YELLOW = "\033[33m";
            static constexpr const char *RED = "\033[91m";
            static constexpr const char *RESET = "\033[0m";

            static std::shared_ptr<ui::ErrorWindow> s_err_dialog;
            static std::mutex s_log_mutex;
            static std::string s_err_buffer;

            static std::string timestamp(const std::string &format);
            static std::string level_to_str(const core::LogLevel level);
    };
} // namespace utils
