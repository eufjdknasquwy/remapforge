#include "core/constants.h"
#include <gtkmm.h>
namespace ui
{
    class MainWindow
    {
        public:
            MainWindow();
            void hide();
            void show();

        private:
            const std::string window_title_text = core::PROJECT_NAME_STRING + " v" + core::PROJECT_VERSION_STRING;

            std::unique_ptr<Gtk::Window> m_window = nullptr;
            Gtk::HeaderBar *m_header_bar = nullptr;

            void create_main_menu();
    };
} // namespace ui
