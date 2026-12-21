namespace utils
{
    class UIHelper
    {
        public:
            UIHelper() = delete;
            static void clear_box(Gtk::Box *box);
            static std::string get_selected_remap_row_text(Gtk::ListBox *&listbox);

        private:
    };
} // namespace utils
