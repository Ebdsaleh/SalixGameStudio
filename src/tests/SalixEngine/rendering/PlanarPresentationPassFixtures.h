#pragma once
#include <doctest.h>
#include <Salix/rendering/PlanarPresentationPass.h>
#include <Salix/assets/AssetManager.h>
#include <filesystem>

namespace Cri076c {
    using namespace Salix;
    struct AuthoredPass {
        AssetManager assets;
        Realm realm{"Fit presentation"};
        PlanarRenderView view{glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),
                              {16,32},{32,64}};
        AuthoredPass(IRenderer& renderer,const std::filesystem::path& path) {
            renderer.set_pixels_per_unit(10);
            assets.initialize(&renderer);
            auto* owner=realm.create_entity("Full canvas sprite");
            owner->get_transform()->set_scale(4,8,1);
            auto* sprite=owner->add_element<Sprite2D>();
            REQUIRE(sprite);
            sprite->load_texture(&assets,path.string());
            REQUIRE(sprite->get_texture());
            REQUIRE(sprite->get_texture_width()==8);
            REQUIRE(sprite->get_texture_height()==8);
            sprite->set_use_entity_rotation(true);
        }
    };

    template<class Pixel>
    void expect_pixels(const DrawableFitViewport& fit,Pixel pixel) {
        const int x=fit.origin.x,y=fit.origin.y,w=fit.extent.x,h=fit.extent.y;
        REQUIRE(x>0);
        pixel(x+w/4,y+h/4,255,0,0,2);
        pixel(x+3*w/4,y+h/4,0,255,0,2);
        pixel(x+w/4,y+3*h/4,0,0,255,2);
        pixel(x+3*w/4,y+3*h/4,255,255,255,2);
        pixel(x-1,y+h/2,0,0,0,0);
        pixel(x+w,y+h/2,0,0,0,0);
    }
}
