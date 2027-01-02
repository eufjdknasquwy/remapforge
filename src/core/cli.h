namespace core
{
    class CLI
    {
        public:
            CLI() = delete;

            static void run_interactive();

            static void list_devices();
            static void list_configs(const std::string &dev_name);
            static void apply_remaps(const std::string &dev_name, const std::string &config_name);
            static void stop_remapping(const std::string &dev_name, const std::string &config_name);

        private:
            static std::vector<std::string> split_args(const std::string &s);
    };
} // namespace core
