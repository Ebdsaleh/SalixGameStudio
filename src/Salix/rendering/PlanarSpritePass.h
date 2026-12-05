// Salix/rendering/PlanarSpritePass.h
#pragma once
#include <Salix/rendering/PlanarSpriteResolver.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <algorithm>
#include <cstddef>
#include <vector>

namespace Salix {
    struct PlanarSpritePassResult {
        bool valid_input = false;
        std::size_t submitted = 0;
        std::size_t rejected = 0;
    };

    // Explicit sprite-only pass. Caller chooses the pass and establishes
    // the matching native drawing region and live texture ownership.
    // Call synchronously on the render thread; Realm and asset cache must
    // remain alive and unmodified throughout. No queue escapes this call.
    // No virtual Element render callbacks, camera lookup, clear, begin/end
    // frame or viewport changes. Other renderables remain a separate path.
    // "submitted" counts calls, not successful native rasterization.
    inline PlanarSpritePassResult submit_planar_sprites(
        Realm& realm, IRenderer& renderer, const PlanarRenderView& view) {
        PlanarSpritePassResult result;
        const double ppu=renderer.get_pixels_per_unit();
        if (!std::isfinite(ppu) || ppu<=0 ||
            !planar_detail::representable(view.logical_extent.x) ||
            !planar_detail::representable(view.logical_extent.y) ||
            view.logical_extent.x<=0 || view.logical_extent.y<=0 ||
            !planar_detail::representable(view.logical_offset.x) ||
            !planar_detail::representable(view.logical_offset.y))
            return result;
        for(int c=0;c<2;++c)
            for(int r=0;r<2;++r)
                if (!std::isfinite(view.world_to_logical_linear[c][r]))
                    return result;
        const double det=glm::determinant(view.world_to_logical_linear);
        if (!std::isfinite(det) || det==0) return result;
        result.valid_input=true;

        struct Job {
            ITexture* texture;
            PlanarSprite sprite;
            int layer;
        };
        std::vector<Job> jobs;
        // Flat Realm insertion order, then Element insertion order.
        // No recursive traversal or inherited visibility policy.
        for(auto* entity : realm.get_entities()) {
            if (!entity || entity->is_purged() || !entity->is_visible()) continue;
            auto* transform=entity->get_transform();
            for(auto* element : entity->get_elements_by_type_name("Sprite2D")) {
                auto* sprite=dynamic_cast<Sprite2D*>(element);
                if (!sprite || !sprite->is_visible()) continue;
                if (!transform || sprite->get_owner()!=entity) {
                    ++result.rejected;
                    continue;
                }
                auto resolved=resolve_planar_sprite(*sprite,*transform,ppu);
                if (!resolved || !planar_detail::prepare(*resolved,view)) {
                    ++result.rejected;
                    continue;
                }
                jobs.push_back({sprite->get_texture(),*resolved,sprite->get_sorting_layer()});
            }
        }
        std::stable_sort(jobs.begin(),jobs.end(),[](const Job& a,const Job& b){
            return a.layer<b.layer;
        });
        for(const auto& job : jobs) {
            renderer.draw_planar_sprite(job.texture,job.sprite,view);
            ++result.submitted;
        }
        return result;
    }
} // namespace Salix
