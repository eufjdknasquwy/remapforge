#include "utils/ui_helper.h"
void utils::UIHelper::clear_box(Gtk::Box *box)
{
    const auto children = box->get_children();
    for (const auto &child : children)
    {
        box->remove(*child);
    }
}
