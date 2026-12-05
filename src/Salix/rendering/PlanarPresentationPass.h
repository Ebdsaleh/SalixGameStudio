// Salix/rendering/PlanarPresentationPass.h
#pragma once
#include <Salix/core/Core.h>
#include <Salix/math/PlanarDrawablePresentation.h>
#include <Salix/rendering/PlanarSpritePass.h>
#include <Salix/rendering/RealmPlanarView.h>
#include <memory>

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

    // Low-level Engine session setup, not a per-frame operation.
    // SDL acquisition rejects a second acquire or incompatible state.
    // GL validates the current owned context and default draw target.
    SALIX_API bool prepare_planar_window(IRenderer& renderer);

    // Exclusive session ownership on the render thread. Acquire before
    // polling gameplay input, close before changing state or destroying
    // the renderer. No overlapping leases (including direct prepare calls).
    // Restores PPU and ordinary SDL legacy window policy; no target switch.
    class SALIX_API PlanarWindowSession {
    public:
        static std::unique_ptr<PlanarWindowSession> begin(IRenderer& renderer,float ppu);
        ~PlanarWindowSession();
        PlanarWindowSession(const PlanarWindowSession&)=delete;
        PlanarWindowSession& operator=(const PlanarWindowSession&)=delete;
        // Failure leaves the lease available for a retry; caller must
        // not resume legacy rendering until restoration succeeds.
        bool close();
    private:
        explicit PlanarWindowSession(IRenderer& renderer,float previous)
            :renderer_(&renderer),previous_ppu_(previous) {}
        IRenderer* renderer_;
        float previous_ppu_;
        bool acquired_=false;
    };

    struct PlanarWindowSnapshot {
        glm::ivec2 window_extent;
        DrawableFitViewport fit;
    };

    // Measured window-coordinate and physical drawable dimensions.
    // Window targets only. Does not reset scale or bind a framebuffer.
    SALIX_API std::optional<PlanarWindowSnapshot> measure_planar_window(
        IRenderer& renderer,int logical_width,int logical_height);

    struct PlanarWindowPresentation {
        PlanarWindowSnapshot window;
        RealmPlanarPresentationResult presentation;
    };

    inline std::optional<PlanarWindowPresentation> present_planar_window(
        Realm& realm,IRenderer& renderer,int logical_width,int logical_height) {
        auto window=measure_planar_window(renderer,logical_width,logical_height);
        if (!window) return std::nullopt;
        return PlanarWindowPresentation{*window,present_planar_realm(realm,renderer,window->fit)};
    }

    // Map main-window coordinates using the actual successful presentation
    // snapshot, not a re-resolved Camera. Caller must discard snapshots
    // after resize, Realm switch or failed frame; no input event routing.
    inline std::optional<glm::dvec2> planar_window_to_world(
        const PlanarWindowPresentation& frame,const glm::dvec2& window_point) {
        const auto& p=frame.presentation;
        if (!p.camera.view || !p.submission || !p.submission->valid_input)
            return std::nullopt;
        const auto logical=window_to_logical(frame.window.fit,frame.window.window_extent.x,
            frame.window.window_extent.y,window_point);
        if (!logical) return std::nullopt;
        const auto world=logical_to_world(*p.camera.view,*logical);
        if (!std::isfinite(world.x) || !std::isfinite(world.y)) return std::nullopt;
        return world;
    }
}
