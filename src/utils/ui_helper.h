namespace utils
{
    class UIHelper
    {
        public:
            UIHelper() = delete;
            static void clear_box(Gtk::Box *box);
            static std::string get_selected_remap_row_text(Gtk::ListBox *&listbox);

            static void create_box(Gtk::Box *&box, Gtk::Orientation orientation, const int margin, const int spacing,
                                   std::function<void()> post_creation_function = {});
            static Gtk::Button *create_button_with_icon(const std::string &label, const std::string &icon,
                                                        const Gtk::Align halign, const Gtk::Align valign,
                                                        Gtk::Box *&box_to_append, std::function<void()> on_click_cb);

        private:
    };
} // namespace utils
