#include "core/args_parser.h"
#include "core/device_handler.h"
#include "core/remapper.h"
#include "ui/main_window.h"
int main(int argc, char *argv[])
{
    core::ArgsParser::parse();

    ui::MainWindow main_window;

    core::DeviceHandler::find_devices();
    core::Remapper::setup_remapping();

    return 0;
}
