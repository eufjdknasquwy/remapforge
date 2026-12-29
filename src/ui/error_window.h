#pragma once
#include <gtkmm.h>
namespace ui
{
    class ErrorWindow
    {
        public:
            ErrorWindow(Gtk::Window *parent);

            void show_window(const std::string &msg);

        private:
            std::shared_ptr<Gtk::AlertDialog> m_dialog = nullptr;
            Gtk::Window *m_parent = nullptr;
    };
} // namespace ui
