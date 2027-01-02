namespace ui
{
    class SettingsWindow
    {
        public:
            SettingsWindow();

            void open_settings_window(Gtk::Window &parent);
            void close_settings_window();

        private:
            Gtk::Dialog *m_dialog = nullptr;
            Gtk::Box *m_content_area = nullptr;

            Gtk::CheckButton *m_colored_output_checkbox = nullptr;
            Gtk::CheckButton *m_create_pair_checkbox = nullptr;
            Gtk::Scale *m_record_timeout_scale = nullptr;
            Gtk::CheckButton *m_block_original_input_checkbox = nullptr;

            void fill_settings();
            void save();
    };
} // namespace ui
