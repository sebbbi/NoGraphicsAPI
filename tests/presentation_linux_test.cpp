#include "example_support.hpp"
#ifdef NOGRAPHICSAPI_X11
#include <X11/Xlib.h>
#endif
#include <stdio.h>

int main()
{
    void* window = open_example_window(nullptr, 256, 192);
    if (!window) return 77;
    gpu::LinuxWindow& native = *static_cast<gpu::LinuxWindow*>(window);
    const gpu::DeviceInit init = gpu::create_device({.window = window, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device)
    {
        close_example_window(window);
        return init.error == gpu::Error::unsupported ? 77 : 1;
    }
    printf("%s on %s\n", native.wayland_surface ? "Wayland" : "X11", gpu::get_device_caps(init.device).device_name);
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device)};
    for (uint32 i = 0; i < 6; ++i)
    {
        if (i == 2)
        {
            if (native.wayland_surface) native.extent = {.x = 320, .y = 240};
#ifdef NOGRAPHICSAPI_X11
            else
            {
                Display* display = static_cast<Display*>(native.display);
                // Bypass the window manager so XSync covers the resize of this unmapped window.
                XSetWindowAttributes attributes{.override_redirect = True};
                XChangeWindowAttributes(display, native.x11_window, CWOverrideRedirect, &attributes);
                XResizeWindow(display, native.x11_window, 320, 240);
                XSync(display, False);
            }
#endif
            if (!pump_example_window(window) || native.extent.x != 320 || native.extent.y != 240)
            {
                fprintf(stderr, "Expected a 320x240 drawable after resize, got %ux%u.\n", native.extent.x, native.extent.y);
                return 1;
            }
        }
        if (i >= 4)
        {
            gpu::wait_idle(init.device);
            const gpu::Error result = gpu::set_swapchain_vsync(init.device, i == 5);
            if (i == 4 && native.x11_window && result == gpu::Error::unsupported)
                printf("Immediate presentation unavailable on X11. Checking FIFO remains usable.\n");
            else if (result != gpu::Error::none) return 1;
        }
        else if (i) gpu::wait_timeline(done);
        gpu::reset_command_pool(pool);
        gpu::CommandBuffer* commands = gpu::begin_commands(pool);
        // Acquire must observe a Wayland resize even without a preceding extent query.
        const gpu::SwapchainFrame frame = gpu::acquire(commands);
        if (!frame.render_view || frame.extent.x != native.extent.x || frame.extent.y != native.extent.y) return 1;
        gpu::begin_render_pass(commands, {.colors = {{.render_view = frame.render_view, .load = gpu::LoadOp::clear}}});
        gpu::end_render_pass(commands);
        gpu::end_commands(commands);
        ++done.value;
        gpu::submit_and_present(init.device, {.commands = {commands}, .completion = done});
        const gpu::uint32x2 size = gpu::get_drawable_extent(init.device);
        if (size.x != frame.extent.x || size.y != frame.extent.y) return 1;
    }
    gpu::wait_idle(init.device);
    gpu::destroy_command_pool(pool);
    gpu::destroy_timeline_semaphore(done.semaphore);
    gpu::destroy_device(init.device);
    close_example_window(window);
    return 0;
}
