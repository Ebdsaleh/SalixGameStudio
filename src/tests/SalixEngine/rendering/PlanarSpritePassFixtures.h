// Identical authored Realm scenario for both real renderers.
#pragma once
#include <doctest.h>
#include <Salix/rendering/PlanarSpritePass.h>
#include <Salix/assets/AssetManager.h>
#include <filesystem>

namespace Cri075b {
    using namespace Salix;
    template<class Pixel,class Clear>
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
