// Salix/rendering/PlanarSpriteResolver.h
#pragma once
#include <Salix/rendering/PlanarSprite.h>
#include <Salix/rendering/ITexture.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Transform.h>

namespace Salix {
    // Geometry resolution for a deliberately selected planar pass only.
    // The caller supplies the Sprite2D's Transform and density. Visibility,
    // lifetime, texture provenance, sorting and pass selection are separate.
    // CRI077b: without Entity rotation, retain the world anchor and
    // axis-wise signed authored XY scale products through the hierarchy.
    // Do not inherit rotation or shear in this mode (not a 3D billboard).
    // Full inheritance retains the complete signed XY affine basis.
    // No mutation, no renderer calls, no persisted settings.
    inline std::optional<PlanarSprite> resolve_planar_sprite(
        const Sprite2D& sprite, const Transform& transform, double ppu) {
        const auto* texture = sprite.get_texture();
        if (!texture || !std::isfinite(ppu) || ppu <= 0.0)
            return std::nullopt;
        const int w=texture->get_width(), h=texture->get_height();
        if (w<=0 || h<=0) return std::nullopt;

        const auto pivot=sprite.get_pivot(), offset=sprite.get_offset();
        const double angle=sprite.get_local_rotation();
        const auto tint=sprite.get_color();
        if (!std::isfinite(pivot.x) || !std::isfinite(pivot.y) ||
            pivot.x<0 || pivot.x>1 || pivot.y<0 || pivot.y>1 ||
            !std::isfinite(offset.x) || !std::isfinite(offset.y) ||
            !std::isfinite(angle) ||
            !std::isfinite(tint.r) || !std::isfinite(tint.g) ||
            !std::isfinite(tint.b) || !std::isfinite(tint.a))
            return std::nullopt;

        const glm::dmat4 model(transform.get_model_matrix());
        for(int c=0;c<4;++c)
            for(int r=0;r<4;++r)
                if (!std::isfinite(model[c][r])) return std::nullopt;
        glm::dmat2 basis(1.0);
        if (sprite.get_use_entity_rotation()) {
            // A tilted sprite belongs to a spatial pass; do not silently
            // flatten it. Relative tolerance avoids treating a large but
            // nearly planar basis differently from a small one.
            for(int c=0;c<2;++c) {
                const glm::dvec3 axis(model[c]);
                const double length=glm::length(axis);
                if (length<=0 || !std::isfinite(length) ||
                    std::abs(axis.z)>length*1.0e-5) return std::nullopt;
                basis[c]=glm::dvec2(axis.x,axis.y);
            }
        } else {
            // Do not decompose the rotated world matrix: reflection signs
            // and shear can make that decomposition ambiguous. Compose the
            // authored local axis scales, including the owner.
            glm::dvec2 scale(1.0);
            for (auto* node=&transform; node; node=node->get_parent()) {
                const auto& local=node->get_scale();
                if (!std::isfinite(local.x) || !std::isfinite(local.y) ||
                    local.x==0 || local.y==0) return std::nullopt;
                scale*=glm::dvec2(local.x,local.y);
                if (!std::isfinite(scale.x) || !std::isfinite(scale.y) ||
                    scale.x==0 || scale.y==0) return std::nullopt;
            }
            basis=glm::dmat2(glm::dvec2(scale.x,0),glm::dvec2(0,scale.y));
        }

        const double radians=glm::radians(std::remainder(angle,360.0));
        const double co=std::cos(radians), si=std::sin(radians);
        const glm::dmat2 rotation(glm::dvec2(co,si),glm::dvec2(-si,co));
        const glm::dmat2 size(glm::dvec2(w/ppu,0),glm::dvec2(0,h/ppu));
        const glm::dmat2 linear=basis*rotation*size;

        // Pivot is normalized in top-left image coordinates. The centered
        // Y-up quad's pivot is (u-.5,.5-v); subtract that point before
        // scaling/rotation. Offset is in local world units before sprite
        // rotation, with +Y up. UV flips do not move the geometric pivot.
        const glm::dvec2 center=glm::dvec2(model[3].x,model[3].y) +
            basis*glm::dvec2(offset.x,offset.y) +
            linear*glm::dvec2(.5-pivot.x,pivot.y-.5);
        const double determinant=glm::determinant(linear);
        if (!std::isfinite(determinant) || determinant==0 ||
            !planar_detail::representable(center.x) ||
            !planar_detail::representable(center.y)) return std::nullopt;
        for(int c=0;c<2;++c)
            for(int r=0;r<2;++r)
                if (!planar_detail::representable(linear[c][r])) return std::nullopt;
        for(double x : {-.5,.5})
            for(double y : {-.5,.5}) {
                const auto corner=center+linear*glm::dvec2(x,y);
                if (!planar_detail::representable(corner.x) ||
                    !planar_detail::representable(corner.y)) return std::nullopt;
            }

        const auto flip=sprite.get_flip_h()
            ? (sprite.get_flip_v()?SpriteFlip::Both:SpriteFlip::Horizontal)
            : (sprite.get_flip_v()?SpriteFlip::Vertical:SpriteFlip::None);
        return PlanarSprite{linear,center,tint,flip};
    }
} // namespace Salix
