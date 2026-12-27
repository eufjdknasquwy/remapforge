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

    libevdev *src = remapping_device.dev;
    struct libevdev *dev = libevdev_new();

    libevdev_set_name(dev, PROJECT_GENERIC_NAME " Virtual Device");
    libevdev_set_id_bustype(dev, libevdev_get_id_bustype(src));
    libevdev_set_id_vendor(dev, libevdev_get_id_vendor(src));
    libevdev_set_id_product(dev, libevdev_get_id_product(src));
    libevdev_set_id_version(dev, libevdev_get_id_version(src));

    for (unsigned int type = 0; type <= EV_MAX; ++type)
    {
        if (type == EV_SYN) continue;
        if (!libevdev_has_event_type(src, type)) continue;

        libevdev_enable_event_type(dev, type);

        for (unsigned int code = 0; code <= libevdev_event_type_get_max(type); ++code)
        {
            if (!libevdev_has_event_code(src, type, code)) continue;

            const struct input_absinfo *abs = nullptr;
            if (type == EV_ABS) abs = libevdev_get_abs_info(src, code);

            libevdev_enable_event_code(dev, type, code, abs);
        }
    }

    struct libevdev_uinput *uidev = nullptr;

    int rc = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &uidev);
    if (rc < 0)
    {
        std::cerr << "Failed to create uinput device: " << strerror(-rc) << "\n";
        libevdev_free(dev);
        return;
    }

    std::cout << "Virtual input device is created: " << libevdev_get_name(dev) << "\n";

    virtual_device->dev = dev;
    virtual_device->uidev = uidev;

    remapping_device.virtual_device = virtual_device;

    all_virtual_devices.push_back(virtual_device);
}
void core::DeviceHandler::delete_virtual_dev(core::Device &dev)
{
    auto &v = core::all_virtual_devices;
    v.erase(std::remove(v.begin(), v.end(), dev.virtual_device), v.end());

    dev.virtual_device->destroy();
    dev.virtual_device.reset();
}
