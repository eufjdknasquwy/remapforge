#include "core/remapper.h"
#include "core/config_loader.h"
#include "core/device_handler.h"
#include "core/enums.h"
#include "core/input_codes.h"
#include "core/output_parser.h"
#include "core/structs.h"
#include "utils/logger.h"
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <fcntl.h>
#include <libevdev-1.0/libevdev/libevdev.h>
#include <libevdev/libevdev-uinput.h>
#include <libudev.h>
#include <linux/input-event-codes.h>
#include <poll.h>
#include <thread>
#include <unistd.h>
void core::Remapper::setup_remapping(core::Device &dev)
{
    if (!dev.virtual_device) core::DeviceHandler::create_virtual_dev(dev);

    core::OutputParser::parse_string_remaps(dev);

    start_remapping(dev);

    if (dev.virtual_device) core::DeviceHandler::delete_virtual_dev(dev);
}
void core::Remapper::start_remapping(core::Device &dev)
{
    struct GrabGuard guard{dev.dev};

    if (libevdev_grab(dev.dev, LIBEVDEV_GRAB) < 0) return;
    utils::Logger::log(core::LogLevel::Info, "Grabbed device " + dev.name);

    *(dev.remapping_on) = true;
    utils::Logger::log(core::LogLevel::Info, "Started remapping");

    utils::Logger::flush_buffer();

    const auto &uidev = dev.virtual_device->uidev;
    int fd = libevdev_get_fd(dev.dev);

    bool repeat_active = false;
    const struct core::Macro *repeat_macro = nullptr;
    auto repeat_last_trigger = std::chrono::steady_clock::now();

    const auto mode = dev.current_config->simulation_mode;

    unsigned int interval = dev.current_config->repeat_interval;
    if (interval <= 0) interval = 100;
    if (interval < 10 && (mode == core::SimulationMode::Repeat || mode == core::SimulationMode::StickyRepeat))
    {
        utils::Logger::log(core::LogLevel::Warning, "Interval below 10ms may cause performance issues");
        utils::Logger::flush_buffer();
    }

    std::deque<struct ScheduledAction> queue;

    const auto flush_due = [&]()
    {
        auto now = std::chrono::steady_clock::now();
        while (!queue.empty() && queue.front().due <= now)
        {
            struct ScheduledAction &sa = queue.front();

            if (sa.action.code != 0)
            {
                libevdev_uinput_write_event(uidev, sa.action.type, sa.action.code, sa.action.value);
                libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
            }

            queue.pop_front();

            now = std::chrono::steady_clock::now();
        }
    };

    while (*(dev.remapping_on))
    {
        if (repeat_active && repeat_macro)
        {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - repeat_last_trigger).count();

            if (elapsed >= interval)
            {
                execute_macro_actions(*repeat_macro, uidev, queue);
                repeat_last_trigger = now;
            }
        }

        flush_due();

        struct input_event ev;
        int rc;
        while ((rc = libevdev_next_event(dev.dev, LIBEVDEV_READ_FLAG_NORMAL, &ev)) >= 0)
        {
            if (rc == LIBEVDEV_READ_STATUS_SYNC)
            {
                auto it_sync = dev.all_remaps.all_remap_codes.find({ev.type, ev.code});
                if (it_sync != dev.all_remaps.all_remap_codes.end())
                {
                    continue;
                }
                libevdev_uinput_write_event(uidev, ev.type, ev.code, ev.value);
                continue;
            }

            if (ev.type == EV_SYN)
            {
                libevdev_uinput_write_event(uidev, ev.type, ev.code, ev.value);
                continue;
            }

            unsigned int logical_code = ev.code;
            if (ev.type == EV_REL)
            {
                unsigned int virtual_code = get_wheel_virtual_code(ev);
                if (virtual_code != 0)
                {
                    logical_code = virtual_code;
                }
            }

            auto it = dev.all_remaps.all_remap_codes.find({ev.type, logical_code});
            if (it != dev.all_remaps.all_remap_codes.end())
            {
                const struct core::Macro &macro = it->second;

                switch (mode)
                {
                    case core::SimulationMode::Repeat:
                    {
                        if (ev.type == EV_KEY && ev.value == 1)
                        {
                            repeat_active = true;
                            repeat_macro = &macro;
                            repeat_last_trigger = std::chrono::steady_clock::now();

                            execute_macro_actions(macro, uidev, queue);
                        }
                        else if (ev.type == EV_KEY && ev.value == 0)
                        {
                            repeat_active = false;
                            repeat_macro = nullptr;
                        }

                        libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
                        if (core::settings.block_original_input) continue;
                    }
                    case core::SimulationMode::StickyRepeat:
                    {
                        if (ev.type == EV_KEY && ev.value == 1)
                        {
                            repeat_active = !repeat_active;
                            repeat_macro = &macro;
                            repeat_last_trigger = std::chrono::steady_clock::now();

                            execute_macro_actions(macro, uidev, queue);
                        }

                        libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
                        if (core::settings.block_original_input) continue;
                    }
                    default: break;
                }

                if (get_remap_trigger(ev, dev))
                {
                    execute_macro_actions(macro, uidev, queue);
                    if (core::settings.block_original_input) continue;
                }

                libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
                if (core::settings.block_original_input) continue;
            }

            libevdev_uinput_write_event(uidev, ev.type, ev.code, ev.value);
        }

        if (rc == -EAGAIN)
        {
            int timeout_ms = 5;
            if (!queue.empty())
            {
                auto wait = std::chrono::duration_cast<std::chrono::milliseconds>(queue.front().due -
                                                                                  std::chrono::steady_clock::now())
                                .count();
                if (wait < 0) wait = 0;
                timeout_ms = static_cast<int>(std::min<long long>(wait, 5));
            }

            struct pollfd pfd{.fd = fd, .events = POLLIN};
            int pr = poll(&pfd, 1, timeout_ms);

            if (pr < 0)
            {
                if (errno == EINTR) continue;
                *(dev.remapping_on) = false;
                break;
            }
        }
        else
        {
            *(dev.remapping_on) = false;
            break;
        }
    }
}
void core::Remapper::stop_remapping(core::Device &dev)
{
    *(dev.remapping_on) = false;
}
void core::Remapper::execute_macro_actions(const struct core::Macro &macro, const struct libevdev_uinput *uidev,
                                           std::deque<struct ScheduledAction> &queue)
{
    auto due = std::chrono::steady_clock::now();

    for (const struct core::MacroAction &action : macro.actions)
    {
        if (action.delay_ms > 0) due += std::chrono::milliseconds(action.delay_ms);
        if (action.code != 0)
        {
            if (due <= std::chrono::steady_clock::now())
            {
                libevdev_uinput_write_event(uidev, action.type, action.code, action.value);
                libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
            }
            else
            {
                queue.push_back({action, due});
            }
        }
    }
}
core::RecordResult core::Remapper::read_input(const core::Device &dev)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(150)); // wait before grabbing device/recording input

    struct GrabGuard guard{dev.dev};

    if (libevdev_grab(dev.dev, LIBEVDEV_GRAB) < 0) return {};

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    struct input_event ev;
    while (libevdev_next_event(dev.dev, LIBEVDEV_READ_FLAG_NORMAL, &ev) >= 0)
    {
    }

    int fd = libevdev_get_fd(dev.dev);
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(core::settings.record_timeout);

    core::RecordResult result;

    while (std::chrono::steady_clock::now() < deadline)
    {
        auto remaining =
            std::chrono::duration_cast<std::chrono::milliseconds>(deadline - std::chrono::steady_clock::now()).count();

        struct pollfd pfd{.fd = fd, .events = POLLIN};

        int pr = poll(&pfd, 1, static_cast<int>(remaining));
        if (pr == 0) break;
        if (pr < 0)
        {
            if (errno == EINTR) continue;
            break;
        }

        int rc = libevdev_next_event(dev.dev, LIBEVDEV_READ_FLAG_NORMAL | LIBEVDEV_READ_FLAG_BLOCKING, &ev);
        if (rc == -EAGAIN) continue;
        if (rc < 0) break;

        if (get_trigger(ev))
        {
            result.done = true;
            result.ev = ev;

            if (ev.type == EV_REL)
            {
                unsigned int virtual_code = get_wheel_virtual_code(ev);

                if (virtual_code != 0)
                {
                    result.ev.code = virtual_code;
                }
            }

            break;
        }
    }

    return result;
}
bool core::Remapper::get_remap_trigger(const struct input_event &ev, const struct core::Device &dev)
{
    if (ev.type == EV_KEY)
    {
        if (dev.current_config->simulation_mode == core::SimulationMode::PressRelease) return true;
        if (dev.current_config->simulation_mode == core::SimulationMode::Press && ev.value == 1) return true;
        if (dev.current_config->simulation_mode == core::SimulationMode::Release && ev.value == 0) return true;
    }
    if (ev.type == EV_REL &&
        (ev.code == REL_WHEEL || ev.code == REL_HWHEEL || ev.code == REL_WHEEL_HI_RES ||
         ev.code == REL_HWHEEL_HI_RES) &&
        ev.value != 0)
        return true;
    if (ev.type == EV_ABS) return true;

    return false;
}
bool core::Remapper::get_trigger(const struct input_event &ev)
{
    if (ev.type == EV_KEY && ev.value == 1) return true;
    if (ev.type == EV_REL &&
        (ev.code == REL_WHEEL || ev.code == REL_HWHEEL || ev.code == REL_WHEEL_HI_RES ||
         ev.code == REL_HWHEEL_HI_RES) &&
        ev.value != 0)
        return true;
    if (ev.type == EV_ABS) return true;

    return false;
}
unsigned int core::Remapper::get_wheel_virtual_code(const struct input_event &ev)
{
    if (ev.type != EV_REL) return 0;

    switch (ev.code)
    {
        case REL_WHEEL:
        {
            if (ev.value > 0) return core::WHEEL_UP;
            if (ev.value < 0) return core::WHEEL_DOWN;
            break;
        }
        case REL_HWHEEL:
        {
            if (ev.value > 0) return core::WHEEL_RIGHT;
            if (ev.value < 0) return core::WHEEL_LEFT;
            break;
        }
        case REL_WHEEL_HI_RES:
        {
            if (ev.value > 0) return core::WHEEL_HI_RES_UP;
            if (ev.value < 0) return core::WHEEL_HI_RES_DOWN;
            break;
        }
        case REL_HWHEEL_HI_RES:
        {
            if (ev.value > 0) return core::WHEEL_HI_RES_RIGHT;
            if (ev.value < 0) return core::WHEEL_HI_RES_LEFT;
            break;
        }
    }

    return 0;
}
std::string core::Remapper::wheel_event_code_get_name(const struct input_event &ev)
{
    if (ev.type != EV_REL) return "";

    switch (ev.code)
    {
        case core::WHEEL_HI_RES_UP:
        case core::WHEEL_UP:           return "WHEEL_UP";
        case core::WHEEL_HI_RES_DOWN:
        case core::WHEEL_DOWN:         return "WHEEL_DOWN";
        case core::WHEEL_HI_RES_RIGHT:
        case core::WHEEL_RIGHT:        return "WHEEL_RIGHT";
        case core::WHEEL_HI_RES_LEFT:
        case core::WHEEL_LEFT:         return "WHEEL_LEFT";
        default:                       return "";
    }
}
