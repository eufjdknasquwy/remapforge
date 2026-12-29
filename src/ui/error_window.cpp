#include "ui/error_window.h"
#include "core/constants.h"
#include <gtkmm/messagedialog.h>
ui::ErrorWindow::ErrorWindow(Gtk::Window *parent) : m_parent(parent)
{
    m_dialog = Gtk::AlertDialog::create();
}
void ui::ErrorWindow::show_window(const std::string &msg)
{
    m_dialog->set_message(core::PROJECT_GENERIC_NAME_STRING + ": Error occured");
    m_dialog->set_detail(msg);
    m_dialog->set_modal(true);

    m_dialog->show(*m_parent);
}
