#include "ui/main_window.h"
#include "core/config_loader.h"
#include "core/structs.h"
#include "utils/ui_helper.h"
#include <gtkmm.h>
#include <gtkmm/enums.h>
void ui::MainWindow::hide()
{
    m_window->hide();
}
void ui::MainWindow::show()
{
    m_window->show();
}
ui::MainWindow::MainWindow()
{
    m_window = std::make_unique<Gtk::Window>();
    m_window->set_title(window_title_text);

    m_window->set_default_size(core::settings.window_width, core::settings.window_height);
    if (core::settings.window_maximized) m_window->maximize();

    m_window->signal_close_request().connect(
        []() -> bool
        {
            auto app = Gtk::Application::get_default();
            if (app) app->quit();
            return false;
        },
        false);

    m_notebook = Gtk::manage(new Gtk::Notebook());
    // m_notebook->signal_switch_page().connect([]() {});
    // m_notebook->set_show_tabs(false);
    m_window->set_child(*m_notebook);

    Gtk::Label *title = Gtk::manage(new Gtk::Label(window_title_text));
    m_header_bar = Gtk::manage(new Gtk::HeaderBar());
    m_header_bar->set_title_widget(*title);
    m_header_bar->set_show_title_buttons(true);
    m_window->set_titlebar(*m_header_bar);

    create_main_menu();
}
void ui::MainWindow::create_main_menu()
{
    const auto create_box = [this](Gtk::Box *&box, Gtk::Orientation orientation, const int spacing)
    { box = Gtk::manage(new Gtk::Box(orientation, spacing)); };

    constexpr auto horizontal = Gtk::Orientation::HORIZONTAL;
    constexpr auto vertical = Gtk::Orientation::VERTICAL;

    create_box(m_main_menu_page, horizontal, DEFAULT_SPACING);
    create_box(m_device_configs_page, horizontal, DEFAULT_SPACING);
    create_box(m_device_configuration_page, vertical, DEFAULT_SPACING);

    create_box(m_device_configuration_top_box, horizontal, DEFAULT_SPACING);
    create_box(m_device_configuration_bottom_box, horizontal, DEFAULT_SPACING);
    create_box(m_device_configuration_left_box, horizontal, DEFAULT_SPACING);
    create_box(m_device_configuration_right_box, horizontal, DEFAULT_SPACING);

    m_device_configuration_top_box->set_halign(Gtk::Align::CENTER);

    fill_main_menu_page();

    m_notebook->append_page(*m_main_menu_page, *Gtk::manage(new Gtk::Label("Main menu")));
    m_notebook->append_page(*m_device_configs_page, *Gtk::manage(new Gtk::Label("Available configurations")));
    m_notebook->append_page(*m_device_configuration_page, *Gtk::manage(new Gtk::Label("Configuration")));
}
void ui::MainWindow::fill_main_menu_page()
{
    for (const auto &dev : core::all_devices)
    {
        Gtk::Button *device_button = Gtk::manage(new Gtk::Button());

        Gtk::Box *button_box = Gtk::manage(new Gtk::Box(Gtk::Orientation::HORIZONTAL, DEFAULT_SPACING));
        button_box->set_margin(10);

        std::string icon_name = "input-mouse";
        if (dev.name.find("Keyboard") != std::string::npos)
        {
            icon_name = "input-keyboard";
        }

        Gtk::Image *icon = Gtk::manage(new Gtk::Image());
        icon->set_from_icon_name(icon_name);
        icon->set_pixel_size(DEFAULT_DEVICE_BUTTON_ICONS_SIZE);
        button_box->append(*icon);

        Gtk::Label *label = Gtk::manage(new Gtk::Label(dev.name));
        label->set_halign(Gtk::Align::START);
        button_box->append(*label);

        device_button->set_child(*button_box);

        device_button->set_size_request(DEFAULT_DEVICE_BUTTON_WIDTH, DEFAULT_DEVICE_BUTTON_HEIGHT);

        device_button->set_halign(Gtk::Align::START);
        device_button->set_hexpand(false);

        device_button->set_valign(Gtk::Align::START);
        device_button->set_vexpand(false);

        device_button->signal_clicked().connect(
            [this, dev]()
            {
                utils::UIHelper::clear_box(m_device_configs_page);

                m_current_dev = dev;

                fill_device_configs_page();

                m_notebook->set_current_page(DEVICE_CONFIGS_PAGE);
            });

        m_device_buttons.push_back(device_button);
        m_main_menu_page->append(*device_button);
    }
}
void ui::MainWindow::fill_device_configs_page()
{
    const std::vector<std::string> &configs = core::ConfigLoader::get_configs(m_current_dev.name);

    for (const std::string &config : configs)
    {
        Gtk::Button *config_button = Gtk::manage(new Gtk::Button(config));

        config_button->set_size_request(DEFAULT_DEVICE_CONFIG_WIDTH, DEFAULT_DEVICE_CONFIG_HEIGHT);

        config_button->set_halign(Gtk::Align::START);
        config_button->set_hexpand(false);

        config_button->set_valign(Gtk::Align::START);
        config_button->set_vexpand(false);

        config_button->signal_clicked().connect(
            [this]()
            {
                utils::UIHelper::clear_box(m_device_configuration_page);

                fill_device_configuration_page();

                m_notebook->set_current_page(DEVICE_CONFIGURATION_PAGE);
            });

        m_device_configs_page->append(*config_button);
    }
}
void ui::MainWindow::fill_device_configuration_page()
{
    fill_device_configuration_top_box();
    fill_device_configuration_bottom_box();

    m_device_configuration_page->append(*m_device_configuration_top_box);
    m_device_configuration_page->append(*m_device_configuration_bottom_box);
}
void ui::MainWindow::fill_device_configuration_top_box()
{
    constexpr Gtk::Align halign = Gtk::Align::CENTER;
    constexpr Gtk::Align valign = Gtk::Align::START;

    const auto create_button = [this, halign, valign](const std::string &label, const std::string &icon)
    {
        Gtk::Button *button = Gtk::manage(new Gtk::Button());

        Gtk::Box *button_box = Gtk::manage(new Gtk::Box(Gtk::Orientation::HORIZONTAL, DEFAULT_SPACING));

        Gtk::Image *button_icon = Gtk::manage(new Gtk::Image());
        button_icon->set_from_icon_name(icon);
        button_icon->set_pixel_size(DEFAULT_DEVICE_CONFIG_ICONS_SIZE);

        button_box->append(*button_icon);

        Gtk::Label *button_label = Gtk::manage(new Gtk::Label(label));
        button_label->set_halign(Gtk::Align::START);
        button_box->append(*button_label);

        button->set_child(*button_box);

        button->set_halign(halign);
        button->set_valign(valign);

        m_device_configuration_top_box->append(*button);
    };

    create_button("Apply", "media-playback-start");
    create_button("Stop", "media-playback-stop");
    create_button("Delete", "edit-delete");
}
void ui::MainWindow::fill_device_configuration_bottom_box()
{
    fill_device_configuration_left_box();
    fill_device_configuration_right_box();

    m_device_configuration_bottom_box->append(*m_device_configuration_left_box);
    m_device_configuration_bottom_box->append(*m_device_configuration_right_box);
}
void ui::MainWindow::fill_device_configuration_left_box()
{
    for (const auto &[from_key, to_key] : m_current_dev.remaps.remaps)
    {
        std::string from_key_name = libevdev_event_code_get_name(EV_KEY, from_key);
        std::string to_key_name = libevdev_event_code_get_name(EV_KEY, to_key);
        std::string button_label = from_key_name + " - " + to_key_name;

        Gtk::Button *button = Gtk::manage(new Gtk::Button(button_label));

        m_device_configuration_left_box->append(*button);
    }
}
void ui::MainWindow::fill_device_configuration_right_box()
{
}
