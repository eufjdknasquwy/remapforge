#include "core/device_handler.h"
#include "core/structs.h"
#include <fcntl.h>
#include <iostream>
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
void core::DeviceHandler::find_devices()
{
    struct udev *udev = udev_new();
    if (!udev)
    {
        std::cerr << "Failed to create udev context\n";
    }

    struct udev_enumerate *enumerate = udev_enumerate_new(udev);
    udev_enumerate_add_match_subsystem(enumerate, "input");
    udev_enumerate_scan_devices(enumerate);

    struct udev_list_entry *devices = udev_enumerate_get_list_entry(enumerate);
    struct udev_list_entry *entry;

    udev_list_entry_foreach(entry, devices)
    {
        const char *path = udev_list_entry_get_name(entry);
        struct udev_device *dev = udev_device_new_from_syspath(udev, path);

        if (dev)
        {
            const char *devnode = udev_device_get_devnode(dev);

            if (devnode && std::string(devnode).find("event") != std::string::npos)
            {
                struct udev_device *parent = udev_device_get_parent_with_subsystem_devtype(dev, "input", nullptr);
                const char *devname = nullptr;

                if (parent)
                {
                    devname = udev_device_get_sysattr_value(parent, "name");
                }

                if (!devname)
                {
                    devname = udev_device_get_sysattr_value(dev, "name");
                }

                if (devname)
                {
                    core::Device device;

                    device.name = devname;
                    device.devnode = devnode;

                    core::all_devices.push_back(device);
                }
            }
            udev_device_unref(dev);
        }
    }

    udev_enumerate_unref(enumerate);
    udev_unref(udev);
}
void core::DeviceHandler::create_virtual_dev(core::Device device_to_remap)
{
    core::VirtualDevice virtual_device;

    struct libevdev *dev = libevdev_new();

    libevdev_set_name(dev, PROJECT_GENERIC_NAME " Virtual Device");

    libevdev_enable_event_type(dev, EV_KEY);
    libevdev_enable_event_code(dev, EV_KEY, BTN_LEFT, nullptr);
    libevdev_enable_event_code(dev, EV_KEY, BTN_RIGHT, nullptr);

    libevdev_enable_event_type(dev, EV_REL);
    libevdev_enable_event_code(dev, EV_REL, REL_X, nullptr);
    libevdev_enable_event_code(dev, EV_REL, REL_Y, nullptr);

    libevdev_enable_event_code(dev, EV_REL, REL_WHEEL, nullptr);
    libevdev_enable_event_code(dev, EV_REL, REL_HWHEEL, nullptr);

    struct libevdev_uinput *uidev = nullptr;
    int rc = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &uidev);

    if (rc < 0)
    {
        std::cerr << "Failed to create uinput device: " << strerror(-rc) << "\n";
        return;
    }

    std::cout << "Virtual input device is created: " << libevdev_get_name(dev) << "\n";

    device_to_remap.virtual_device = &virtual_device;

    virtual_device.dev = dev;
    virtual_device.uidev = uidev;

    all_virtual_devices.push_back(virtual_device);
}
