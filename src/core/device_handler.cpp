#include "core/device_handler.h"
#include "core/structs.h"
#include <fcntl.h>
#include <iostream>
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
void core::DeviceHandler::find_devices() // TODO: group multiple same devnodes into one device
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
        struct udev_device *udev_dev = udev_device_new_from_syspath(udev, path);
        if (!udev_dev) continue;

        const char *devnode = udev_device_get_devnode(udev_dev);
        if (!devnode || !strstr(devnode, "event"))
        {
            udev_device_unref(udev_dev);
            continue;
        }

        int fd = open(devnode, O_RDONLY | O_NONBLOCK);
        if (fd < 0)
        {
            udev_device_unref(udev_dev);
            continue;
        }

        struct libevdev *evdev = nullptr;
        if (libevdev_new_from_fd(fd, &evdev) != 0)
        {
            close(fd);
            udev_device_unref(udev_dev);
            continue;
        }

        bool mouse = is_mouse(evdev);
        bool keyboard = is_keyboard(evdev);
        bool gamepad = is_gamepad(evdev);

        if (!mouse && !keyboard && !gamepad)
        {
            libevdev_free(evdev);
            close(fd);
            udev_device_unref(udev_dev);
            continue;
        }

        const char *name = libevdev_get_name(evdev);
        if (!name) name = "Unknown";

        core::Device device;
        device.name = name;
        device.devnode = devnode;
        device.dev = evdev;

        bool exists = false;
        for (const auto &d : core::all_devices)
            if (d.devnode == device.devnode)
            {
                exists = true;
                break;
            }

        if (!exists) core::all_devices.push_back(std::move(device));
        else
        {
            libevdev_free(evdev);
            close(fd);
        }

        udev_device_unref(udev_dev);
    }

    udev_enumerate_unref(enumerate);
    udev_unref(udev);
}
bool core::DeviceHandler::is_mouse(struct libevdev *d)
{
    return libevdev_has_event_type(d, EV_REL) && libevdev_has_event_code(d, EV_REL, REL_X) &&
           libevdev_has_event_code(d, EV_REL, REL_Y) &&
           (libevdev_has_event_code(d, EV_KEY, BTN_LEFT) || libevdev_has_event_code(d, EV_KEY, BTN_MOUSE));
}
bool core::DeviceHandler::is_keyboard(struct libevdev *d)
{
    return libevdev_has_event_type(d, EV_KEY) && libevdev_has_event_code(d, EV_KEY, KEY_A) &&
           libevdev_has_event_code(d, EV_KEY, KEY_SPACE) && libevdev_has_event_code(d, EV_KEY, KEY_ENTER);
}
bool core::DeviceHandler::is_gamepad(struct libevdev *d)
{
    return libevdev_has_event_type(d, EV_ABS) && libevdev_has_event_code(d, EV_ABS, ABS_X) &&
           libevdev_has_event_code(d, EV_ABS, ABS_Y) &&
           (libevdev_has_event_code(d, EV_KEY, BTN_SOUTH) || libevdev_has_event_code(d, EV_KEY, BTN_GAMEPAD) ||
            libevdev_has_event_code(d, EV_KEY, BTN_JOYSTICK));
}
void core::DeviceHandler::create_virtual_dev(core::Device &remapping_device)
{
    std::shared_ptr<struct core::VirtualDevice> virtual_device = std::make_shared<struct core::VirtualDevice>();

    struct libevdev *src = remapping_device.dev;
    struct libevdev *dev = libevdev_new();

    libevdev_set_name(dev, PROJECT_GENERIC_NAME " Virtual Device");
    libevdev_set_id_bustype(dev, libevdev_get_id_bustype(src));
    libevdev_set_id_vendor(dev, libevdev_get_id_vendor(src));
    libevdev_set_id_product(dev, libevdev_get_id_product(src));
    libevdev_set_id_version(dev, libevdev_get_id_version(src));

    if (!remapping_device.capabilities.types.empty()) remapping_device.capabilities.types.clear();
    if (!remapping_device.capabilities.codes.empty()) remapping_device.capabilities.codes.clear();

    for (unsigned int type = 0; type <= EV_MAX; ++type)
    {
        if (type == EV_SYN) continue;
        if (!libevdev_has_event_type(src, type)) continue;

        libevdev_enable_event_type(dev, type);
        remapping_device.capabilities.types.insert(type);

        for (unsigned int code = 0; code <= libevdev_event_type_get_max(type); ++code)
        {
            if (!libevdev_has_event_code(src, type, code)) continue;

            const struct input_absinfo *abs = nullptr;
            if (type == EV_ABS) abs = libevdev_get_abs_info(src, code);

            libevdev_enable_event_code(dev, type, code, abs);
            remapping_device.capabilities.codes[type].insert(code);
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
