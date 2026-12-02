// Salix/rendering/IRenderer3D.h
#pragma once
#include <Salix/rendering/IRenderer.h>

namespace Salix {
    // Spatial extension of the common 2D/lifecycle contract.
    // Camera, depth, matrix submission and spatial debug drawing require this capability.
    class SALIX_API IRenderer3D : public IRenderer {
    public:
        ~IRenderer3D() override = default;

        // A spatial renderer must actually provide these operations.
        virtual void clear_depth_buffer() = 0;
        virtual void set_active_camera(ICamera* camera) = 0;
        virtual ICamera* get_active_camera() = 0;

        // Keep the inherited transform-based sprite overload visible.
        using IRenderer::draw_sprite;
        virtual void draw_sprite(ITexture* texture,
                                 const glm::mat4& model_matrix,
                                 const Color& color) = 0;

        // World-space diagnostic geometry, not a screen-space 2D drawing API.
        virtual void draw_wire_box(const glm::mat4& model_matrix, const Color& color) = 0;
        virtual void draw_line(const glm::vec3& start, const glm::vec3& end, const Color& color) = 0;
        virtual void draw_sphere(const glm::vec3& center, float radius,
                                 const Color& color, int segments = 16) = 0;
        virtual const float get_line_width() const = 0;
        virtual void set_line_width(float line_width) = 0;
    };
}
