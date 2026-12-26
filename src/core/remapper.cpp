#include "core/remapper.h"
#include "core/config_loader.h"
#include "core/device_handler.h"
#include "core/output_parser.h"
#include "core/structs.h"
#include <cerrno>
#include <chrono>
#include <fcntl.h>
#include <iostream>
#include <libevdev-1.0/libevdev/libevdev.h>
#include <libevdev/libevdev-uinput.h>
#include <libudev.h>
#include <poll.h>
#include <thread>
#include <unistd.h>
bool core::Remapper::s_remapping_on{false};
void core::Remapper::setup_remapping(core::Device &dev)
{
    core::DeviceHandler::create_virtual_dev(dev);
    core::OutputParser::parse_string_remaps(dev);

    start_remapping(dev);
}
void core::Remapper::start_remapping(core::Device &dev)
{
    libevdev_grab(dev.dev, LIBEVDEV_GRAB);
    std::cout << "Grabbed device " << dev.name << "\n";

    struct input_event ev;

    s_remapping_on = true;
    std::cout << "Started remapping\n";

    while (s_remapping_on)
    {
        int rc = libevdev_next_event(dev.dev, LIBEVDEV_READ_FLAG_NORMAL, &ev);

        if (rc == -EAGAIN)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }
        if (rc < 0) break;

        if (ev.type == EV_SYN)
        {
            libevdev_uinput_write_event(dev.virtual_device->uidev, EV_SYN, SYN_REPORT, 0);
            continue;
        }

        if (ev.type == EV_KEY)
        {
            std::cout << "Key " << libevdev_event_code_get_name(EV_KEY, ev.code) << " value: " << ev.value << "\n";
        }

        if (dev.all_remaps.all_input_codes.contains(ev.code))
        {
            struct core::MacroAction output = dev.all_remaps.all_remap_codes[ev.code];

            for (auto &key : output.keys)
            {
                for (int i = 0; i < output.key_repeats[key]; ++i)
                {
                    libevdev_uinput_write_event(dev.virtual_device->uidev, ev.type, key, ev.value);
                }
            }
        }
        else
        {
            libevdev_uinput_write_event(dev.virtual_device->uidev, ev.type, ev.code, ev.value);
        }
    }

    libevdev_grab(dev.dev, LIBEVDEV_UNGRAB);
    std::cout << "Ungrabbed device " << dev.name << "\n";
}
void core::Remapper::stop_remapping(core::Device &dev)
{
    s_remapping_on = false;
}
core::RecordResult core::Remapper::read_input(core::Device &dev)
{
    struct GrabGuard guard{dev.dev};

    if (libevdev_grab(dev.dev, LIBEVDEV_GRAB) < 0) return {};

    int fd = libevdev_get_fd(dev.dev);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(DEFAULT_RECORD_INPUT_TIMEOUT);

    core::RecordResult result;

    while (std::chrono::steady_clock::now() < deadline)
    {
        auto remaining =
            std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();

        struct pollfd pfd{.fd = fd, .events = POLLIN};
        int pr = poll(&pfd, 1, static_cast<int>(remaining));
        if (pr == 0) break; // timeout
        if (pr < 0)
        {
            if (errno == EINTR) continue;
            break;
        }

        struct input_event ev;
        int rc = libevdev_next_event(dev.dev, LIBEVDEV_READ_FLAG_NORMAL | LIBEVDEV_READ_FLAG_BLOCKING, &ev);
        if (rc == -EAGAIN) continue;
        if (rc < 0) break;

        if (ev.type == EV_KEY && ev.value == 1 && ev.code >= BTN_MOUSE && ev.code < BTN_JOYSTICK)
        {
            result.done = true;
            result.ev = ev;
            break;
        }
    }

    return result;
}
