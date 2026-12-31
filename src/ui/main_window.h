#include "core/constants.h"
#include "core/structs.h"
#include "ui/error_window.h"
#include "ui/settings_window.h"
#include <functional>
#include <gtkmm.h>
#include <memory>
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
            static constexpr int DEFAULT_DEVICE_CONFIGURATION_MARGIN = 10;
            static constexpr int DEFAULT_DEVICE_CONFIGURATION_BOTTOM_BOXES_MARGIN = 0;
            static constexpr int DEFAULT_DEVICE_CONFIGURATION_REMAPS_MARGIN = 5;

            static constexpr int DEFAULT_DEVICE_BUTTON_ICONS_SIZE = 48;
            static constexpr int DEFAULT_DEVICE_BUTTON_WIDTH = 150;
            static constexpr int DEFAULT_DEVICE_BUTTON_HEIGHT = 80;

            static constexpr int DEFAULT_DEVICE_CONFIG_WIDTH = 150;
            static constexpr int DEFAULT_DEVICE_CONFIG_HEIGHT = 80;

            static constexpr int DEFAULT_DEVICE_CONFIG_ICONS_SIZE = 24;

            static constexpr const char *MAIN_MENU_NOTEBOOK_LABEL = "Main menu";
            static constexpr const char *CONFIGURATIONS_NOTEBOOK_LABEL = "Available configurations";
            static constexpr const char *CONFIGURATION_NOTEBOOK_LABEL = "Configuration";

            static constexpr const char *DEFAULT_JSON_ICON = "application-json";

            static constexpr const char *DEFAULT_MOUSE_ICON = "input-mouse";
            static constexpr const char *DEFAULT_KEYBOARD_ICON = "input-keyboard";
            static constexpr const char *DEFAULT_GAMEPAD_ICON = "input-gaming";

            static constexpr const char *DEFAULT_APPLY_REMAPS_LABEL = "Apply";
            static constexpr const char *DEFAULT_STOP_REMAPS_LABEL = "Stop";
            static constexpr const char *DEFAULT_SAVE_REMAPS_LABEL = "Save";

            static constexpr const char *DEFAULT_APPLY_REMAPS_ICON = "media-playback-start";
            static constexpr const char *DEFAULT_STOP_REMAPS_ICON = "media-playback-stop";
            static constexpr const char *DEFAULT_SAVE_REMAPS_ICON = "document-save";

            static constexpr const char *DEFAULT_ADD_REMAP_LABEL = "Add";
            static constexpr const char *DEFAULT_RECORD_INPUT_LABEL = "Record";

            static constexpr const char *DEFAULT_ADD_REMAP_ICON = "list-add";
            static constexpr const char *DEFAULT_RECORD_INPUT_ICON = "media-record";

            enum Pages
            {
                MAIN_MENU_PAGE = 0,
                DEVICE_CONFIGS_PAGE = 1,
                DEVICE_CONFIGURATION_PAGE = 2
            };

            struct MainPage
            {
            };

            struct DeviceConfigsPage
            {
            };

            struct DeviceConfigurationPage
            {
                    Gtk::Box *top_box = nullptr;             // contains top panel
                    Gtk::Box *top_ctrl_button_box = nullptr; // contains top panel control buttons

                    Gtk::Button *top_apply_button = nullptr; // apply remaps button
                    Gtk::Button *top_stop_button = nullptr;  // stop remapping button
                    Gtk::Button *top_save_button = nullptr;  // save remaps

                    Gtk::Box *bottom_box = nullptr; // contains left bottom panel and right bottom panel
                    Gtk::Box *bottom_left_ctrl_buttons =
                        nullptr;                          // a box that contains bottom left panel control buttons
                    Gtk::Box *bottom_left_box = nullptr;  // left bottom box with remaps
                    Gtk::Box *bottom_right_box = nullptr; // right bottom box with remaps configurations

                    Gtk::Button *bottom_left_add_button = nullptr;    // add a remap
                    Gtk::Button *bottom_left_record_button = nullptr; // record an input for remap

                    Gtk::ListBox *bottom_left_listbox = nullptr;       // contains each remap listboxrow
                    Gtk::ScrolledWindow *bottom_left_scroll = nullptr; // scroll bar for remap listbox

                    Gtk::Label *selected_remap_input = nullptr; // shows selected remap name
                    std::string selected_remap_name = "";

                    Gtk::DropDown *bottom_right_sim_modes_dropdown = nullptr;
                    std::shared_ptr<Gtk::StringList> bottom_right_sim_modes_dropdown_model = nullptr;

                    Gtk::DropDown *bottom_right_target_dropdown = nullptr; // dropdown for target_uinput selection
                    std::shared_ptr<Gtk::StringList> bottom_right_target_dropdown_model =
                        nullptr; // dropdown list. contains all target_uinput types

                    Gtk::Label *bottom_right_repeat_interval_label = nullptr; // label that shows current scale value
                    Gtk::Scale *bottom_right_repeat_interval_scale = nullptr; // scale for editing repeat interval

                    Gtk::TextView *bottom_right_textview = nullptr; // a multiline remap editor
                    std::shared_ptr<Gtk::TextBuffer> bottom_right_textview_buffer =
                        nullptr;                                        // a text that is displayed in textview
                    Gtk::ScrolledWindow *bottom_right_scroll = nullptr; // scroll bar for textview
            };
            DeviceConfigurationPage dev_conf_page;
            DeviceConfigurationPage &dcpage = dev_conf_page; // short alias for dev_conf_page

            const std::string m_window_title = core::PROJECT_GENERIC_NAME_STRING + " v" + core::PROJECT_VERSION_STRING;

            std::unique_ptr<Gtk::Window> m_window = nullptr;
            std::shared_ptr<ui::ErrorWindow> m_err_dialog = nullptr;
            std::unique_ptr<ui::SettingsWindow> m_settings_window = nullptr;
            Gtk::HeaderBar *m_header_bar = nullptr;

            Gtk::Notebook *m_notebook = nullptr; // stores pages

            Gtk::Box *m_main_menu_page = nullptr;
            Gtk::Box *m_device_configs_page = nullptr;
            Gtk::Box *m_device_configuration_page = nullptr;

            std::vector<Gtk::Button *> m_main_menu_device_buttons; // main menu device buttons

            struct core::Device *m_current_dev =
                nullptr;                                // current device to get info from (like device name or remaps)
            std::string m_current_dev_config_name = ""; // current selected device config

            void create_box(Gtk::Box *&box, Gtk::Orientation orientation, const int margin, const int spacing,
                            std::function<void()> post_creation_function = {});
            void create_ui();

            void fill_main_menu_page();
            void fill_device_configs_page();
            void fill_device_configuration_page();

            void create_configuration_page_boxes();

            void fill_device_configuration_top_box();
            void fill_device_configuration_bottom_box();
            void fill_device_configuration_bottom_left_box();
            void fill_device_configuration_bottom_right_box();

            Gtk::Button *create_button_with_icon(const std::string &label, const std::string &icon,
                                                 const Gtk::Align halign, const Gtk::Align valign,
                                                 Gtk::Box *&box_to_append, std::function<void()> on_click_cb);
    };
} // namespace ui
