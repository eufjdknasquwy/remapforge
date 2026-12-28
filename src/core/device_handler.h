#include "core/structs.h"
#include <libevdev/libevdev.h>
namespace core
{
    class DeviceHandler
    {
        public:
            DeviceHandler() = delete;

            static void find_devices();
            static void create_virtual_dev(core::Device &remapping_device);
            static void delete_virtual_dev(core::Device &remapping_device);

        private:
            enum class TargetUInput
            {
                Keyboard,
                Mouse,
                Gamepad,
                KeyboardMouse,
                All,
                Unknown
            };

            static bool is_mouse(struct libevdev *d);
            static bool is_keyboard(struct libevdev *d);
            static bool is_gamepad(struct libevdev *d);

            static enum TargetUInput get_target(const std::string &target);

            static void enable_key(struct libevdev *dev, unsigned int code);
            static void enable_rel(struct libevdev *dev, unsigned int code);
            static void enable_abs(struct libevdev *dev, unsigned int code, const input_absinfo *abs_info);

            static void enable_keyboard(struct libevdev *dev);
            static void enable_mouse(struct libevdev *dev);
            static void enable_gamepad(struct libevdev *dev);

            static void enable_km(struct libevdev *dev);
            static void enable_all(struct libevdev *dev);
    };
} // namespace core
