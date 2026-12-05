// Salix/rendering/RealmPlanarView.h
#pragma once
#include <Salix/math/PlanarCameraView.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>

namespace Salix {
    enum class RealmPlanarViewSource {
        SelectedCamera,
        DefaultFraming,
        InvalidSelection,
        InvalidView
    };

    struct RealmPlanarViewResult {
        RealmPlanarViewSource source=RealmPlanarViewSource::InvalidView;
        std::optional<PlanarRenderView> view;
    };

    // Call only after the Engine explicitly chooses a planar sprite pass.
    // A valid stored selection is authoritative; never fall back when its
    // entity/Camera cannot be resolved. Visibility and active flags do
    // not determine selection (same policy as CRI073c).
    // No cached camera pointer, viewport mutation or authored changes.
    inline RealmPlanarViewResult resolve_realm_planar_view(
        Realm& realm,int logical_width,int logical_height,double ppu) {
        if (logical_width<=0 || logical_height<=0 ||
            !std::isfinite(ppu) || ppu<=0) return {};
        const auto id=realm.get_main_camera_entity_id();
        if (id.is_valid()) {
            auto* entity=realm.get_entity_by_id(id);
            auto* camera=entity && !entity->is_purged()
                ? entity->get_element<Camera>() : nullptr;
            if (!camera || camera->get_owner()!=entity)
                return {RealmPlanarViewSource::InvalidSelection,std::nullopt};
            auto view=resolve_planar_camera_view(*camera,logical_width,logical_height);
            if (!view) return {};
            return {RealmPlanarViewSource::SelectedCamera,view};
        }

        // No selected camera: initial framing, world origin at the
        // bottom-left. Do not create or activate a Camera or move Entities.
        const auto initial=make_initial_planar_view({0,0},logical_width,logical_height,ppu);
        if (!initial) return {};
        const glm::dmat2 linear(glm::dvec2(ppu,0),glm::dvec2(0,-ppu));
        const double det=glm::determinant(linear);
        if (!std::isfinite(det) || det==0) return {};
        return {RealmPlanarViewSource::DefaultFraming,
                PlanarRenderView{linear,{0,logical_height},initial->logical_extent}};
    }
}
