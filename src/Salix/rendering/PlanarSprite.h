// Salix/rendering/PlanarSprite.h
#pragma once
#include <Salix/math/Color.h>
#include <Salix/math/PlanarCameraView.h>
#include <algorithm>
#include <cmath>
#include <optional>
#include <array>
#include <limits>

namespace Salix {
    // Image flips are independent of world geometry and camera reflection.
    enum class SpriteFlip { None, Horizontal, Vertical, Both };

    // Centered unit quad: X right, Y up, each axis spans [-0.5,0.5].
    // Fully resolved world geometry; no texture dimensions or PPU applied here.
    struct PlanarSprite {
        glm::dmat2 unit_to_world{1.0};
        glm::dvec2 world_center{0.0};
        Color tint{};
        SpriteFlip flip = SpriteFlip::None;
    };

    // Internal shared submission preparation, no backend state.
    namespace planar_detail {
        struct Quad {
            glm::dmat2 linear;
            glm::dvec2 center;
            std::array<glm::dvec2,4> corners;
            Color tint;
            bool flip_x, flip_y;
        };

        inline bool representable(double value) {
            return std::isfinite(value) &&
                std::abs(value) <= (std::numeric_limits<float>::max)();
        }

        inline std::optional<Quad> prepare(const PlanarSprite& sprite,
                                            const PlanarRenderView& view) {
            if (!representable(view.logical_extent.x) ||
                !representable(view.logical_extent.y) ||
                view.logical_extent.x <= 0 || view.logical_extent.y <= 0 ||
                !std::isfinite(glm::determinant(view.world_to_logical_linear)) ||
                glm::determinant(view.world_to_logical_linear) == 0 ||
                !std::isfinite(sprite.tint.r) || !std::isfinite(sprite.tint.g) ||
                !std::isfinite(sprite.tint.b) || !std::isfinite(sprite.tint.a))
                return std::nullopt;
            Quad q{};
            switch (sprite.flip) {
                case SpriteFlip::None: break;
                case SpriteFlip::Horizontal: q.flip_x = true; break;
                case SpriteFlip::Vertical: q.flip_y = true; break;
                case SpriteFlip::Both: q.flip_x = q.flip_y = true; break;
                default: return std::nullopt;
            }
            q.linear = view.world_to_logical_linear * sprite.unit_to_world;
            q.center = world_to_logical(view,sprite.world_center);
            if (!std::isfinite(glm::determinant(q.linear)) ||
                glm::determinant(q.linear) == 0 ||
                !representable(q.center.x) || !representable(q.center.y))
                return std::nullopt;
            for (int i=0;i<2;++i)
                for (int j=0;j<2;++j)
                    if (!representable(q.linear[i][j])) return std::nullopt;

            const glm::dvec2 unit[4] = {{-.5,.5},{.5,.5},{.5,-.5},{-.5,-.5}};
            for (int i=0;i<4;++i) {
                q.corners[i] = q.center + q.linear * unit[i];
                if (!representable(q.corners[i].x) || !representable(q.corners[i].y))
                    return std::nullopt;
            }
            const auto clamp = [](float v) { return (std::clamp)(v,0.0f,1.0f); };
            q.tint = Color{clamp(sprite.tint.r),clamp(sprite.tint.g),
                           clamp(sprite.tint.b),clamp(sprite.tint.a)};
            return q;
        }
    }
} // namespace Salix
