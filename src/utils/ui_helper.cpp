#include "utils/ui_helper.h"
void utils::UIHelper::clear_box(Gtk::Box *box)
{
    const auto children = box->get_children();
    for (const auto &child : children)
    {
        box->remove(*child);
    }
}
std::string utils::UIHelper::get_selected_remap_row_text(Gtk::ListBox *&listbox)
{
    if (auto *row = listbox->get_selected_row())
    {
        if (auto *box = dynamic_cast<Gtk::Box *>(row->get_child()))
        {
            for (auto *widget : box->get_children())
            {
                if (auto *label = dynamic_cast<Gtk::Label *>(widget))
                {
                    return label->get_text();
                }
            }
            return "";
        }
        else return "";
    }
    else return "";
}
void utils::UIHelper::create_box(Gtk::Box *&box, Gtk::Orientation orientation, const int margin, const int spacing,
                                 std::function<void()> post_creation_function)
{
    box = Gtk::manage(new Gtk::Box(orientation, spacing));
    box->set_margin(margin);
    if (post_creation_function) post_creation_function();
}
Gtk::Button *utils::UIHelper::create_button_with_icon(const std::string &label, const std::string &icon,
                                                      const Gtk::Align halign, const Gtk::Align valign,
                                                      Gtk::Box *&box_to_append, std::function<void()> on_click_cb)
{
    Gtk::Button *button = Gtk::manage(new Gtk::Button());

    Gtk::Box *button_box = Gtk::manage(new Gtk::Box(Gtk::Orientation::HORIZONTAL, 10));

    Gtk::Image *button_icon = Gtk::manage(new Gtk::Image());
    button_icon->set_from_icon_name(icon);
    button_icon->set_pixel_size(24);

    button_box->append(*button_icon);

    Gtk::Label *button_label = Gtk::manage(new Gtk::Label(label));
    button_label->set_halign(Gtk::Align::START);
    button_box->append(*button_label);

    button->set_child(*button_box);

    button->set_halign(halign);
    button->set_valign(valign);

    button->signal_clicked().connect(on_click_cb);

    box_to_append->append(*button);

    return button;
}
