// Salix/rendering/IRenderer3D.h
#pragma once
#include <Salix/rendering/IRenderer.h>

namespace Salix {
    // Transitional spatial contract. Common 2D/lifecycle operations are
    // inherited. Legacy spatial methods remain on IRenderer until their
    // consumers are migrated; do not use their presence to infer support.
    class SALIX_API IRenderer3D : public IRenderer {
    public:
        ~IRenderer3D() override = default;

        // A spatial renderer must actually provide these operations.
        virtual void clear_depth_buffer() override = 0;
        virtual void set_active_camera(ICamera* camera) override = 0;
        virtual ICamera* get_active_camera() override = 0;

        // Keep the inherited transform-based sprite overload visible.
        using IRenderer::draw_sprite;
        virtual void draw_sprite(ITexture* texture,
                                 const glm::mat4& model_matrix,
                                 const Color& color) override = 0;
    };
}
