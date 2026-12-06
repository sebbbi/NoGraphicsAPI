#include "example_support.hpp"
#include <NoGraphicsAPIUtility/sdl3_linux.hpp>
#include <SDL3/SDL.h>
#include <stdio.h>

static SDL_Window* window;
static gpu::LinuxWindow native;

double example_time_seconds() noexcept
{
    return double(SDL_GetTicksNS()) * 1.0e-9;
}

void* open_example_window(const char* title, uint32 width, uint32 height) noexcept
{
    if (SDL_Init(SDL_INIT_VIDEO))
        window = SDL_CreateWindow(title, int(width), int(height), SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE);
    if (window && gpu::init_linux_window(native, window)) return &native;
    fprintf(stderr, "Cannot open a Wayland or X11 window: %s\n", SDL_GetError());
    return nullptr;
}

bool pump_example_window(void*) noexcept
{
    SDL_Event event;
    do
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT || (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)) return false;
            if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
                native.extent = {.x = uint32(event.window.data1), .y = uint32(event.window.data2)};
        }
        if (!(SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)) return true;
    } while (SDL_WaitEvent(nullptr));
    return false;
}

void close_example_window(void*& handle) noexcept
{
    if (window) SDL_DestroyWindow(window);
    window = nullptr;
    handle = nullptr;
    SDL_Quit();
}
