// Salix/rendering/sdl/ISDLRendererAccess.h
#pragma once
#include <Salix/core/Core.h>

struct SDL_Renderer;

namespace Salix {
    // Optional typed access for SDL GUI integration, not gameplay.
    // The handle is borrowed from its owner; no ownership transfer.
    class SALIX_API ISDLRendererAccess {
    public:
        virtual ~ISDLRendererAccess() = default;
        virtual SDL_Renderer* get_sdl_renderer() = 0;
    };
}
