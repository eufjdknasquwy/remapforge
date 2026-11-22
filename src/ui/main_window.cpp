#include "ui/main_window.h"
ui::MainWindow::MainWindow()
{
    m_window = std::make_unique<Gtk::Window>();
    m_window->set_title(window_title_text);
    // m_window->set_size_request(core::MIN_WIN_WIDTH, core::MIN_WIN_HEIGHT);
    // m_window->set_default_size(core::DEFAULT_WIN_WIDTH, core::DEFAULT_WIN_HEIGHT);
    m_window->maximize();

    Gtk::Label *title = Gtk::manage(new Gtk::Label(window_title_text));
    m_header_bar = Gtk::manage(new Gtk::HeaderBar());
    m_header_bar->set_title_widget(*title);
    m_header_bar->set_show_title_buttons(true);
}
void ui::MainWindow::create_main_menu()
{
}
void ui::MainWindow::hide()
{
    m_window->hide();
}
void ui::MainWindow::show()
{
    m_window->show();
}
