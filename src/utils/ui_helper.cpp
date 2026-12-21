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
            if (auto *label = dynamic_cast<Gtk::Label *>(box->get_first_child()))
            {
                return label->get_text();
            }
            else return "";
        }
        else return "";
    }
    else return "";
}
