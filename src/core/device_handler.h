#include "core/structs.h"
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
    };
} // namespace core
