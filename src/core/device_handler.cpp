#include "core/device_handler.h"
#include "core/structs.h"
#include <fcntl.h>
#include <iostream>
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
void core::DeviceHandler::find_devices()
{
    core::all_devices.clear();

    struct udev *udev = udev_new();
    if (!udev) return;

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
            const char *keyboard_property = udev_device_get_property_value(dev, "ID_INPUT_KEYBOARD");
            const char *mouse_property = udev_device_get_property_value(dev, "ID_INPUT_MOUSE");

            bool is_keyboard = (keyboard_property && std::string(keyboard_property) == "1");
            bool is_mouse = (mouse_property && std::string(mouse_property) == "1");

            if (!is_keyboard && !mouse_property)
            {
                udev_device_unref(dev);
                continue;
            }

            const char *devnode = udev_device_get_devnode(dev);

            if (devnode && strstr(devnode, "event"))
            {
                const char *name = udev_device_get_sysattr_value(dev, "name");

                if (!name)
                {
                    struct udev_device *parent = udev_device_get_parent_with_subsystem_devtype(dev, "input", nullptr);
                    if (parent) name = udev_device_get_sysattr_value(parent, "name");
                }

                if (name)
                {
                    std::string name_str(name);

                    bool is_mouse =
                        (name_str.find("Mouse") != std::string::npos || name_str.find("mouse") != std::string::npos ||
                         name_str.find("Touchpad") != std::string::npos);

                    bool is_keyboard = (name_str.find("Keyboard") != std::string::npos ||
                                        name_str.find("keyboard") != std::string::npos);

                    if (!is_mouse && !is_keyboard)
                    {
                        udev_device_unref(dev);
                        continue;
                    }

                    if (is_mouse || is_keyboard)
                    {
                        core::Device device;

                        device.name = name;
                        device.devnode = devnode;

                        int fd = open(devnode, O_RDONLY);
                        if (fd >= 0)
                        {
                            struct libevdev *evdev = nullptr;
                            if (libevdev_new_from_fd(fd, &evdev) == 0)
                            {
                                device.dev = evdev;
                            }
                        }

                        bool exists = false;
                        for (const auto &d : core::all_devices)
                        {
                            if (d.devnode == device.devnode)
                            {
                                exists = true;
                                break;
                            }
                        }

                        if (!exists)
                        {
                            core::all_devices.push_back(device);
                        }
                    }
                }
            }

            udev_device_unref(dev);
        }
    }

    udev_enumerate_unref(enumerate);
    udev_unref(udev);
}
void core::DeviceHandler::create_virtual_dev(core::Device &remapping_device)
{
    std::shared_ptr<struct core::VirtualDevice> virtual_device = std::make_shared<struct core::VirtualDevice>();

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

    virtual_device->dev = dev;
    virtual_device->uidev = uidev;

    remapping_device.virtual_device = virtual_device;

    all_virtual_devices.push_back(*virtual_device.get());
}
