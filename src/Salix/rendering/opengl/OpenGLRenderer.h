// =================================================================================
// Filename:    Salix/rendering/OpenGLRenderer.h
// Author:      SalixGameStudio
// Description: Implements the IRenderer interface using modern OpenGL.
// =================================================================================
#pragma once
#include <Salix/core/Core.h>
#include <Salix/rendering/IRenderer3D.h>
#include <Salix/rendering/IRenderTargetProvider.h>
#include <Salix/math/Color.h>
#include <Salix/math/Rect.h>
#include <Salix/events/IEventListener.h>
#include <SDL.h>
#include <memory>
#include <glad/glad.h>  // GLAD provides GLuint, etc.
#include <glm/glm.hpp>  // For glm::mat4, etc.
// Forward declare SDL types to avoid including SDL headers here

typedef uint64_t ImTextureID;
namespace Salix {

    // Forward declaration for our internal ShaderProgram helper class
    class OpenGLShaderProgram; 
    class ICamera;
    class SALIX_API OpenGLRenderer : public IRenderer3D, public IEventListener, public IRenderTargetProvider {
    public:
        OpenGLRenderer();
        virtual ~OpenGLRenderer() override;

        // --- IEventListener implementation ---
        void on_event(IEvent& event) override;

        // --- IRenderer Interface Implementation ---
        bool initialize(const WindowConfig& config) override;
        void shutdown() override;
        void begin_frame() override;
        void end_frame() override;
        void clear_depth_buffer() override;
        void clear() override;
        IWindow* get_window() override;
        void* get_native_handle(); // Legacy concrete accessor.

        // --- Frame Buffering ---
        uint32_t create_framebuffer(int width, int height) override;
        ImTextureID get_framebuffer_texture_id(uint32_t framebuffer_id) override;
        void bind_framebuffer(uint32_t framebuffer_id) override;
        void unbind_framebuffer() override;
        void delete_framebuffer(uint32_t framebuffer_id) override;
        GLint get_current_framebuffer_binding() const override;
        void set_viewport(int x, int y, int width, int height) override;
        void restore_framebuffer_binding(GLint fbo_id) override;
        void begin_render_pass(uint32_t framebuffer_id) override;
        void end_render_pass() override;

        // --- Native Renderer Specific handles ---
        SDL_GLContext get_sdl_gl_context() const;
        SDL_Window* get_sdl_window() const;

        // Temporary concrete diagnostic route, no longer part of IRenderer.
        virtual OpenGLRenderer* as_opengl_renderer() { return this; }

        void purge_texture(ITexture* texture);
        ITexture* load_texture(const char* file_path) override;
        void draw_texture(ITexture* texture, const Rect& dest_rect) override;
        void draw_sprite(ITexture* texture, const Transform* transform, const Color& color, SpriteFlip flip) override;
        void draw_planar_sprite(ITexture* texture, const PlanarSprite& sprite,
                                const PlanarRenderView& view) override;
        virtual void draw_sprite(ITexture* texture, const glm::mat4& model_matrix, const Color& color) override;
        void set_clear_color(const Color& color);
        Color get_clear_color() const override;
        void draw_rectangle(const Rect& rect, const Color& color, bool filled);
        void on_window_resize(int width, int height) override;
        void set_pixels_per_unit(float ppu) override;
        float get_pixels_per_unit() const override;
        // --- 3D-SPECIFIC METHODS ---

        // Sets the active camera that the renderer will use to get view/projection matrices.
        void set_active_camera(ICamera* camera) override;
        ICamera* get_active_camera() override;

        // A test function to draw a simple colored cube.
        void draw_cube(const glm::mat4& model_matrix, const Color& color);

        // This will take specific framebuffer IDs and render to them.
        void draw_cube(uint32_t framebuffer_id_magenta, uint32_t framebuffer_id_blue, float current_time);

        void draw_wire_box(const glm::mat4& model_matrix, const Color& color) override;
        void draw_line(const glm::vec3& start, const glm::vec3& end, const Color& color) override;
        const float get_line_width() const override;
        void set_line_width(float line_width) override;
        void draw_sphere(const glm::vec3& center, 
            float radius, 
            const Color& color,
            int segments = 16
            ) override;
        #ifdef SALIX_TESTS_ENABLED
        static void set_force_context_failure_for_testing(bool enabled);
        static void set_force_glad_failure_for_testing(bool enabled);
        GLuint get_cube_vao_for_testing() const;
        void set_cube_vao_for_testing(GLuint value);
        #endif
        
    private:
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
        struct Framebuffer {
            GLuint fbo_id = 0; // Framebuffer Object ID
            GLuint texture_id = 0; // The color texture we render to
            GLuint rbo_id = 0; // Renderbuffer Object for depth/stencil
        };
        
    };

} // namespace Salix
