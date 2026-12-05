// Salix/rendering/sdl/SDLRenderer.h
#pragma once
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/sdl/ISDLRendererAccess.h>
#include <SDL.h>
#include <Salix/math/Color.h>
#include <memory>
// SDLRenderer is concrete implementation of the IRenderer interface.
typedef uint64_t ImTextureID;
typedef int GLint;
namespace Salix{
    class Transform;
    #ifdef SALIX_TESTS_ENABLED
    class SALIX_API SDLRenderer : public IRenderer, public ISDLRendererAccess {
    #else
    class SDLRenderer : public IRenderer, public ISDLRendererAccess {
    #endif
        public:
            SDLRenderer();
            virtual ~SDLRenderer() override;  // Good practice to mark overridan destructers as virtual.

            // We use the 'override' keyword to make clear we are implmenting a method from the base class.
            // The compiler will error if get the function signature incorrect, this is a great safety feature.


            // The Renderer's lifecycle methods
            bool initialize(const WindowConfig& config) override;
            void shutdown() override;

            // The core rendering commands
            void begin_frame() override;
            void end_frame() override;
            void clear() override;
            Color get_clear_color() const override;
            void on_window_resize(int width, int height) override;
            // Engine-only session boundary. Restore ordinary legacy window
            // logical-size policy on release (not arbitrary render-pass state).
            bool enable_planar_window_coordinates();
            bool disable_planar_window_coordinates();


            // --- Native Renderer Specific handles ---
            SDL_Window* get_sdl_window() const;


            void set_viewport(int x, int y, int width, int height) override;
            void set_pixels_per_unit(float ppu) override;
            float get_pixels_per_unit() const override;
            // Delcare Texture loading.
            ITexture* load_texture(const char* file_path) override;

            // Declare Texture Drawing
            void draw_texture(ITexture* texture, const Rect& dest_rect) override;

            void draw_sprite(ITexture* texture, const Transform* transform, const Color& color, SpriteFlip flip) override; 
            void draw_planar_sprite(ITexture* texture, const PlanarSprite& sprite,
                                    const PlanarRenderView& view) override;
            // A method to access the IWindow-inherited object.
            IWindow* get_window() override;

            void* get_native_handle(); // Legacy concrete accessor.

            SDL_Renderer* get_sdl_renderer() override;
            #ifdef SALIX_TESTS_ENABLED
            static void set_force_renderer_creation_failure_for_testing(bool enabled);
            #endif

        private:
            struct Pimpl;
            std::unique_ptr<Pimpl> pimpl;
        
    };
} // namespace Salix