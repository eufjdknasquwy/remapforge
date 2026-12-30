#include "core/device_handler.h"
#include "core/constants.h"
#include "core/enums.h"
#include "core/structs.h"
#include "utils/logger.h"
#include <fcntl.h>
#include <libevdev/libevdev-uinput.h>
#include <libevdev/libevdev.h>
#include <libudev.h>
#include <stdexcept>
#include <string>
#include <string_view>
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

        struct core::Device device;

        if (mouse) device.type = core::DeviceType::Mouse;
        else if (keyboard) device.type = core::DeviceType::Keyboard;
        else if (gamepad) device.type = core::DeviceType::Gamepad;

        device.name = name;
        device.devnode = devnode;
        device.dev = evdev;

        bool exists = false;
        for (const auto &d : core::all_devices)
        {
            if (d.devnode == device.devnode)
            {
                exists = true;
                break;
            }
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

    std::string target_uinput;

    for (const struct core::Config &config : remapping_device.configs)
    {
        if (config.config_name == remapping_device.current_config_name) target_uinput = config.target_uinput;
    }

    switch (get_target(target_uinput))
    {
        case TargetUInput::Keyboard:      enable_keyboard(dev); break;
        case TargetUInput::Mouse:         enable_mouse(dev); break;
        case TargetUInput::Gamepad:       enable_gamepad(dev); break;
        case TargetUInput::KeyboardMouse: enable_km(dev); break;
        case TargetUInput::All:           enable_all(dev); break;
        default: throw std::runtime_error("Unknown target_uinput type: " + target_uinput); break;
    }

    for (unsigned int type = 0; type <= EV_MAX; ++type)
    {
        if (type == EV_SYN) continue;
        if (!libevdev_has_event_type(src, type)) continue;

        // libevdev_enable_event_type(dev, type);
        remapping_device.capabilities.types.insert(type);

        for (unsigned int code = 0; code <= libevdev_event_type_get_max(type); ++code)
        {
            if (!libevdev_has_event_code(src, type, code)) continue;

            const struct input_absinfo *abs = nullptr;
            if (type == EV_ABS) abs = libevdev_get_abs_info(src, code);

            // libevdev_enable_event_code(dev, type, code, abs);
            remapping_device.capabilities.codes[type].insert(code);
        }
    }

    struct libevdev_uinput *uidev = nullptr;

    int rc = libevdev_uinput_create_from_device(dev, LIBEVDEV_UINPUT_OPEN_MANAGED, &uidev);
    if (rc < 0)
    {
        throw std::runtime_error("Failed to create uinput device: " + std::string(strerror(-rc)));
        libevdev_free(dev);
        return;
    }

    utils::Logger::log(core::LogLevel::Info, "Virtual input device is created: " + std::string(libevdev_get_name(dev)));
    utils::Logger::flush_buffer();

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
enum core::DeviceHandler::TargetUInput core::DeviceHandler::get_target(const std::string &target)
{
    if (target == core::KEYBOARD_TARGET_UINPUT) return TargetUInput::Keyboard;
    if (target == core::MOUSE_TARGET_UINPUT) return TargetUInput::Mouse;
    if (target == core::GAMEPAD_TARGET_UINPUT) return TargetUInput::Gamepad;
    if (target == core::KEYBOARD_MOUSE_TARGET_UINPUT) return TargetUInput::KeyboardMouse;
    if (target == core::ALL_TARGET_UINPUT) return TargetUInput::All;

    return TargetUInput::Unknown;
}
void core::DeviceHandler::enable_key(libevdev *dev, unsigned int code)
{
    libevdev_enable_event_code(dev, EV_KEY, code, nullptr);
}
void core::DeviceHandler::enable_rel(libevdev *dev, unsigned int code)
{
    libevdev_enable_event_code(dev, EV_REL, code, nullptr);
}
void core::DeviceHandler::enable_abs(libevdev *dev, unsigned int code, const input_absinfo *abs_info)
{
    input_absinfo def{};

    if (!abs_info)
    {
        def.minimum = 0;
        def.maximum = (code == ABS_HAT0X || code == ABS_HAT0Y) ? 1 : 255;
        def.flat = 0;
        def.fuzz = 0;
        def.resolution = 0;
        abs_info = &def;
    }

    libevdev_enable_event_code(dev, EV_ABS, code, abs_info);
}
void core::DeviceHandler::enable_keyboard(libevdev *dev)
{
    libevdev_enable_event_type(dev, EV_KEY);
    {
        for (unsigned int c = KEY_ESC; c <= KEY_COMPOSE; ++c)
        {
            enable_key(dev, c);
        }
    }

    for (unsigned int c :
         {KEY_LEFTCTRL,  KEY_LEFTSHIFT, KEY_LEFTALT,   KEY_LEFTMETA, KEY_RIGHTCTRL,   KEY_RIGHTSHIFT, KEY_RIGHTALT,
          KEY_RIGHTMETA, KEY_F1,        KEY_F2,        KEY_F3,       KEY_F4,          KEY_F5,         KEY_F6,
          KEY_F7,        KEY_F8,        KEY_F9,        KEY_F10,      KEY_F11,         KEY_F12,        KEY_VOLUMEDOWN,
          KEY_VOLUMEUP,  KEY_MUTE,      KEY_PLAYPAUSE, KEY_NEXTSONG, KEY_PREVIOUSSONG})
    {
        enable_key(dev, c);
    }
}
void core::DeviceHandler::enable_mouse(libevdev *dev)
{
    libevdev_enable_event_type(dev, EV_KEY);

    for (unsigned int c : {BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA, BTN_FORWARD, BTN_BACK, BTN_TASK})
    {
        enable_key(dev, c);
    }

    libevdev_enable_event_type(dev, EV_REL);

    for (unsigned int c : {REL_X, REL_Y, REL_WHEEL, REL_HWHEEL})
    {
        enable_rel(dev, c);
    }
}
void core::DeviceHandler::enable_gamepad(libevdev *dev)
{
    libevdev_enable_event_type(dev, EV_KEY);

    for (unsigned int c :
         {BTN_SOUTH, BTN_EAST, BTN_NORTH, BTN_WEST, BTN_TL, BTN_TR, BTN_TL2, BTN_TR2, BTN_SELECT, BTN_START, BTN_MODE,
          BTN_THUMBL, BTN_THUMBR, BTN_DPAD_UP, BTN_DPAD_DOWN, BTN_DPAD_LEFT, BTN_DPAD_RIGHT})
    {
        enable_key(dev, c);
    }

    libevdev_enable_event_type(dev, EV_ABS);

    input_absinfo stick{-32768, 32767, 0, 0, 0, 0};
    input_absinfo trig{0, 255, 0, 0, 0, 0};
    input_absinfo hat{-1, 1, 0, 0, 0, 0};

    for (unsigned int c : {ABS_X, ABS_Y, ABS_RX, ABS_RY})
    {
        enable_abs(dev, c, &stick);
    }
    for (unsigned int c : {ABS_Z, ABS_RZ})
    {
        enable_abs(dev, c, &trig);
    }
    for (unsigned int c : {ABS_HAT0X, ABS_HAT0Y})
    {
        enable_abs(dev, c, &hat);
    }
}
void core::DeviceHandler::enable_km(struct libevdev *dev)
{
    enable_keyboard(dev);
    enable_mouse(dev);
}
void core::DeviceHandler::enable_all(struct libevdev *dev)
{
    enable_keyboard(dev);
    enable_mouse(dev);
    enable_gamepad(dev);
}
