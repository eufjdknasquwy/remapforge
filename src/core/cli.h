namespace core
{
    class CLI
    {
        public:
            CLI() = delete;

            static void run_interactive();

            static void list_devices();
            static void list_configs();
            static void apply_remaps();
            static void stop_remapping();

        private:
            static std::vector<std::string> split_args(const std::string &s);
    };
} // namespace core
