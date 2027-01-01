namespace core
{
    class CLI
    {
        public:
            CLI() = delete;

            static void list_devices();
            static void list_configs(std::string &device);

        private:
    };
} // namespace core
