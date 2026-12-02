// Salix/rendering/IRenderer3D.h
#pragma once
#include <Salix/rendering/IRenderer.h>

namespace Salix {
    // Spatial extension of the common 2D/lifecycle contract.
    // Camera, depth and matrix submission require this capability.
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
    };
}
