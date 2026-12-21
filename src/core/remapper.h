#include "core/structs.h"
namespace core
{
    class Remapper
    {
        public:
            Remapper() = delete;

            static void setup_remapping(core::Device &dev);
            static void start_remapping(core::Device &dev);
            static void stop_remapping(core::Device &dev);

        private:
            static bool s_remapping_on; // toggles remapping
    };
} // namespace core
