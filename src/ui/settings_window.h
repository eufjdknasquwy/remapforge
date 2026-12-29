#include "core/config_loader.h"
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

            void fill_settings();
            void save();
    };
} // namespace ui
