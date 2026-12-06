#include <NoGraphicsAPIUtility/sdl3_linux.hpp>
#include <SDL3/SDL.h>
#include <stdio.h>

int main()
{
    if (!SDL_Init(SDL_INIT_VIDEO)) return 77;
    const char* driver = SDL_GetCurrentVideoDriver();
    if (SDL_strcmp(driver, "wayland") && SDL_strcmp(driver, "x11"))
    {
        SDL_Quit();
        return 77;
    }
    SDL_Window* window = SDL_CreateWindow("NoGraphicsAPI presentation test", 256, 192, SDL_WINDOW_VULKAN | SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
    gpu::LinuxWindow native{};
    if (!window || !gpu::init_linux_window(native, window)) return 1;
    const gpu::DeviceInit init = gpu::create_device({.window = &native, .swapchain_format = gpu::Format::bgra8_srgb});
    if (!init.device) return init.error == gpu::Error::unsupported ? 77 : 1;
    printf("%s on %s\n", driver, gpu::get_device_caps(init.device).device_name);
    gpu::CommandPool* pool = gpu::create_command_pool(init.device);
    gpu::TimelinePoint done{.semaphore = gpu::create_timeline_semaphore(init.device)};
    for (uint32 i = 0; i < 6; ++i)
    {
        if (i == 2)
        {
            if (!SDL_SetWindowSize(window, 320, 240) || !SDL_SyncWindow(window)) return 1;
            int width, height;
            if (!SDL_GetWindowSizeInPixels(window, &width, &height) || uint32(width) == native.extent.x) return 1;
            native.extent = {.x = uint32(width), .y = uint32(height)};
        }
        if (i >= 4 && gpu::set_swapchain_vsync(init.device, i == 5) != gpu::Error::none) return 1;
        if (i) gpu::wait_timeline(done);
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
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
