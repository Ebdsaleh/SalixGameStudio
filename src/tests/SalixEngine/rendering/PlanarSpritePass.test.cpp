#include <doctest.h>
#include <Salix/rendering/PlanarSpritePass.h>
#include <Salix/assets/AssetManager.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <limits>
#include <vector>

namespace {
    using namespace Salix;
    struct QueueProbe : MockIRenderer {
        std::vector<PlanarSprite> submissions;
        std::vector<ITexture*> textures;
        void draw_planar_sprite(ITexture* texture,const PlanarSprite& sprite,
                                const PlanarRenderView& view) override {
            MockIRenderer::draw_planar_sprite(texture,sprite,view);
            submissions.push_back(sprite);
            textures.push_back(texture);
        }
    };
    struct QueueFixture {
        QueueProbe renderer;
        AssetManager assets;
        Realm realm{"Queue"};
        PlanarRenderView view{glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),
                              {48,32},{96,64}};
        QueueFixture() { assets.initialize(&renderer); renderer.set_pixels_per_unit(10); }
        Sprite2D* add(Entity* owner,int layer,Color color=White,bool loaded=true) {
            auto* sprite=owner->add_element<Sprite2D>();
            REQUIRE(sprite);
            sprite->set_sorting_layer(layer);
            sprite->set_color(color);
            if (loaded) {
                sprite->load_texture(&assets,"cri075b/shared.png");
                REQUIRE(sprite->get_texture());
            }
            return sprite;
        }
        auto submit() { return submit_planar_sprites(realm,renderer,view); }
    };
}

TEST_SUITE("CRI075b") {
    using namespace Salix;
    TEST_CASE("stable layer order preserves both entity and element insertion order") {
        QueueFixture f;
        auto* a=f.realm.create_entity("A");
        auto* b=f.realm.create_entity("B");
        auto* c=f.realm.create_entity("C");
        f.add(a,5,Red);
        f.add(a,-2,Green);
        f.add(b,5,Blue);
        f.add(b,-2,White);
        f.add(c,5,Color{1,0,1,1});
        auto result=f.submit();
        REQUIRE(result.valid_input);
        CHECK(result.submitted==5);
        CHECK(result.rejected==0);
        REQUIRE(f.renderer.submissions.size()==5);
        CHECK(f.renderer.submissions[0].tint==Green);
        CHECK(f.renderer.submissions[1].tint==White);
        CHECK(f.renderer.submissions[2].tint==Red);
        CHECK(f.renderer.submissions[3].tint==Blue);
        CHECK(f.renderer.submissions[4].tint==Color(1,0,1,1));
        CHECK(f.renderer.draw_sprite_call_count==0);
        CHECK(f.renderer.load_texture_calls==1);
    }

    TEST_CASE("hidden and purged entities and invisible sprites are excluded") {
        QueueFixture f;
        auto* shown=f.realm.create_entity("Shown");
        auto* visible=f.add(shown,0);
        f.add(shown,1)->set_visibility(false);
        auto* hidden=f.realm.create_entity("Hidden");
        f.add(hidden,2);
        hidden->set_visible(false);
        auto* purged=f.realm.create_entity("Purged");
        f.add(purged,3);
        purged->purge();
        auto* child=f.realm.create_entity("Visible child");
        child->set_parent(hidden);
        child->get_transform()->set_position(3,0,0);
        f.add(child,4);
        auto result=f.submit();
        CHECK(result.valid_input);
        CHECK(result.rejected==0);
        REQUIRE(result.submitted==2);
        REQUIRE(f.renderer.submissions.size()==2);
        CHECK(f.renderer.textures[0]==visible->get_texture());
        CHECK(f.renderer.submissions[1].world_center==glm::dvec2(3,0));
    }

    TEST_CASE("malformed visible sprites are counted and valid siblings still submit") {
        QueueFixture f;
        auto* a=f.realm.create_entity("Mixed");
        f.add(a,0,White,false);
        f.add(a,1)->set_pivot({-1,0});
        f.add(a,2)->set_owner(nullptr);
        auto* good=f.add(a,3,Blue);
        auto* tilted=f.realm.create_entity("Tilted");
        tilted->get_transform()->set_rotation(20,0,0);
        f.add(tilted,0)->set_use_entity_rotation(true);
        auto result=f.submit();
        CHECK(result.valid_input);
        CHECK(result.rejected==4);
        REQUIRE(result.submitted==1);
        REQUIRE(f.renderer.textures.size()==1);
        CHECK(f.renderer.textures[0]==good->get_texture());
        CHECK(f.renderer.submissions[0].tint==Blue);
    }

    TEST_CASE("each pass refreshes authored geometry and visibility without legacy drawing") {
        QueueFixture f;
        auto* entity=f.realm.create_entity("Moving");
        auto* sprite=f.add(entity,0);
        REQUIRE(f.submit().submitted==1);
        entity->get_transform()->set_position(2,3,0);
        sprite->set_offset({1,-1});
        sprite->set_flip_h(true);
        f.renderer.set_pixels_per_unit(20);
        REQUIRE(f.submit().submitted==1);
        REQUIRE(f.renderer.submissions.size()==2);
        CHECK(f.renderer.submissions[0].world_center==glm::dvec2(0,0));
        CHECK(f.renderer.submissions[1].world_center==glm::dvec2(3,2));
        CHECK(f.renderer.submissions[0].unit_to_world[0].x==doctest::Approx(1.6));
        CHECK(f.renderer.submissions[1].unit_to_world[0].x==doctest::Approx(.8));
        CHECK(f.renderer.submissions[1].flip==SpriteFlip::Horizontal);
        sprite->set_visibility(false);
        CHECK(f.submit().submitted==0);
        CHECK(f.renderer.planar_sprite_calls==2);
        CHECK(f.renderer.draw_sprite_call_count==0);
        CHECK(f.renderer.clear_calls==0);
        CHECK(f.renderer.begin_frame_calls==0);
        CHECK(f.renderer.end_frame_calls==0);
        CHECK(f.renderer.viewport_width==0);
    }

    TEST_CASE("empty realm succeeds but invalid pass inputs do not submit") {
        QueueFixture f;
        CHECK(f.submit().valid_input);
        CHECK(f.submit().submitted==0);
        f.add(f.realm.create_entity("Sprite"),0);
        const auto original=f.view;
        f.view.logical_extent.x=0;
        CHECK_FALSE(f.submit().valid_input);
        f.view=original;
        f.view.logical_offset.y=std::numeric_limits<double>::infinity();
        CHECK_FALSE(f.submit().valid_input);
        f.view=original;
        f.view.world_to_logical_linear=glm::dmat2(0);
        CHECK_FALSE(f.submit().valid_input);
        f.view=original;
        f.renderer.set_pixels_per_unit(0);
        CHECK_FALSE(f.submit().valid_input);
        CHECK(f.renderer.planar_sprite_calls==0);
        CHECK(f.renderer.draw_sprite_call_count==0);
    }
}
