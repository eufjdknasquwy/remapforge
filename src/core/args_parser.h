namespace core
{
    class ArgsParser
    {
        public:
            ArgsParser() = delete;

            static void parse(int argc, char *argv[]);

        private:
            static void print_help();
            static void print_help_msg(const int indent, std::string_view arg, std::string_view desc);
    };
} // namespace core
