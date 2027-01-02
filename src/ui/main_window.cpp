#include "ui/main_window.h"
#include "core/config_loader.h"
#include "core/constants.h"
#include "core/enums.h"
#include "core/remapper.h"
#include "core/structs.h"
#include "utils/logger.h"
#include "utils/ui_helper.h"
#include <exception>
#include <functional>
#include <gtkmm.h>
#include <stdexcept>
#include <thread>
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
    m_window->set_title(m_window_title);

    m_window->signal_close_request().connect(
        []() -> bool
        {
            auto app = Gtk::Application::get_default();
            if (app) app->quit();
            return false;
        },
        false);

    m_notebook = Gtk::manage(new Gtk::Notebook());
    m_window->set_child(*m_notebook);

    m_err_dialog = std::make_shared<ui::ErrorWindow>(m_window.get());
    utils::Logger::init(m_err_dialog);

    Gtk::Label *title = Gtk::manage(new Gtk::Label(m_window_title));
    m_header_bar = Gtk::manage(new Gtk::HeaderBar());
    m_header_bar->set_title_widget(*title);
    m_header_bar->set_show_title_buttons(true);

    Gtk::Button *settings_button = Gtk::manage(new Gtk::Button());
    settings_button->set_icon_name("preferences-system-symbolic");
    settings_button->set_tooltip_text("Settings");
    settings_button->signal_clicked().connect(
        [this]()
        {
            if (!m_settings_window) m_settings_window = std::make_unique<ui::SettingsWindow>();
            m_settings_window->open_settings_window(*m_window);
        });

    m_header_bar->pack_end(*settings_button);

    m_window->set_titlebar(*m_header_bar);

    create_ui();
}
void ui::MainWindow::create_ui()
{
    constexpr Gtk::Orientation H = Gtk::Orientation::HORIZONTAL;
    constexpr Gtk::Orientation V = Gtk::Orientation::VERTICAL;

    utils::UIHelper::create_box(m_main_menu_page, H, DEFAULT_MARGIN, DEFAULT_SPACING);
    utils::UIHelper::create_box(m_device_configs_page, H, DEFAULT_MARGIN, DEFAULT_SPACING);
    utils::UIHelper::create_box(m_device_configuration_page, V, DEFAULT_DEVICE_CONFIGURATION_MARGIN, DEFAULT_SPACING);

    create_configuration_page_boxes();

    fill_main_menu_page();

    m_notebook->append_page(*m_main_menu_page, *Gtk::manage(new Gtk::Label(MAIN_MENU_NOTEBOOK_LABEL)));
    m_notebook->append_page(*m_device_configs_page, *Gtk::manage(new Gtk::Label(CONFIGURATIONS_NOTEBOOK_LABEL)));
    m_notebook->append_page(*m_device_configuration_page, *Gtk::manage(new Gtk::Label(CONFIGURATION_NOTEBOOK_LABEL)));
}
void ui::MainWindow::create_configuration_page_boxes()
{
    constexpr Gtk::Orientation H = Gtk::Orientation::HORIZONTAL;
    constexpr Gtk::Orientation V = Gtk::Orientation::VERTICAL;

    utils::UIHelper::create_box(dcpage.top_box, V, DEFAULT_DEVICE_CONFIGURATION_MARGIN, DEFAULT_SPACING,
                                [this]() { dcpage.top_box->set_halign(Gtk::Align::CENTER); });

    utils::UIHelper::create_box(dcpage.top_ctrl_button_box, H, DEFAULT_MARGIN, DEFAULT_SPACING, []() {});

    utils::UIHelper::create_box(dcpage.bottom_box, H, DEFAULT_DEVICE_CONFIGURATION_BOTTOM_BOXES_MARGIN, DEFAULT_SPACING,
                                [this]() { dcpage.bottom_box->set_homogeneous(true); });

    utils::UIHelper::create_box(dcpage.bottom_left_ctrl_buttons, H, DEFAULT_DEVICE_CONFIGURATION_BOTTOM_BOXES_MARGIN,
                                DEFAULT_SPACING,
                                [this]() { dcpage.bottom_left_ctrl_buttons->set_halign(Gtk::Align::CENTER); });

    utils::UIHelper::create_box(dcpage.bottom_left_box, V, DEFAULT_DEVICE_CONFIGURATION_BOTTOM_BOXES_MARGIN,
                                DEFAULT_SPACING, [this]() { dcpage.bottom_left_box->set_hexpand(true); });

    utils::UIHelper::create_box(dcpage.bottom_right_box, V, DEFAULT_DEVICE_CONFIGURATION_BOTTOM_BOXES_MARGIN,
                                DEFAULT_SPACING, [this]() { dcpage.bottom_right_box->set_hexpand(true); });
}
void ui::MainWindow::fill_main_menu_page()
{
    for (auto &dev : core::all_devices)
    {
        Gtk::Button *device_button = Gtk::manage(new Gtk::Button());

        Gtk::Box *button_box = Gtk::manage(new Gtk::Box(Gtk::Orientation::HORIZONTAL, DEFAULT_SPACING));

        std::string icon_name = "";

        if (dev.type == core::DeviceType::Mouse) icon_name = DEFAULT_MOUSE_ICON;
        else if (dev.type == core::DeviceType::Keyboard) icon_name = DEFAULT_KEYBOARD_ICON;
        else if (dev.type == core::DeviceType::Gamepad) icon_name = DEFAULT_GAMEPAD_ICON;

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
            [this, &dev]()
            {
                utils::UIHelper::clear_box(m_device_configs_page);
                create_configuration_page_boxes();

                m_current_dev = &dev;

                fill_device_configs_page();

                m_notebook->set_current_page(DEVICE_CONFIGS_PAGE);
            });

        m_main_menu_device_buttons.push_back(device_button);
        m_main_menu_page->append(*device_button);
    }
}
void ui::MainWindow::fill_device_configs_page()
{
    const std::vector<std::string> &configs = core::ConfigLoader::get_configs(m_current_dev->name);

    for (const std::string &config_name : configs)
    {
        Gtk::Button *config_button = utils::UIHelper::create_button_with_icon(
            config_name, DEFAULT_JSON_ICON, Gtk::Align::START, Gtk::Align::START, m_device_configs_page,
            [this, config_name]()
            {
                utils::UIHelper::clear_box(m_device_configuration_page);

                m_current_dev_config_name = config_name;
                m_current_dev->current_config_name = config_name;
                for (auto &config : m_current_dev->configs)
                {
                    if (config.config_name == config_name)
                    {
                        m_current_dev->current_config = &config;
                    }
                }

                fill_device_configuration_page();

                m_notebook->set_current_page(DEVICE_CONFIGURATION_PAGE);
            });

        auto *button_box = config_button->get_child();

        button_box->set_size_request(DEFAULT_DEVICE_CONFIG_WIDTH, DEFAULT_DEVICE_CONFIG_HEIGHT);

        for (auto *child : button_box->get_children())
        {
            if (auto *image = dynamic_cast<Gtk::Image *>(child))
            {
                image->set_pixel_size(DEFAULT_DEVICE_BUTTON_ICONS_SIZE);
            }
        }
    }
}
void ui::MainWindow::fill_device_configuration_page()
{
    fill_device_configuration_top_box();
    fill_device_configuration_bottom_box();

    m_device_configuration_page->append(*dcpage.top_box);
    m_device_configuration_page->append(*dcpage.bottom_box);
}
void ui::MainWindow::fill_device_configuration_top_box()
{
    constexpr Gtk::Align halign = Gtk::Align::CENTER;
    constexpr Gtk::Align valign = Gtk::Align::START;

    Gtk::Label *config_label = Gtk::manage(new Gtk::Label());
    const std::string config_label_text = "<b>" + m_current_dev->name + " / " + m_current_dev_config_name + "</b>";
    config_label->set_markup(config_label_text);
    config_label->set_halign(halign);
    config_label->set_valign(valign);

    dcpage.top_box->append(*config_label);

    dcpage.top_apply_button = utils::UIHelper::create_button_with_icon(
        DEFAULT_APPLY_REMAPS_LABEL, DEFAULT_APPLY_REMAPS_ICON, halign, valign, dcpage.top_ctrl_button_box,
        [this]()
        {
            dcpage.top_apply_button->set_sensitive(false);
            dcpage.top_stop_button->set_sensitive(true);

            m_current_dev->current_config_name = m_current_dev_config_name;
            for (auto &config : m_current_dev->configs)
            {
                if (config.config_name == m_current_dev->current_config_name)
                {
                    m_current_dev->current_config = &config;
                }
            }

            std::thread(
                [this]()
                {
                    try
                    {
                        core::Remapper::setup_remapping(*m_current_dev);
                    }
                    catch (const std::runtime_error &e)
                    {
                        utils::Logger::log(core::LogLevel::Error, "Error occured: ");
                        utils::Logger::log(core::LogLevel::Error, "Message: " + std::string(e.what()));

                        utils::Logger::flush_err_buffer();

                        dcpage.top_apply_button->set_sensitive(true);
                        dcpage.top_stop_button->set_sensitive(false);
                    }
                    catch (const std::exception &e)
                    {
                        utils::Logger::log(core::LogLevel::Error, "Unexpected error occured: ");
                        utils::Logger::log(core::LogLevel::Error, "Message: " + std::string(e.what()));

                        utils::Logger::flush_err_buffer();

                        dcpage.top_apply_button->set_sensitive(true);
                        dcpage.top_stop_button->set_sensitive(false);
                    }
                })
                .detach();
        });

    const bool sensitive = m_current_dev->remapping_on.get();

    dcpage.top_apply_button->set_sensitive(sensitive);

    dcpage.top_stop_button = utils::UIHelper::create_button_with_icon(
        DEFAULT_STOP_REMAPS_LABEL, DEFAULT_STOP_REMAPS_ICON, halign, valign, dcpage.top_ctrl_button_box,
        [this]()
        {
            core::Remapper::stop_remapping(*m_current_dev);

            dcpage.top_stop_button->set_sensitive(false);
            dcpage.top_apply_button->set_sensitive(true);
        });

    dcpage.top_stop_button->set_sensitive(!sensitive);

    dcpage.top_save_button = utils::UIHelper::create_button_with_icon(
        DEFAULT_SAVE_REMAPS_LABEL, DEFAULT_SAVE_REMAPS_ICON, halign, valign, dcpage.top_ctrl_button_box,
        [this]() { core::ConfigLoader::export_remaps(*m_current_dev, m_current_dev_config_name); });

    dcpage.top_box->append(*dcpage.top_ctrl_button_box);
}
void ui::MainWindow::fill_device_configuration_bottom_box()
{
    fill_device_configuration_bottom_right_box();
    fill_device_configuration_bottom_left_box();

    dcpage.bottom_box->append(*dcpage.bottom_left_box);
    dcpage.bottom_box->append(*dcpage.bottom_right_box);
}
void ui::MainWindow::fill_device_configuration_bottom_left_box()
{
    constexpr Gtk::Align halign = Gtk::Align::CENTER;
    constexpr Gtk::Align valign = Gtk::Align::START;

    dcpage.bottom_left_listbox = Gtk::manage(new Gtk::ListBox());
    dcpage.bottom_left_listbox->set_selection_mode(Gtk::SelectionMode::SINGLE);

    const auto create_listbox_row = [this](const std::string &label_text,
                                           struct core::Remap *remap = nullptr) -> Gtk::ListBoxRow *
    {
        Gtk::Label *label = Gtk::manage(new Gtk::Label(label_text));
        label->set_hexpand(true);

        Gtk::Entry *rename_entry = Gtk::manage(new Gtk::Entry());
        rename_entry->hide();
        rename_entry->set_halign(Gtk::Align::START);

        const auto finish_rename = [this, label, rename_entry, remap]()
        {
            const std::string new_name = rename_entry->get_text();

            if (!new_name.empty() && new_name != label->get_label())
            {
                label->set_label(new_name);

                if (remap)
                {
                    remap->remap_name = new_name;
                }
                else
                {
                    for (auto &remap : m_current_dev->current_config->remaps)
                    {
                        if (remap.remap_name == label->get_label())
                        {
                            remap.remap_name = new_name;
                            break;
                        }
                    }
                }

                if (dcpage.selected_remap_name == label->get_label())
                {
                    dcpage.selected_remap_name = new_name;
                }
            }

            label->show();
            rename_entry->hide();
            rename_entry->set_text("");
        };

        rename_entry->signal_activate().connect(finish_rename);

        Gtk::Button *rename_button = Gtk::manage(new Gtk::Button());
        rename_button->set_icon_name(DEFAULT_RENAME_REMAP_ICON);
        rename_button->set_halign(Gtk::Align::END);
        rename_button->signal_clicked().connect(
            [label, rename_entry]()
            {
                label->hide();

                rename_entry->set_text(label->get_text());
                rename_entry->show();
                rename_entry->grab_focus();
                rename_entry->select_region(0, -1);
            });

        Gtk::Box *box = Gtk::manage(new Gtk::Box(Gtk::Orientation::HORIZONTAL, DEFAULT_SPACING));
        box->set_margin(DEFAULT_DEVICE_CONFIGURATION_REMAPS_MARGIN);

        box->append(*rename_entry);
        box->append(*label);
        box->append(*rename_button);

        Gtk::ListBoxRow *row = Gtk::manage(new Gtk::ListBoxRow());
        row->set_child(*box);

        return row;
    };

    dcpage.bottom_left_listbox->signal_row_selected().connect(
        [this](Gtk::ListBoxRow *)
        {
            dcpage.selected_remap_name = utils::UIHelper::get_selected_remap_row_text(dcpage.bottom_left_listbox);

            for (const auto &remap : m_current_dev->current_config->remaps)
            {
                if (remap.remap_name == dcpage.selected_remap_name)
                {
                    dcpage.selected_remap_input->set_label(remap.input_string);
                    dcpage.bottom_right_textview_buffer->set_text(remap.output_string);
                    break;
                }
            }
        });

    Gtk::Label *input_label = Gtk::manage(new Gtk::Label());
    input_label->set_markup("<b>Input</b>");
    input_label->set_halign(halign);
    input_label->set_valign(valign);

    dcpage.bottom_left_box->append(*input_label);

    dcpage.selected_remap_input = Gtk::manage(new Gtk::Label());

    dcpage.bottom_left_add_button = utils::UIHelper::create_button_with_icon(
        DEFAULT_ADD_REMAP_LABEL, DEFAULT_ADD_REMAP_ICON, halign, valign, dcpage.bottom_left_ctrl_buttons,
        [this, create_listbox_row]()
        {
            struct core::Remap remap;

            remap.config_name = m_current_dev_config_name;
            remap.remap_name = "Empty remap";

            m_current_dev->current_config->remaps.push_back(remap);

            struct core::Remap *remap_ptr = &m_current_dev->current_config->remaps.back();

            Gtk::ListBoxRow *row = create_listbox_row(remap.remap_name, remap_ptr);
            dcpage.bottom_left_listbox->append(*row);

            dcpage.bottom_left_listbox->select_row(*row);
        });

    dcpage.bottom_left_delete_button = utils::UIHelper::create_button_with_icon(
        DEFAULT_DELETE_REMAP_LABEL, DEFAULT_DELETE_REMAP_ICON, halign, valign, dcpage.bottom_left_ctrl_buttons,
        [this]()
        {
            dcpage.selected_remap_name = utils::UIHelper::get_selected_remap_row_text(dcpage.bottom_left_listbox);
            if (dcpage.selected_remap_name.empty()) return;

            auto &remaps = m_current_dev->current_config->remaps;
            auto it = std::find_if(remaps.begin(), remaps.end(), [this](const core::Remap &remap)
                                   { return remap.remap_name == dcpage.selected_remap_name; });

            if (it != remaps.end())
            {
                remaps.erase(it);
            }

            if (auto *row = dcpage.bottom_left_listbox->get_selected_row())
            {
                dcpage.bottom_left_listbox->remove(*row);
            }

            dcpage.selected_remap_input->set_label("");
            dcpage.bottom_right_textview_buffer->set_text("");
        });

    dcpage.bottom_left_record_button = utils::UIHelper::create_button_with_icon(
        DEFAULT_RECORD_INPUT_LABEL, DEFAULT_RECORD_INPUT_ICON, halign, valign, dcpage.bottom_left_ctrl_buttons,
        [this]()
        {
            dcpage.bottom_left_record_button->set_sensitive(false);

            dcpage.selected_remap_name = utils::UIHelper::get_selected_remap_row_text(dcpage.bottom_left_listbox);

            dcpage.selected_remap_input->set_label("Started recording input: press something");

            std::thread(
                [this]()
                {
                    struct core::RecordResult result = core::Remapper::read_input(*m_current_dev);

                    Glib::signal_idle().connect_once(
                        [this, &result]()
                        {
                            if (!result.done)
                            {
                                dcpage.selected_remap_input->set_label("Recording timeout");
                            }
                            else
                            {
                                std::string name = "";

                                if ((name = core::Remapper::wheel_event_code_get_name(result.ev)).empty())
                                {
                                    name = libevdev_event_code_get_name(result.ev.type, result.ev.code);
                                }

                                const std::string input_name = !name.empty() ? name : "Unknown key";

                                for (auto &config : m_current_dev->configs)
                                {
                                    for (auto &remap : config.remaps)
                                    {
                                        if (remap.remap_name == dcpage.selected_remap_name)
                                        {
                                            remap.input_string = input_name;
                                            dcpage.selected_remap_input->set_label(input_name);
                                            break;
                                        }
                                    }
                                }
                            }
                            dcpage.bottom_left_record_button->set_sensitive(true);
                        });
                })
                .detach();
        });

    dcpage.bottom_left_scroll = Gtk::manage(new Gtk::ScrolledWindow());
    dcpage.bottom_left_scroll->set_policy(Gtk::PolicyType::NEVER, Gtk::PolicyType::AUTOMATIC);
    dcpage.bottom_left_scroll->set_vexpand(true);

    dcpage.bottom_left_scroll->set_child(*dcpage.bottom_left_listbox);

    for (auto &remap : m_current_dev->current_config->remaps)
    {
        struct core::Remap *remap_ptr = &remap;

        Gtk::ListBoxRow *row = create_listbox_row(remap.remap_name, remap_ptr);

        dcpage.bottom_left_listbox->append(*row);
    }

    if (auto *first_row = dcpage.bottom_left_listbox->get_row_at_index(0))
    {
        dcpage.bottom_left_listbox->select_row(*first_row);
    }

    dcpage.bottom_left_box->append(*dcpage.selected_remap_input);

    dcpage.bottom_left_box->append(*dcpage.bottom_left_ctrl_buttons);

    dcpage.bottom_left_box->append(*dcpage.bottom_left_scroll);
}
void ui::MainWindow::fill_device_configuration_bottom_right_box()
{
    constexpr Gtk::Align halign = Gtk::Align::CENTER;
    constexpr Gtk::Align valign = Gtk::Align::START;

    Gtk::Label *output_label = Gtk::manage(new Gtk::Label());
    output_label->set_markup("<b>Output</b>");
    output_label->set_halign(halign);
    output_label->set_valign(valign);

    dcpage.bottom_right_box->append(*output_label);

    const auto create_dropdown = [](Gtk::DropDown *&dropdown, std::shared_ptr<Gtk::StringList> &model,
                                    const std::vector<std::string> &model_elements, std::function<void()> on_selected)
    {
        model = Gtk::StringList::create();

        for (const auto &element : model_elements)
        {
            model->append(element);
        }

        dropdown = Gtk::manage(new Gtk::DropDown());

        dropdown->set_model(model);

        dropdown->property_selected().signal_changed().connect(on_selected);
    };

    std::vector<std::string> simulation_modes;
    for (const std::string_view mode : core::ALL_SIMULATION_MODES)
    {
        simulation_modes.push_back(std::string(mode));
    }

    create_dropdown(dcpage.bottom_right_sim_modes_dropdown, dcpage.bottom_right_sim_modes_dropdown_model,
                    simulation_modes,
                    [this]()
                    {
                        guint idx = dcpage.bottom_right_sim_modes_dropdown->get_selected();

                        if (idx == GTK_INVALID_LIST_POSITION) return;

                        std::string chosen_simulation_mode_string =
                            std::dynamic_pointer_cast<Gtk::StringList>(dcpage.bottom_right_sim_modes_dropdown_model)
                                ->get_string(idx);

                        enum core::SimulationMode chosen_simulation_mode =
                            core::string_sim_mode_to_enum(chosen_simulation_mode_string);

                        m_current_dev->current_config->simulation_mode_string = chosen_simulation_mode_string;
                        m_current_dev->current_config->simulation_mode = chosen_simulation_mode;
                    });

    for (guint i = 0; i < dcpage.bottom_right_sim_modes_dropdown_model->get_n_items();
         ++i) // select current simulation mode at the start
    {
        if (std::string(dcpage.bottom_right_sim_modes_dropdown_model->get_string(i)) ==
            m_current_dev->current_config->simulation_mode_string)
        {
            dcpage.bottom_right_sim_modes_dropdown->set_selected(i);
            break;
        }
    }

    dcpage.bottom_right_box->append(*dcpage.bottom_right_sim_modes_dropdown);

    std::vector<std::string> target_modes;
    for (const std::string_view mode : core::ALL_TARGET_UINPUT_MODES)
    {
        target_modes.push_back(std::string(mode));
    }

    create_dropdown(
        dcpage.bottom_right_target_dropdown, dcpage.bottom_right_target_dropdown_model, target_modes,
        [this]()
        {
            guint idx = dcpage.bottom_right_target_dropdown->get_selected();

            if (idx == GTK_INVALID_LIST_POSITION) return;

            std::string chosen_target_uinput_string =
                std::dynamic_pointer_cast<Gtk::StringList>(dcpage.bottom_right_target_dropdown_model)->get_string(idx);

            enum core::TargetUInput chosen_target_uinput = core::string_target_to_enum(chosen_target_uinput_string);

            m_current_dev->current_config->target_uinput_string = chosen_target_uinput_string;
            m_current_dev->current_config->target_uinput = chosen_target_uinput;
        });

    for (guint i = 0; i < dcpage.bottom_right_target_dropdown_model->get_n_items();
         ++i) // select current target at the start
    {
        if (std::string(dcpage.bottom_right_target_dropdown_model->get_string(i)) ==
            m_current_dev->current_config->target_uinput_string)
        {
            dcpage.bottom_right_target_dropdown->set_selected(i);
            break;
        }
    }

    dcpage.bottom_right_box->append(*dcpage.bottom_right_target_dropdown);

    dcpage.bottom_right_repeat_interval_label = Gtk::manage(new Gtk::Label());
    dcpage.bottom_right_repeat_interval_label->set_label(
        std::to_string(m_current_dev->current_config->repeat_interval));

    dcpage.bottom_right_box->append(*dcpage.bottom_right_repeat_interval_label);

    dcpage.bottom_right_repeat_interval_scale = Gtk::manage(new Gtk::Scale(Gtk::Orientation::HORIZONTAL));
    dcpage.bottom_right_repeat_interval_scale->set_range(1, 5000);
    dcpage.bottom_right_repeat_interval_scale->set_digits(0);
    dcpage.bottom_right_repeat_interval_scale->set_increments(1, 1);
    dcpage.bottom_right_repeat_interval_scale->signal_value_changed().connect(
        [this]()
        {
            int interval = dcpage.bottom_right_repeat_interval_scale->get_value();
            dcpage.bottom_right_repeat_interval_label->set_label(std::to_string(interval));
            m_current_dev->current_config->repeat_interval = interval;
        });
    dcpage.bottom_right_repeat_interval_scale->set_value(m_current_dev->current_config->repeat_interval);

    dcpage.bottom_right_box->append(*dcpage.bottom_right_repeat_interval_scale);

    dcpage.bottom_right_textview = Gtk::manage(new Gtk::TextView());
    dcpage.bottom_right_textview_buffer = dcpage.bottom_right_textview->get_buffer();
    dcpage.bottom_right_textview->set_wrap_mode(Gtk::WrapMode::WORD);

    dcpage.bottom_right_textview_buffer->signal_changed().connect(
        [this]()
        {
            dcpage.selected_remap_name = utils::UIHelper::get_selected_remap_row_text(dcpage.bottom_left_listbox);

            for (auto &config : m_current_dev->configs)
            {
                for (auto &remap : config.remaps)
                {
                    if (remap.remap_name == dcpage.selected_remap_name)
                    {
                        remap.output_string = dcpage.bottom_right_textview_buffer->get_text();
                    }
                }
            }
        });

    dcpage.bottom_right_scroll = Gtk::manage(new Gtk::ScrolledWindow());
    dcpage.bottom_right_scroll->set_policy(Gtk::PolicyType::NEVER, Gtk::PolicyType::AUTOMATIC);
    dcpage.bottom_right_scroll->set_vexpand(true);

    dcpage.bottom_right_scroll->set_child(*dcpage.bottom_right_textview);

    dcpage.bottom_right_box->append(*dcpage.bottom_right_scroll);
}
