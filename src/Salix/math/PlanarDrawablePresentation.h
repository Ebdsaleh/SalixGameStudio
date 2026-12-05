// Salix/math/PlanarDrawablePresentation.h
#pragma once
#include <Salix/math/PlanarCameraView.h>
#include <cstdint>

namespace Salix {
    // Integer Fit rectangle in top-left drawable coordinates. The logical
    // canvas is unchanged by resizing; native rasterization may round its
    // two effective scale factors differently by a fraction of a pixel.
    // Use the factory; mapping helpers assume a valid, unchanged snapshot.
    struct DrawableFitViewport {
        glm::ivec2 logical_extent;
        glm::ivec2 drawable_extent;
        glm::ivec2 origin;
        glm::ivec2 extent;
    };

    inline std::optional<DrawableFitViewport> make_drawable_fit_viewport(
        int lw,int lh,int dw,int dh) {
        if (lw<=0 || lh<=0 || dw<=0 || dh<=0) return std::nullopt;
        // Exact integer aspect comparison and nearest-integer rounding,
        // ties up. Products of positive 32-bit dimensions fit int64_t.
        const auto x=static_cast<std::int64_t>(dw)*lh;
        const auto y=static_cast<std::int64_t>(dh)*lw;
        int w=dw,h=dh;
        if (x<=y)
            h=static_cast<int>((x+lw/2)/lw);
        else
            w=static_cast<int>((y+lh/2)/lh);
        // Do not invent a one-pixel rectangle for an unrepresentable fit.
        if (w<=0 || h<=0 || w>dw || h>dh) return std::nullopt;
        // Any odd leftover pixel belongs to the right/bottom bar.
        return DrawableFitViewport{{lw,lh},{dw,dh},{(dw-w)/2,(dh-h)/2},{w,h}};
    }

    inline glm::dvec2 drawable_fit_scale(const DrawableFitViewport& fit) {
        return glm::dvec2(fit.extent)/glm::dvec2(fit.logical_extent);
    }

    inline glm::ivec2 drawable_fit_gl_origin(const DrawableFitViewport& fit) {
        return {fit.origin.x,fit.drawable_extent.y-fit.origin.y-fit.extent.y};
    }

    inline glm::dvec2 logical_to_drawable(const DrawableFitViewport& fit,
                                         const glm::dvec2& logical) {
        return glm::dvec2(fit.origin)+logical*drawable_fit_scale(fit);
    }

    inline std::optional<glm::dvec2> drawable_to_logical(
        const DrawableFitViewport& fit,const glm::dvec2& drawable) {
        if (!std::isfinite(drawable.x) || !std::isfinite(drawable.y))
            return std::nullopt;
        const auto local=drawable-glm::dvec2(fit.origin);
        if (local.x<0 || local.y<0 || local.x>=fit.extent.x || local.y>=fit.extent.y)
            return std::nullopt;
        const auto logical=local/drawable_fit_scale(fit);
        if (logical.x>=fit.logical_extent.x || logical.y>=fit.logical_extent.y)
            return std::nullopt;
        return logical;
    }

    // Input from a window whose coordinate dimensions differ from its
    // drawable size (e.g. high DPI). Pass actual window-coordinate size,
    // not a guessed DPI percentage. Reject window edges and Fit bars.
    inline std::optional<glm::dvec2> window_to_logical(
        const DrawableFitViewport& fit,int window_width,int window_height,
        const glm::dvec2& window) {
        if (window_width<=0 || window_height<=0 ||
            !std::isfinite(window.x) || !std::isfinite(window.y) ||
            window.x<0 || window.y<0 ||
            window.x>=window_width || window.y>=window_height)
            return std::nullopt;
        return drawable_to_logical(fit,window*
            (glm::dvec2(fit.drawable_extent)/glm::dvec2(window_width,window_height)));
    }

    // Adapt the accepted logical Camera view for the existing matched-
    // region renderer contract. Native viewport owns the origin; this
    // view is region-local, in drawable pixels, with no second offset.
    // Keep the original logical view for input and game coordinates.
    inline std::optional<PlanarRenderView> make_drawable_planar_view(
        const DrawableFitViewport& fit,const PlanarRenderView& logical) {
        if (logical.logical_extent!=glm::dvec2(fit.logical_extent))
            return std::nullopt;
        const auto scale=drawable_fit_scale(fit);
        const glm::dmat2 linear(logical.world_to_logical_linear[0]*scale,
                                logical.world_to_logical_linear[1]*scale);
        const auto offset=logical.logical_offset*scale;
        const auto det=glm::determinant(linear);
        if (!std::isfinite(det) || det==0 ||
            !std::isfinite(offset.x) || !std::isfinite(offset.y))
            return std::nullopt;
        return PlanarRenderView{linear,offset,glm::dvec2(fit.extent)};
    }
} // namespace Salix
