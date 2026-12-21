#include "example_support.hpp"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef NOGRAPHICSAPI_WAYLAND
#include "xdg-decoration-unstable-v1.h"
#include "xdg-shell.h"
#include <errno.h>
#include <linux/input-event-codes.h>
#include <poll.h>
#include <string.h>
#include <unistd.h>
#endif

#ifdef NOGRAPHICSAPI_X11
#include <X11/Xlib.h>
#include <X11/keysym.h>
#endif

namespace
{
gpu::LinuxWindow native;

#ifdef NOGRAPHICSAPI_WAYLAND
struct Wayland
{
    wl_display* display;
    wl_compositor* compositor;
    wl_surface* surface;
    wl_seat* seat;
    wl_keyboard* keyboard;
    xdg_wm_base* shell;
    xdg_surface* shell_surface;
    xdg_toplevel* toplevel;
    zxdg_decoration_manager_v1* manager;
    zxdg_toplevel_decoration_v1* decoration;
    gpu::uint32x2 size;
    bool configured, suspended, closed;
} wl;

void keymap(void*, wl_keyboard*, uint32, int32 fd, uint32) { close(fd); }
void enter(void*, wl_keyboard*, uint32, wl_surface*, wl_array*) {}
void leave(void*, wl_keyboard*, uint32, wl_surface*) {}
void modifiers(void*, wl_keyboard*, uint32, uint32, uint32, uint32, uint32) {}
void key(void*, wl_keyboard*, uint32, uint32, uint32 code, uint32 state)
{
    if (code == KEY_ESC && state == WL_KEYBOARD_KEY_STATE_PRESSED) wl.closed = true;
}

void capabilities(void*, wl_seat* seat, uint32 flags)
{
    if ((flags & WL_SEAT_CAPABILITY_KEYBOARD) && !wl.keyboard)
    {
        static const wl_keyboard_listener listener{.keymap = keymap, .enter = enter, .leave = leave, .key = key, .modifiers = modifiers};
        wl.keyboard = wl_seat_get_keyboard(seat);
        wl_keyboard_add_listener(wl.keyboard, &listener, nullptr);
    }
    else if (!(flags & WL_SEAT_CAPABILITY_KEYBOARD) && wl.keyboard)
    {
        wl_keyboard_destroy(wl.keyboard);
        wl.keyboard = nullptr;
    }
}

void ping(void*, xdg_wm_base* shell, uint32 serial) { xdg_wm_base_pong(shell, serial); }

#ifdef XDG_TOPLEVEL_STATE_SUSPENDED_SINCE_VERSION
constexpr uint32 shell_version = XDG_TOPLEVEL_STATE_SUSPENDED_SINCE_VERSION;
void configure_bounds(void*, xdg_toplevel*, int32, int32) {}
void window_capabilities(void*, xdg_toplevel*, wl_array*) {}
#else
constexpr uint32 shell_version = 1;
#endif

void global(void*, wl_registry* registry, uint32 name, const char* interface, uint32 version)
{
    if (!strcmp(interface, "wl_compositor"))
        wl.compositor = static_cast<wl_compositor*>(wl_registry_bind(registry, name, &wl_compositor_interface, version < 4 ? version : 4));
    else if (!strcmp(interface, "xdg_wm_base"))
    {
        static const xdg_wm_base_listener listener{.ping = ping};
        wl.shell = static_cast<xdg_wm_base*>(wl_registry_bind(registry, name, &xdg_wm_base_interface, version < shell_version ? version : shell_version));
        xdg_wm_base_add_listener(wl.shell, &listener, nullptr);
    }
    else if (!strcmp(interface, "wl_seat") && !wl.seat)
    {
        static const wl_seat_listener listener{.capabilities = capabilities};
        wl.seat = static_cast<wl_seat*>(wl_registry_bind(registry, name, &wl_seat_interface, 1));
        wl_seat_add_listener(wl.seat, &listener, nullptr);
    }
    else if (!strcmp(interface, "zxdg_decoration_manager_v1"))
        wl.manager = static_cast<zxdg_decoration_manager_v1*>(wl_registry_bind(registry, name, &zxdg_decoration_manager_v1_interface, 1));
}

void global_remove(void*, wl_registry*, uint32) {}
void close_toplevel(void*, xdg_toplevel*) { wl.closed = true; }

void configure_toplevel(void*, xdg_toplevel*, int32 width, int32 height, [[maybe_unused]] wl_array* states)
{
    if (width > 0) wl.size.x = uint32(width);
    if (height > 0) wl.size.y = uint32(height);
#ifdef XDG_TOPLEVEL_STATE_SUSPENDED_SINCE_VERSION
    wl.suspended = false;
    for (size_t i = 0; i < states->size / sizeof(uint32); ++i)
        if (static_cast<const uint32*>(states->data)[i] == XDG_TOPLEVEL_STATE_SUSPENDED) wl.suspended = true;
#endif
}

void configure_surface(void*, xdg_surface* surface, uint32 serial)
{
    xdg_surface_ack_configure(surface, serial);
    native.extent = wl.size;
    wl.configured = true;
}

bool open_wayland(const char* title)
{
    static const wl_registry_listener registry_listener{.global = global, .global_remove = global_remove};
    wl_registry* registry = wl_display_get_registry(wl.display);
    wl_registry_add_listener(registry, &registry_listener, nullptr);
    const int result = wl_display_roundtrip(wl.display);
    wl_registry_destroy(registry);
    if (result < 0 || !wl.compositor || (title && !wl.shell)) return false;
    wl.surface = wl_compositor_create_surface(wl.compositor);
    native.display = wl.display;
    native.wayland_surface = wl.surface;
    if (!title) return true; // Leave the presentation test surface unmapped.

    static const xdg_surface_listener surface_listener{.configure = configure_surface};
    static const xdg_toplevel_listener toplevel_listener{
        .configure = configure_toplevel, .close = close_toplevel,
#ifdef XDG_TOPLEVEL_STATE_SUSPENDED_SINCE_VERSION
        .configure_bounds = configure_bounds, .wm_capabilities = window_capabilities,
#endif
    };
    wl.size = native.extent;
    wl.shell_surface = xdg_wm_base_get_xdg_surface(wl.shell, wl.surface);
    xdg_surface_add_listener(wl.shell_surface, &surface_listener, nullptr);
    wl.toplevel = xdg_surface_get_toplevel(wl.shell_surface);
    xdg_toplevel_add_listener(wl.toplevel, &toplevel_listener, nullptr);
    xdg_toplevel_set_title(wl.toplevel, title);
    if (wl.manager)
    {
        wl.decoration = zxdg_decoration_manager_v1_get_toplevel_decoration(wl.manager, wl.toplevel);
        zxdg_toplevel_decoration_v1_set_mode(wl.decoration, ZXDG_TOPLEVEL_DECORATION_V1_MODE_SERVER_SIDE);
    }
    // The first configure must be acknowledged before Vulkan can attach a buffer.
    wl_surface_commit(wl.surface);
    while (!wl.configured && !wl.closed)
        if (wl_display_dispatch(wl.display) < 0) return false;
    return !wl.closed;
}

bool pump_wayland()
{
    while (!wl.closed)
    {
        // Vulkan shares this connection and may already have queued events for us.
        if (wl_display_prepare_read(wl.display) != 0)
        {
            if (wl_display_dispatch_pending(wl.display) < 0) return false;
            continue;
        }
        pollfd fd{.fd = wl_display_get_fd(wl.display), .events = POLLIN};
        if (wl_display_flush(wl.display) < 0)
        {
            if (errno != EAGAIN) { wl_display_cancel_read(wl.display); return false; }
            fd.events |= POLLOUT;
        }
        const int ready = poll(&fd, 1, wl.suspended ? -1 : 0);
        if (ready > 0 && (fd.revents & POLLIN))
        {
            if (wl_display_read_events(wl.display) < 0) return false;
        }
        else
        {
            const bool interrupted = ready < 0 && errno == EINTR;
            wl_display_cancel_read(wl.display);
            if (ready == 0) return true;
            if (!interrupted && !(fd.revents & POLLOUT)) return false;
        }
    }
    return false;
}

void close_wayland()
{
    if (wl.decoration) zxdg_toplevel_decoration_v1_destroy(wl.decoration);
    if (wl.manager) zxdg_decoration_manager_v1_destroy(wl.manager);
    if (wl.toplevel) xdg_toplevel_destroy(wl.toplevel);
    if (wl.shell_surface) xdg_surface_destroy(wl.shell_surface);
    if (wl.shell) xdg_wm_base_destroy(wl.shell);
    if (wl.keyboard) wl_keyboard_destroy(wl.keyboard);
    if (wl.seat) wl_seat_destroy(wl.seat);
    if (wl.surface) wl_surface_destroy(wl.surface);
    if (wl.compositor) wl_compositor_destroy(wl.compositor);
    wl_display_disconnect(wl.display);
    wl = {};
}
#endif

#ifdef NOGRAPHICSAPI_X11
Atom delete_window;

bool pump_x11()
{
    Display* display = static_cast<Display*>(native.display);
    bool unmapped = false;
    while (unmapped || XPending(display))
    {
        XEvent event;
        XNextEvent(display, &event);
        switch (event.type)
        {
        case ConfigureNotify: native.extent = {.x = uint32(event.xconfigure.width), .y = uint32(event.xconfigure.height)}; break;
        case UnmapNotify: unmapped = true; break;
        case MapNotify: unmapped = false; break;
        case ClientMessage: if (Atom(event.xclient.data.l[0]) == delete_window) return false; break;
        case KeyPress: if (XLookupKeysym(&event.xkey, 0) == XK_Escape) return false; break;
        case DestroyNotify: native.x11_window = 0; return false;
        }
    }
    return true;
}
#endif

void* open_console_window() noexcept {
	native.direct_display = true;
	return &native;
}

bool pump_console_window() {
	return true;
}

void close_console_window() {
}

}

double example_time_seconds() noexcept
{
    timespec now{};
    clock_gettime(CLOCK_MONOTONIC, &now);
    return double(now.tv_sec) + double(now.tv_nsec) * 1.0e-9;
}

void* open_example_window(const char* title, uint32 width, uint32 height) noexcept
{
    assert(!native.display);
    native.extent = {.x = width, .y = height};
#ifdef NOGRAPHICSAPI_WAYLAND
    if (getenv("WAYLAND_DISPLAY") || getenv("WAYLAND_SOCKET"))
    {
        wl.display = wl_display_connect(nullptr);
        if (wl.display)
        {
            if (open_wayland(title)) return &native;
            close_wayland();
            native = {};
            return nullptr;
        }
    }
#endif
#ifdef NOGRAPHICSAPI_X11
    if (getenv("DISPLAY") && XInitThreads())
    {
        Display* display = XOpenDisplay(nullptr);
        if (display)
        {
            native.display = display;
            native.x11_window = XCreateSimpleWindow(display, DefaultRootWindow(display), 0, 0, width, height, 0, 0, 0);
            XSelectInput(display, native.x11_window, StructureNotifyMask | KeyPressMask);
            if (title)
            {
                delete_window = XInternAtom(display, "WM_DELETE_WINDOW", False);
                XSetWMProtocols(display, native.x11_window, &delete_window, 1);
                XStoreName(display, native.x11_window, title);
                XMapWindow(display, native.x11_window);
            }
            XFlush(display);
            return &native;
        }
    }
#endif
    return open_console_window();
}

bool pump_example_window(void*) noexcept
{
#ifdef NOGRAPHICSAPI_WAYLAND
    if (wl.display) return pump_wayland();
#endif
#ifdef NOGRAPHICSAPI_X11
    else if (native.x11_window) return pump_x11();
#endif
    return pump_console_window();
}

void close_example_window(void*& handle) noexcept
{
    if (!handle) return;
#ifdef NOGRAPHICSAPI_WAYLAND
    if (wl.display) close_wayland();
#endif
#ifdef NOGRAPHICSAPI_X11
    if (!native.wayland_surface && native.display)
    {
        Display* display = static_cast<Display*>(native.display);
        if (native.x11_window) XDestroyWindow(display, native.x11_window);
        XCloseDisplay(display);
    }
#endif
    close_console_window();
    native = {};
    handle = nullptr;
}
