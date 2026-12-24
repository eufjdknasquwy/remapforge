#include "core/structs.h"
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

        private:
            static constexpr int DEFAULT_RECORD_INPUT_TIMEOUT = 3;

            struct GrabGuard
            {
                    struct libevdev *dev;
                    ~GrabGuard()
                    {
                        libevdev_grab(dev, LIBEVDEV_UNGRAB);
                    };
            };

            static bool s_remapping_on; // toggles remapping

            static void parse_string_remaps(core::Device &dev);
    };
} // namespace core
