// Test infrastructure: Authored-geometry pixel fixtures shared by native backends. Both helpers construct
// their own in-memory Realm/Camera/AssetManager and drive real render APIs, while callers provide image
// files and readback callbacks.

// Identical authored Realm scenario for both real renderers.
#pragma once
#include <doctest.h>
#include <Salix/rendering/PlanarSpritePass.h>
#include <Salix/assets/AssetManager.h>
#include <filesystem>

namespace Cri075b {
    using namespace Salix;
    template<class Pixel,class Clear>
    // Creates multiple authored sprites with layers, transforms, visibility and tint to verify pass
    // submission and blending in real renderer output.
    void authored_pass(IRenderer& renderer,const std::filesystem::path& image,
                       int w,int h,Pixel pixel,Clear clear) {
        AssetManager assets;
        assets.initialize(&renderer);
        Realm realm("Native planar queue");
        renderer.set_pixels_per_unit(10);
        Entity rig;
        Camera camera;
        camera.set_owner(&rig);
        camera.set_projection_mode(ProjectionMode::Orthographic);
        camera.set_orthographic_size(h/10.0f);
        rig.get_transform()->set_position(0,0,10);
        const auto view=resolve_planar_camera_view(camera,w,h);
        REQUIRE(view.has_value());

        const auto add=[&](const char* name,int layer) {
            auto* owner=realm.create_entity(name);
            owner->get_transform()->set_position(-1.2f,-1.2f,0);
            owner->get_transform()->set_scale(3,3,1);
            auto* sprite=owner->add_element<Sprite2D>();
            REQUIRE(sprite);
            sprite->load_texture(&assets,image.string());
            REQUIRE(sprite->get_texture());
            REQUIRE(sprite->get_texture_width()==8);
            REQUIRE(sprite->get_texture_height()==8);
            sprite->set_use_entity_rotation(true);
            sprite->set_pivot({0,0});
            sprite->set_local_rotation(90);
            sprite->set_flip_h(true);
            sprite->set_sorting_layer(layer);
            return sprite;
        };
        auto* front=add("Front inserted first",5);
        const int x=w/2,y=h/2;
        auto first=submit_planar_sprites(realm,renderer,*view);
        REQUIRE(first.valid_input);
        REQUIRE(first.submitted==1);
        CHECK(first.rejected==0);
        // Top-left anchor at world (-1.2,-1.2), +90 degrees, UV H flip.
        pixel(x-6,y-6,255,0,0,1);
        pixel(x+6,y-6,0,0,255,1);
        pixel(x-6,y+6,0,255,0,1);
        pixel(x+6,y+6,255,255,255,1);
        pixel(x-16,y,0,0,0,0);
        clear();

        auto* back=add("Back inserted second",-3);
        front->set_color(Color{0,0,1,.5f});
        back->set_color(Color{1,0,0,1});
        REQUIRE(submit_planar_sprites(realm,renderer,*view).submitted==2);
        pixel(x+6,y+6,127,0,128,2);
        clear();

        // Equal layers revert to traversal order (back drawn last).
        back->set_sorting_layer(5);
        REQUIRE(submit_planar_sprites(realm,renderer,*view).submitted==2);
        pixel(x+6,y+6,255,0,0,1);
        clear();
        back->set_visibility(false);
        REQUIRE(submit_planar_sprites(realm,renderer,*view).submitted==1);
        pixel(x+6,y+6,0,0,128,2);
    }
}

namespace Cri077b {
    using namespace Salix;
    template<class Pixel,class Clear>
    // Builds parent-child authored sprites and varies signed scales to distinguish inherited reflection
    // from rotation and UV flips in the final pixels.
    void signed_scale_pixels(IRenderer& renderer,const std::filesystem::path& image,
                             int w,int h,Pixel pixel,Clear clear) {
        AssetManager assets;
        assets.initialize(&renderer);
        Realm realm("Signed scale");
        renderer.set_pixels_per_unit(10);
        const PlanarRenderView view{glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),
                                    {w/2,h/2},{w,h}};
        auto* parent=realm.create_entity("Parent");
        auto* child=realm.create_entity("Child");
        child->set_parent(parent);
        parent->get_transform()->set_scale(2,2,1);
        parent->get_transform()->set_rotation(0,0,90);
        child->get_transform()->set_scale(-1.5f,1.5f,1);
        child->get_transform()->set_rotation(0,0,30);
        auto* sprite=child->add_element<Sprite2D>();
        REQUIRE(sprite);
        sprite->load_texture(&assets,image.string());
        REQUIRE(sprite->get_texture());
        REQUIRE(sprite->get_texture_width()==8);
        REQUIRE(sprite->get_texture_height()==8);
        sprite->set_use_entity_rotation(false);
        const int x=w/2,y=h/2;
        auto draw=[&] {
            clear();
            const auto result=submit_planar_sprites(realm,renderer,view);
            REQUIRE(result.valid_input);
            REQUIRE(result.submitted==1);
            CHECK(result.rejected==0);
        };
        // 24x24 world-aligned pixels, reflected X by signed scale.
        draw();
        pixel(x-6,y-6,0,255,0,1);
        pixel(x+6,y-6,255,0,0,1);
        pixel(x-6,y+6,255,255,255,1);
        pixel(x+6,y+6,0,0,255,1);
        pixel(x-16,y,0,0,0,0);
        // UV flip is independent of geometric reflection.
        sprite->set_flip_h(true);
        draw();
        pixel(x-6,y-6,255,0,0,1);
        pixel(x+6,y+6,255,255,255,1);
        sprite->set_flip_h(false);
        // Parent scale update cancels X reflection and changes Y size.
        parent->get_transform()->set_scale(-2,1,1);
        draw();
        pixel(x-6,y-3,255,0,0,1);
        pixel(x+6,y+3,255,255,255,1);
        pixel(x,y-9,0,0,0,0);
        pixel(x,y+9,0,0,0,0);
    }
}
