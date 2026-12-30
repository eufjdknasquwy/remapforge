#include "core/structs.h"
#include <atomic>
#include <libevdev/libevdev.h>
namespace core
{
    class Remapper
    {
        public:
            Remapper() = delete;

            static void setup_remapping(core::Device &dev);
            static void start_remapping(core::Device &dev);
            static void stop_remapping(core::Device &dev);

            static core::RecordResult read_input(core::Device &dev);

            static inline bool get_remapping_on()
            {
                return s_remapping_on;
            };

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

            static std::atomic<bool> s_remapping_on; // toggles remapping

            static bool get_trigger(struct input_event &ev);
    };
} // namespace core
