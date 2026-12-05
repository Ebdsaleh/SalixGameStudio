// Salix/rendering/PlanarPresentationPass.h
#pragma once
#include <Salix/core/Core.h>
#include <Salix/math/PlanarDrawablePresentation.h>
#include <Salix/rendering/PlanarSpritePass.h>
#include <Salix/rendering/RealmPlanarView.h>

namespace Salix {
    // Explicit, synchronous Engine operation on the caller-selected target.
    // Requires exclusive rendering of that target for the duration, live
    // same-renderer assets and an ordinary compatible native draw pass.
    // Clears the entire target color to opaque black, then draws the
    // Sprite2D queue in the fitted region. Restores touched native state
    // before returning; does not present, bind another target or run GUI.
    // SDL: window target, logical size disabled, unit scale required.
    // GL: current renderer context, window or ordinary color-attachment-0 FBO.
    // nullopt means unsupported/invalid setup or SDL restoration failure;
    // it is not a promise to roll back pixels already submitted.
    SALIX_API std::optional<PlanarSpritePassResult> present_planar_sprites(
        Realm& realm, IRenderer& renderer, const DrawableFitViewport& fit,
        const PlanarRenderView& logical_view);

    struct RealmPlanarPresentationResult {
        RealmPlanarViewResult camera;
        std::optional<PlanarSpritePassResult> submission;
    };

    // Explicit planar path only. Invalid camera selection/view is reported
    // without calling the destructive presentation operation. The logical
    // view is returned by value for input mapping; submission absence also
    // covers native setup rejection. No automatic legacy/spatial fallback.
    inline RealmPlanarPresentationResult present_planar_realm(
        Realm& realm,IRenderer& renderer,const DrawableFitViewport& fit) {
        auto camera=resolve_realm_planar_view(realm,fit.logical_extent.x,
            fit.logical_extent.y,renderer.get_pixels_per_unit());
        if (!camera.view) return {camera,std::nullopt};
        return {camera,present_planar_sprites(realm,renderer,fit,*camera.view)};
    }
}
