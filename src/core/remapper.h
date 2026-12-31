#include "core/structs.h"
#include <libevdev/libevdev.h>
namespace core
{
    class Remapper
    {
        public:
            Remapper() = delete;

            static void setup_remapping(struct core::Device &dev);
            static void start_remapping(struct core::Device &dev);
            static void stop_remapping(struct core::Device &dev);

            static core::RecordResult read_input(const struct core::Device &dev);
            static std::string wheel_event_code_get_name(const struct input_event &ev);

        private:
            struct GrabGuard
            {
                    struct libevdev *dev;
                    ~GrabGuard()
                    {
                        libevdev_grab(dev, LIBEVDEV_UNGRAB);
                    };
            };

            struct ScheduledAction
            {
                    core::MacroAction action;
                    std::chrono::steady_clock::time_point due;
            };

            static constexpr int DEFAULT_RECORD_INPUT_TIMEOUT = 3;

            static void execute_macro_actions(const struct core::Macro &macro, const struct libevdev_uinput *uidev,
                                              std::deque<struct ScheduledAction> &queue);
            static bool get_remap_trigger(const struct input_event &ev, const struct core::Device &dev);
            static bool get_trigger(const struct input_event &ev);
            static unsigned int get_wheel_virtual_code(const struct input_event &ev);
    };
} // namespace core
