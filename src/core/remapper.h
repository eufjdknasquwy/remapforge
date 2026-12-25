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
            struct GrabGuard
            {
                    struct libevdev *dev;
                    ~GrabGuard()
                    {
                        libevdev_grab(dev, LIBEVDEV_UNGRAB);
                    };
            };

            static constexpr int DEFAULT_RECORD_INPUT_TIMEOUT = 3;

            static bool s_remapping_on; // toggles remapping
    };
} // namespace core
