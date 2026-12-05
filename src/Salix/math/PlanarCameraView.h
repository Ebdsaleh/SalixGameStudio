// Salix/math/PlanarCameraView.h
#pragma once
#include <Salix/ecs/Camera.h>
#include <Salix/math/PlanarPresentation.h>

namespace Salix {

    // Resolved world XY -> continuous logical canvas (+Y down).
    // Valid instances come from resolve_planar_camera_view. No borrowed
    // camera, texture density, drawable viewport or backend state.
    struct PlanarRenderView {
        glm::dmat2 world_to_logical_linear;
        glm::dvec2 logical_offset;
        glm::dvec2 logical_extent;
    };

    // Geometry only, not a clipping test. Caller supplies a valid view.
    inline glm::dvec2 world_to_logical(const PlanarRenderView& view,
                                       const glm::dvec2& world) {
        return view.world_to_logical_linear * world + view.logical_offset;
    }

    inline glm::dvec2 logical_to_world(const PlanarRenderView& view,
                                       const glm::dvec2& logical) {
        return glm::inverse(view.world_to_logical_linear) * (logical - view.logical_offset);
    }

    // Only for a pass already explicitly chosen as planar. Orthographic
    // mode alone does not select that pass. Use the real Camera's view
    // (including parent rotation and position) and authored vertical
    // extent, with the supplied logical canvas as the aspect authority.
    // Do not set the Camera's viewport or change its projection cache.
    // Either normal to XY is supported, including the reflected view
    // from +Z versus -Z. Tilted spatial views must use a spatial pass.
    // Z, near/far clipping and depth ordering are not applied to XY
    // geometry; require finite, ordered authored clip planes nonetheless.
    inline std::optional<PlanarRenderView> resolve_planar_camera_view(
        Camera& camera, int logical_width, int logical_height) {
        if (logical_width <= 0 || logical_height <= 0 ||
            !camera.get_transform() ||
            camera.get_projection_mode() != ProjectionMode::Orthographic)
            return std::nullopt;

        const double height = camera.get_orthographic_size();
        const double near_clip = camera.get_near_clip();
        const double far_clip = camera.get_far_clip();
        if (!std::isfinite(height) || height <= 0.0 ||
            !std::isfinite(near_clip) || !std::isfinite(far_clip) ||
            far_clip <= near_clip) return std::nullopt;

        const glm::dmat4 view(camera.get_view_matrix());
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
                if (!std::isfinite(view[c][r])) return std::nullopt;

        constexpr double tolerance = 1.0e-5;
        // A genuine XY-aligned camera has no depth contribution from XY
        // and no Z contribution to its horizontal or vertical view axes.
        if (std::abs(view[0][2]) > tolerance ||
            std::abs(view[1][2]) > tolerance ||
            std::abs(view[2][0]) > tolerance ||
            std::abs(view[2][1]) > tolerance ||
            std::abs(std::abs(view[2][2]) - 1.0) > tolerance)
            return std::nullopt;

        const glm::dvec2 right(view[0][0], view[1][0]);
        const glm::dvec2 up(view[0][1], view[1][1]);
        if (std::abs(glm::dot(right,right) - 1.0) > tolerance ||
            std::abs(glm::dot(up,up) - 1.0) > tolerance ||
            std::abs(glm::dot(right,up)) > tolerance)
            return std::nullopt;

        const glm::dvec2 extent(logical_width, logical_height);
        const double scale = extent.y / height;
        const glm::dmat2 linear(
            glm::dvec2(right.x, -up.x) * scale,
            glm::dvec2(right.y, -up.y) * scale);
        const glm::dvec2 offset = extent * 0.5 +
            glm::dvec2(view[3][0], -view[3][1]) * scale;
        if (!std::isfinite(offset.x) || !std::isfinite(offset.y) ||
            !std::isfinite(glm::determinant(linear)) ||
            glm::determinant(linear) == 0.0) return std::nullopt;
        return PlanarRenderView{linear, offset, extent};
    }

} // namespace Salix
