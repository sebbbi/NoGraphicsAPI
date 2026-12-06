#pragma once

#include <NoGraphicsAPI/NoGraphicsAPI.hpp>
#include <SDL3/SDL_video.h>

namespace gpu
{

// The application owns the SDL window and updates extent on SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED.
inline bool init_linux_window(LinuxWindow& native, SDL_Window* window) noexcept
{
    const SDL_PropertiesID properties = SDL_GetWindowProperties(window);
    int width, height;
    if (!properties || !SDL_GetWindowSizeInPixels(window, &width, &height)) return false;
    native = {.extent = {.x = uint32(width), .y = uint32(height)}};
    native.wayland_surface = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
    if (native.wayland_surface)
        native.display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
    else
    {
        native.display = SDL_GetPointerProperty(properties, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
        native.x11_window = static_cast<unsigned long>(SDL_GetNumberProperty(properties, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
    }
    return native.display && (native.wayland_surface || native.x11_window);
}

}
