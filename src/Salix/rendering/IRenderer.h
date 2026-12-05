// Salix/rendering/IRenderer.h
#pragma once
#include <Salix/core/Core.h>
#include <Salix/core/InitEnums.h>
#include <Salix/math/Color.h>  // Need the Color definition to allow tinting while rendering sprites.
#include <Salix/math/Point.h>
#include <Salix/math/Rect.h>
#include <Salix/ecs/Transform.h>
#include <Salix/rendering/ITexture.h>  // Need this to use our own renderer agnostic Texture.
#include <Salix/window/IWindow.h>
#include <Salix/rendering/ICamera.h>
#include <Salix/rendering/PlanarSprite.h>
#include <SDL.h>
#include <cstdint>

// Forward declare ImTextureID instead of including all of imgui.h
// This is safe because we know it's just an alias for a pointer type.
typedef uint64_t ImTextureID;


namespace Salix {

    class OpenGLRenderer; // Forward declaration
    class SDLRenderer;

    // This is an abstract base class that defines the "contract" for any renderer.

    class SALIX_API IRenderer {
        public:
        // A virtual desctructor is essential for any class intended for polymorphism.
        virtual ~IRenderer() = default;

        // The renderer creates its own window from a config.
        virtual bool initialize(const WindowConfig& config) = 0;
        virtual void shutdown() = 0;
        virtual void begin_frame() = 0;
        virtual void end_frame() = 0;
        virtual void set_pixels_per_unit(float ppu) = 0;
        virtual float get_pixels_per_unit() const = 0;
        // Native viewport origin: SDL top-left, OpenGL bottom-left.
        // For planar Fit, use a positive contained drawable rectangle;
        // SDL requires unit native scale. Caller owns pass setup/restore.
        virtual void set_viewport(int x, int y, int width, int height) = 0;

        virtual void on_window_resize(int width, int height) = 0;
        // Provide access to the window it owns, without giving up ownership.
        virtual IWindow* get_window() = 0;
        // A contract that all renderers must know how to load a texture.
        virtual ITexture* load_texture(const char* file_path) = 0;

        // This is essential to prevent drawing artifacts from previous frames.
        virtual void clear() = 0; 
        virtual Color get_clear_color() const = 0;
        // A contract for drawing a texture at a specific location.
        virtual void draw_texture(ITexture* texture, const Rect& dest_rect) = 0;

        virtual void draw_sprite(ITexture* texture, const Transform* transform, const Color& color, SpriteFlip flip) = 0;

        // Resolved planar draw, in submission order, with straight-alpha blending.
        // Caller sets a matching logical drawing region before submission.
        // No Camera lookup, PPU conversion, viewport change or spatial depth.
        // Invalid/unavailable input is rejected; legacy draw paths are separate.
        virtual void draw_planar_sprite(ITexture* texture, const PlanarSprite& sprite,
                                        const PlanarRenderView& view) = 0;
    };
} // namespace Salix