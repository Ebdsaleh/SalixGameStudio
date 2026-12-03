// Salix/math/PlanarPresentation.h
#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <optional>

namespace Salix {

    // Continuous drawable coordinates, origin top-left, +Y down.
    // Create with make_fit_viewport. Backend integer viewport rounding
    // and OS-window-to-drawable DPI conversion are separate concerns.
    struct FitViewport {
        glm::dvec2 origin;
        glm::dvec2 extent;
        double scale;
    };

    inline std::optional<FitViewport> make_fit_viewport(
        int logical_width, int logical_height,
        int drawable_width, int drawable_height) {
        if (logical_width <= 0 || logical_height <= 0 ||
            drawable_width <= 0 || drawable_height <= 0) return std::nullopt;

        const glm::dvec2 logical(logical_width, logical_height);
        const glm::dvec2 drawable(drawable_width, drawable_height);
        const double scale = (std::min)(drawable.x / logical.x, drawable.y / logical.y);
        const glm::dvec2 extent = logical * scale;
        return FitViewport{(drawable - extent) * 0.5, extent, scale};
    }

    // Pure geometric mapping: intentionally permits coordinates outside
    // the canvas and on its continuous boundaries.
    inline glm::dvec2 logical_to_drawable(const FitViewport& viewport,
                                           const glm::dvec2& logical) {
        return viewport.origin + logical * viewport.scale;
    }

    // Input mapping rejects bars and the half-open right/bottom edges.
    // The caller supplies drawable coordinates, not OS window coordinates.
    inline std::optional<glm::dvec2> drawable_to_logical(
        const FitViewport& viewport, const glm::dvec2& drawable) {
        if (!std::isfinite(drawable.x) || !std::isfinite(drawable.y))
            return std::nullopt;
        const glm::dvec2 relative = drawable - viewport.origin;
        if (relative.x < 0.0 || relative.y < 0.0 ||
            relative.x >= viewport.extent.x || relative.y >= viewport.extent.y)
            return std::nullopt;
        return relative / viewport.scale;
    }

    // Axis-aligned XY orthographic view. World is +Y up; logical screen
    // is +Y down. Center/extent are in world units, not drawable pixels.
    // After initialization, view extent is independent of texture PPU.
    struct PlanarView {
        glm::dvec2 center;
        glm::dvec2 world_extent;
        glm::dvec2 logical_extent;
    };

    // Initial framing only: a world point is placed at the bottom-left
    // of the visible canvas. This does not relocate the world's origin.
    inline std::optional<PlanarView> make_initial_planar_view(
        const glm::dvec2& bottom_left, int logical_width, int logical_height,
        double pixels_per_unit) {
        if (logical_width <= 0 || logical_height <= 0 ||
            !std::isfinite(pixels_per_unit) || pixels_per_unit <= 0.0 ||
            !std::isfinite(bottom_left.x) || !std::isfinite(bottom_left.y))
            return std::nullopt;
        const glm::dvec2 logical(logical_width, logical_height);
        const glm::dvec2 extent = logical / pixels_per_unit;
        const glm::dvec2 center = bottom_left + extent * 0.5;
        if (!std::isfinite(extent.x) || !std::isfinite(extent.y) ||
            extent.x <= 0.0 || extent.y <= 0.0 ||
            !std::isfinite(center.x) || !std::isfinite(center.y))
            return std::nullopt;
        return PlanarView{center, extent, logical};
    }

    // The following mappings require a valid view (finite center and
    // positive finite extents). They are geometric, not clipping tests.
    inline glm::dvec2 world_to_logical(const PlanarView& view,
                                       const glm::dvec2& world) {
        const glm::dvec2 centered = (world - view.center) / view.world_extent;
        return glm::dvec2(0.5 + centered.x, 0.5 - centered.y) * view.logical_extent;
    }

    inline glm::dvec2 logical_to_world(const PlanarView& view,
                                       const glm::dvec2& logical) {
        const glm::dvec2 normalized = logical / view.logical_extent;
        return view.center + glm::dvec2(normalized.x - 0.5, 0.5 - normalized.y)
            * view.world_extent;
    }

} // namespace Salix
