#include "core/args_parser.h"
#include "core/config_loader.h"
#include "core/constants.h"
#include "core/device_handler.h"
#include "core/remapper.h"
#include "ui/main_window.h"
int main(int argc, char *argv[])
{
    core::ArgsParser::parse(argc, argv);

    auto app = Gtk::Application::create("org.example." + core::PROJECT_NAME_STRING);

    core::ConfigLoader::load_settings();
    core::DeviceHandler::find_devices();
    core::ConfigLoader::load_remaps();

    ui::MainWindow main_window;
    if (!core::args.tray) main_window.show();

    app->hold();
    return app->run();
}
