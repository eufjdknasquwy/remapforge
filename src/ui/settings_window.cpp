#include "ui/settings_window.h"
#include "core/structs.h"
#include <gtkmm.h>
ui::SettingsWindow::SettingsWindow()
{
    m_dialog = Gtk::manage(new Gtk::Dialog(std::string(PROJECT_GENERIC_NAME) + " Settings"));

    m_dialog->set_default_size(400, 300);
    m_dialog->add_button("Cancel", Gtk::ResponseType::CANCEL);
    m_dialog->add_button("Save", Gtk::ResponseType::OK);

    m_content_area = m_dialog->get_content_area();
    m_content_area->set_vexpand(true);
    m_content_area->set_spacing(5);
    m_content_area->set_margin(10);

    fill_settings();
}
void ui::SettingsWindow::fill_settings()
{
    m_colored_output_checkbox = Gtk::manage(new Gtk::CheckButton("Log with colors"));
    m_colored_output_checkbox->set_active(core::settings.colorful_output);
    m_content_area->append(*m_colored_output_checkbox);
}
void ui::SettingsWindow::open_settings_window(Gtk::Window &parent)
{
    m_dialog->set_transient_for(parent);

    m_dialog->show();

    m_dialog->signal_response().connect(
        [this](int id)
        {
            if (id == Gtk::ResponseType::OK) save();
            else close_settings_window();
        });
}
void ui::SettingsWindow::close_settings_window()
{
    m_dialog->hide();
}
void ui::SettingsWindow::save()
{
    struct core::Settings settings;

    settings.colorful_output = m_colored_output_checkbox->get_active();

    core::settings = settings;
    // core::ConfigLoader::save_settings(settings);
}
