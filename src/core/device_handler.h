namespace core
{
    class DeviceHandler
    {
        public:
            DeviceHandler() = delete;
            static void find_real_device();
            static void create_virtual_dev();

        private:
    };
} // namespace core
