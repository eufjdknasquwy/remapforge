#include "core/remapper.h"
#include "core/config_loader.h"
#include "core/device_handler.h"
#include "core/structs.h"
#include <fcntl.h>
#include <iostream>
#include <libevdev-1.0/libevdev/libevdev.h>
#include <libevdev/libevdev-uinput.h>
#include <libudev.h>
#include <unistd.h>
bool core::Remapper::s_remapping_on{false};
void core::Remapper::setup_remapping(core::Device &dev)
{
    core::DeviceHandler::create_virtual_dev(dev);
    s_remapping_on = true;
    // TODO: transform string output into evdev input codes
}
void core::Remapper::start_remapping(core::Device &dev)
{
    libevdev_grab(dev.dev, LIBEVDEV_GRAB);
    std::cout << "Grabbed device " << dev.name << "\n";

    struct input_event ev;
    while (s_remapping_on)
    {
        libevdev_next_event(dev.dev, LIBEVDEV_READ_FLAG_NORMAL, &ev);

        if (ev.type == EV_KEY)
        {
            std::cout << "Key " << libevdev_event_code_get_name(EV_KEY, ev.code) << " value: " << ev.value << "\n";
        }

        if (dev.all_remaps.all_input_codes.contains(ev.code))
        {
            const int remapped_key = dev.all_remaps.all_remap_codes[ev.code];
            ev.code = remapped_key;
        }

        libevdev_uinput_write_event(dev.virtual_device->uidev, ev.type, ev.code, ev.value);
    }

    libevdev_grab(dev.dev, LIBEVDEV_UNGRAB);
    std::cout << "Ungrabbed device " << dev.name << "\n";
}
void core::Remapper::stop_remapping(core::Device &dev)
{
    s_remapping_on = false;
}
