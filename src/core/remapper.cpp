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
    core::DeviceHandler::create_virtual_dev();
    core::ConfigLoader::load_remaps();

    int fd = open("/dev/input/by-id/usb-30fa_USB_Optical_Mouse-event-mouse", O_RDONLY);
    if (fd < 0)
    {
        std::cerr << "Failed to open device\n";
        return;
    }

    struct libevdev *dev = nullptr;
    libevdev_new_from_fd(fd, &dev);

    real_device.dev = dev;
}
void core::Remapper::remap()
{
    libevdev_grab(real_device.dev, LIBEVDEV_GRAB);
    std::cout << "Real device is grabbed" << "\n";

    struct input_event ev;
    while (true)
    {
        libevdev_next_event(real_device.dev, LIBEVDEV_READ_FLAG_NORMAL, &ev);

        if (ev.type == EV_KEY)
        {
            std::cout << "Key " << libevdev_event_code_get_name(EV_KEY, ev.code) << " value: " << ev.value << "\n";
        }
        if (core::remaps.from_keys.contains(ev.code))
        {
            const int remapped_key = core::remaps.remaps[ev.code];
            std::cout << "Переназначена клавиша " << libevdev_event_code_get_name(EV_KEY, ev.code)
                      << " на: " << libevdev_event_code_get_name(EV_KEY, remapped_key) << std::endl;
            ev.code = remapped_key;
        }

        libevdev_uinput_write_event(virtual_device.uidev, ev.type, ev.code, ev.value);
    }
}
