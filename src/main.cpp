#include "core/args_parser.h"
#include "core/device_handler.h"
#include "core/remapper.h"
int main(int argc, char *argv[])
{
    core::ArgsParser::parse();
    core::DeviceHandler::find_real_device();
    core::Remapper::setup_remapping();
    core::Remapper::remap();

    return 0;
}
