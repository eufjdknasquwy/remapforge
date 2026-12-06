#include "core/structs.h"
namespace core
{
    class Remapper
    {
        public:
            Remapper() = delete;
            static void setup_remapping();
            static void remap(core::Device device_to_remap);

        private:
    };
} // namespace core
