namespace core
{
    class CLI
    {
        public:
            CLI() = delete;

            static void list_devices();
            static void list_configs();
            static void apply_remaps();
            static void stop_remaps();

        private:
    };
} // namespace core
