#include "ui/settings_window.h"
#include "core/config_loader.h"
#include "core/structs.h"
#include <functional>
#include <gtkmm.h>
ui::SettingsWindow::SettingsWindow()
{
    m_dialog = Gtk::manage(new Gtk::Dialog(std::string(PROJECT_GENERIC_NAME) + " Settings"));

    m_dialog->set_default_size(400, 300);
    m_dialog->add_button("Close", Gtk::ResponseType::CLOSE);
    m_dialog->add_button("Save", Gtk::ResponseType::APPLY);

    m_content_area = m_dialog->get_content_area();
    m_content_area->set_vexpand(true);
    m_content_area->set_spacing(5);
    m_content_area->set_margin(10);

    fill_settings();
}
void ui::SettingsWindow::fill_settings()
{
    const auto create_checkbox =
        [](Gtk::CheckButton *&check, const bool active, const std::string &label, Gtk::Box *&box)
    {
        check = Gtk::manage(new Gtk::CheckButton(label));
        check->set_active(active);
        box->append(*check);
    };

    const auto create_scale = [](Gtk::Scale *&scale, Gtk::Label *&label, const std::string &label_text,
                                 const double range_min, const double range_max, const int digits, const double step,
                                 const double page, const std::function<void()> value_changed, Gtk::Box *&box)
    {
        label = Gtk::manage(new Gtk::Label(label_text));

        scale = Gtk::manage(new Gtk::Scale());

        scale->set_range(range_min, range_max);
        scale->set_digits(digits);
        scale->set_increments(step, page);
        scale->signal_value_changed().connect(value_changed);

        box->append(*label);
        box->append(*scale);
    };

    create_checkbox(m_colored_output_checkbox, core::settings.colorful_output, "Log with colors", m_content_area);
    create_checkbox(m_create_pair_checkbox, core::settings.create_pair, "Create a pair if press/release doesn't it",
                    m_content_area);

    Gtk::Label *record_timeout_label;
    const std::string record_timeout_label_text = "How long an input recording can take: ";
    create_scale(
        m_record_timeout_scale, record_timeout_label,
        record_timeout_label_text + std::to_string(core::settings.record_timeout), 1, 15, 0, 1, 1,
        [this, record_timeout_label, record_timeout_label_text]()
        {
            record_timeout_label->set_label(record_timeout_label_text +
                                            std::to_string(m_record_timeout_scale->get_value()));
        },
        m_content_area);

    create_checkbox(m_block_original_input_checkbox, core::settings.block_original_input, "Block original input",
                    m_content_area);
}
void ui::SettingsWindow::open_settings_window(Gtk::Window &parent)
{
    m_dialog->set_transient_for(parent);

    m_dialog->show();

    m_dialog->signal_response().connect(
        [this](int id)
        {
            if (id == Gtk::ResponseType::APPLY) save();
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
    settings.create_pair = m_create_pair_checkbox->get_active();
    settings.record_timeout = m_record_timeout_scale->get_value();
    settings.block_original_input = m_block_original_input_checkbox->get_active();

    core::settings = settings;

    core::ConfigLoader::export_settings(settings);
}
