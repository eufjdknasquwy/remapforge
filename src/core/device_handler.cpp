#include "core/device_handler.h"
#include "core/structs.h"
#include <iostream>
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
void core::DeviceHandler::find_real_device()
{
    // struct udev_enumerate *uenum;
    // udev_enumerate_new(/*struct udev *udev*/);
    // auto a = udev_enumerate_scan_devices(uenum);
    // std::cout << a << "\n";
}
void core::DeviceHandler::create_virtual_dev()
{
    virtual_device.dev = libevdev_new();
    auto &dev = virtual_device.dev;

    libevdev_set_name(dev, PROJECT_GENERIC_NAME " Virtual Mouse");

    libevdev_enable_event_type(dev, EV_KEY);
    libevdev_enable_event_code(dev, EV_KEY, BTN_LEFT, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_RIGHT, nullptr);

    libevdev_enable_event_type(dev, EV_REL);
    libevdev_enable_event_code(dev, EV_REL, REL_X, nullptr);
    libevdev_enable_event_code(dev, EV_REL, REL_Y, nullptr);

    libevdev_enable_event_code(dev, EV_REL, REL_WHEEL, nullptr);
    libevdev_enable_event_code(dev, EV_REL, REL_HWHEEL, nullptr);

    virtual_device.uidev = nullptr;
    struct libevdev_uinput *&uidev = virtual_device.uidev;
    int rc = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &uidev);

    if (rc < 0)
    {
        std::cerr << "Failed to create uinput device: " << strerror(-rc) << "\n";
        return;
    }

    std::cout << "Virtual mouse is created: " << libevdev_get_name(dev) << "\n";
}
