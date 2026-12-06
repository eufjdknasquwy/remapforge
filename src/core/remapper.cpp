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
void core::Remapper::setup_remapping()
{
    core::ConfigLoader::load_remaps();
}
void core::Remapper::remap(core::Device device_to_remap)
{
    libevdev_grab(device_to_remap.dev, LIBEVDEV_GRAB);
    std::cout << "Device " << device_to_remap.name << " is grabbed\n";

    struct input_event ev;
    while (true)
    {
        libevdev_next_event(device_to_remap.dev, LIBEVDEV_READ_FLAG_NORMAL, &ev);

        if (ev.type == EV_KEY)
        {
            std::cout << "Key " << libevdev_event_code_get_name(EV_KEY, ev.code) << " value: " << ev.value << "\n";
        }

        if (device_to_remap.remaps.from_keys.contains(ev.code))
        {
            const int remapped_key = device_to_remap.remaps.remaps[ev.code];
            ev.code = remapped_key;
        }

        libevdev_uinput_write_event(device_to_remap.virtual_device->uidev, ev.type, ev.code, ev.value);
    }
}
