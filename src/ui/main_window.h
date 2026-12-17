#include "core/constants.h"
#include "core/structs.h"
#include <gtkmm.h>
namespace ui
{
    class MainWindow
    {
        public:
            MainWindow();
            ~MainWindow() = default;

            void hide();
            void show();

        private:
            static constexpr int DEFAULT_SPACING = 10;
            static constexpr int DEFAULT_MARGIN = 20;

            static constexpr int DEFAULT_DEVICE_BUTTON_ICONS_SIZE = 48;
            static constexpr int DEFAULT_DEVICE_BUTTON_WIDTH = 200;
            static constexpr int DEFAULT_DEVICE_BUTTON_HEIGHT = 120;

            static constexpr int DEFAULT_DEVICE_CONFIG_WIDTH = 150;
            static constexpr int DEFAULT_DEVICE_CONFIG_HEIGHT = 90;

            static constexpr int DEFAULT_DEVICE_CONFIG_ICONS_SIZE = 24;

            enum Pages
            {
                MAIN_MENU_PAGE = 0,
                DEVICE_CONFIGS_PAGE = 1,
                DEVICE_CONFIGURATION_PAGE = 2
            };

            const std::string window_title_text =
                core::PROJECT_GENERIC_NAME_STRING + " v" + core::PROJECT_VERSION_STRING;

            std::unique_ptr<Gtk::Window> m_window = nullptr;
            Gtk::HeaderBar *m_header_bar = nullptr;

            Gtk::Notebook *m_notebook = nullptr;

            Gtk::Box *m_main_menu_page = nullptr;
            Gtk::Box *m_device_configs_page = nullptr;
            Gtk::Box *m_device_configuration_page = nullptr;

            Gtk::Box *m_device_configuration_top_box = nullptr;    // contains ctrl buttons
            Gtk::Box *m_device_configuration_bottom_box = nullptr; // contains left box and right box
            Gtk::Box *m_device_configuration_left_box = nullptr;
            Gtk::Box *m_device_configuration_right_box = nullptr;

            std::vector<Gtk::Button *> m_device_buttons;

            core::Device m_current_dev;

            void create_main_menu();

            void fill_main_menu_page();
            void fill_device_configs_page();
            void fill_device_configuration_page();

            void fill_device_configuration_top_box();
            void fill_device_configuration_bottom_box();
            void fill_device_configuration_left_box();
            void fill_device_configuration_right_box();
    };
} // namespace ui
