// QA-006 contract: resolve_planar_sprite converts authored Sprite2D plus live Transform into immutable planar world geometry; it does NOT draw, queue, or mutate assets.
// Cri075aFixture supplies one Entity, owned Transform, Sprite2D and a fake texture loader returning a 200x100 descriptor; AssetManager maintains the texture lifetime.
// The tests distinguish full signed affine hierarchy inheritance from rotation-disabled signed axis scaling. Geometry pivots are separate from UV flips and color tint.
#include <doctest.h>
#include <Salix/rendering/PlanarSpriteResolver.h>
#include <Salix/ecs/Entity.h>
#include <Salix/assets/AssetManager.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <limits>
#include <initializer_list>

namespace {
    using namespace Salix;

    class Cri075aTextureRenderer : public MockIRenderer {
    public:
        ITexture* load_texture(const char*) override {
            ++load_texture_calls;
            return new MockITexture(200,100);
        }
    };

    struct Cri075aFixture {
        Cri075aTextureRenderer renderer;
        AssetManager assets;
        Entity owner;
        Sprite2D sprite;
        Cri075aFixture() {
            assets.initialize(&renderer);
            sprite.set_owner(&owner);
            sprite.load_texture(&assets,"cri075a/fixture.png");
            REQUIRE(sprite.get_texture());
        }
        Transform& tr() { return *owner.get_transform(); }
        auto resolve(double ppu=100) {
            return resolve_planar_sprite(sprite,tr(),ppu);
        }
    };

    void expect_xy075(const glm::dvec2& p,double x,double y) {
        CHECK(p.x==doctest::Approx(x).epsilon(.00001));
        CHECK(p.y==doctest::Approx(y).epsilon(.00001));
    }

    glm::dvec2 point075(const PlanarSprite& s,double u,double v) {
        return s.world_center+s.unit_to_world*glm::dvec2(u-.5,.5-v);
    }
}

TEST_SUITE("CRI075a") {
    using namespace Salix;
    // QA-006 teaching: Convert loaded 200x100 pixels using the caller's PPU exactly once; retain XY world anchor, normalized image corners and default flip/tint without issuing draw calls.
    TEST_CASE("resolved default sprite uses loaded dimensions and PPU once") {
        Cri075aFixture f;
        f.tr().set_position(3,4,7);
        auto s=f.resolve();
        REQUIRE(s.has_value());
        expect_xy075(s->world_center,3,4);
        expect_xy075(s->unit_to_world[0],2,0);
        expect_xy075(s->unit_to_world[1],0,1);
        expect_xy075(point075(*s,0,0),2,4.5);
        expect_xy075(point075(*s,1,1),4,3.5);
        CHECK(s->tint==White);
        CHECK(s->flip==SpriteFlip::None);
        auto zoom=f.resolve(50);
        REQUIRE(zoom.has_value());
        expect_xy075(zoom->unit_to_world[0],4,0);
        expect_xy075(zoom->unit_to_world[1],0,2);
        CHECK(f.renderer.planar_sprite_calls==0);
        CHECK(f.renderer.draw_sprite_call_count==0);
        CHECK(f.renderer.load_texture_calls==1);
    }

    // QA-006 teaching: All four normalized top-left pivot extremes must place the selected image corner exactly on the owner's world anchor.
    TEST_CASE("normalized top-left pivot anchors all four image corners") {
        Cri075aFixture f;
        f.tr().set_position(3,4,0);
        for(auto p : {Vector2(0,0),Vector2(1,0),Vector2(0,1),Vector2(1,1)}) {
            f.sprite.set_pivot(p);
            auto s=f.resolve();
            REQUIRE(s.has_value());
            expect_xy075(point075(*s,p.x,p.y),3,4);
            expect_xy075(s->world_center,3+2*(.5-p.x),4+p.y-.5);
        }
    }

    // QA-006 teaching: Local offset acts in local XY before sprite-local rotation; rotating the quad must not rotate the offset or move its pivot unexpectedly.
    TEST_CASE("local offset is not rotated by sprite rotation and pivot stays anchored") {
        Cri075aFixture f;
        f.tr().set_position(3,4,0);
        f.sprite.set_offset({2,-1});
        f.sprite.set_pivot({0,0});
        f.sprite.set_local_rotation(90);
        auto s=f.resolve();
        REQUIRE(s.has_value());
        expect_xy075(s->unit_to_world[0],0,2);
        expect_xy075(s->unit_to_world[1],-1,0);
        expect_xy075(s->world_center,5.5,4);
        expect_xy075(point075(*s,0,0),5,3);
    }

    // QA-006 teaching: Texture flips and color tint modify presentation metadata only: neither may alter the resolved affine basis or geometric center.
    TEST_CASE("image flips and tint do not move an off-center geometric pivot") {
        Cri075aFixture f;
        f.sprite.set_pivot({.25f,.75f});
        f.sprite.set_local_rotation(33);
        auto original=f.resolve();
        REQUIRE(original.has_value());
        f.sprite.set_color(Color{.3f,.4f,.5f,.6f});
        for (int i=0;i<4;++i) {
            f.sprite.set_flip_h((i&1)!=0);
            f.sprite.set_flip_v((i&2)!=0);
            auto s=f.resolve();
            REQUIRE(s.has_value());
            CHECK(s->unit_to_world==original->unit_to_world);
            CHECK(s->world_center==original->world_center);
            CHECK(s->flip==static_cast<SpriteFlip>(i));
            CHECK(s->tint==f.sprite.get_color());
        }
    }

    // QA-006 teaching: With entity rotation enabled, compose ancestor rotation, shear and signed scale and the sprite offset without flattening the negative-determinant basis.
    TEST_CASE("full inheritance retains parent shear signed scale and local offset") {
        Entity parent;
        Cri075aFixture f;
        f.owner.set_parent(&parent);
        parent.get_transform()->set_position(5,7,0);
        parent.get_transform()->set_scale(2,3,1);
        parent.get_transform()->set_rotation(0,0,90);
        f.tr().set_position(1,0,0);
        f.tr().set_rotation(0,0,45);
        f.tr().set_scale(-1,2,1);
        f.sprite.set_use_entity_rotation(true);
        f.sprite.set_offset({1,2});
        f.sprite.set_pivot({0,0});
        auto s=f.resolve();
        REQUIRE(s.has_value());
        // Independent composition: R90 * diag(2,3) * R45 * diag(-1,2).
        const double q=std::sqrt(.5);
        expect_xy075(s->unit_to_world[0],6*q,-4*q);
        expect_xy075(s->unit_to_world[1],-6*q,-4*q);
        expect_xy075(point075(*s,0,0),5-9*q,9-10*q);
        CHECK(glm::determinant(s->unit_to_world)<0);
        CHECK(s->flip==SpriteFlip::None);
    }

    // QA-006 teaching: With entity rotation disabled, inherit world anchor and signed per-axis scale products, but ignore parent/entity rotation and shear; enabling rotation on a tilted transform must reject.
    TEST_CASE("rotation-disabled mode inherits anchor and signed scale but ignores parent and entity rotation") {
        Entity parent;
        Cri075aFixture f;
        f.owner.set_parent(&parent);
        parent.get_transform()->set_position(5,7,0);
        parent.get_transform()->set_rotation(0,0,90);
        parent.get_transform()->set_scale(2,3,1);
        f.tr().set_position(1,0,0);
        f.tr().set_rotation(20,30,45);
        f.tr().set_scale(-2,4,1);
        f.sprite.set_offset({1,2});
        auto s=f.resolve();
        REQUIRE(s.has_value());
        // World anchor (5,9), signed local XY products (-4,12).
        expect_xy075(s->world_center,1,33);
        expect_xy075(s->unit_to_world[0],-8,0);
        expect_xy075(s->unit_to_world[1],0,12);
        f.sprite.set_use_entity_rotation(true);
        CHECK_FALSE(f.resolve().has_value());
    }

    // QA-006 teaching: Reject missing/zero/negative texture dimensions and nonfinite/nonpositive/subnormal density before producing a drawable sprite.
    TEST_CASE("missing or invalid texture and density reject geometry") {
        Cri075aFixture f;
        const auto nan=std::numeric_limits<double>::quiet_NaN();
        for (double ppu : {0.0,-1.0,nan,std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::min()})
            CHECK_FALSE(f.resolve(ppu).has_value());
        auto* texture=dynamic_cast<MockITexture*>(f.sprite.get_texture());
        REQUIRE(texture);
        texture->set_dimensions(0,100);
        CHECK_FALSE(f.resolve().has_value());
        texture->set_dimensions(200,-1);
        CHECK_FALSE(f.resolve().has_value());
        f.sprite.load_texture(&f.assets,"");
        CHECK_FALSE(f.resolve().has_value());
    }

    // QA-006 teaching: Out-of-range/nonfinite pivot, offset, local angle, tint, pose and degenerate full-affine scale each invalidate geometry rather than silently clamping.
    TEST_CASE("invalid pivot offset rotation tint and world pose are rejected") {
        Cri075aFixture f;
        const float nan=std::numeric_limits<float>::quiet_NaN();
        f.sprite.set_pivot({-1,0});
        CHECK_FALSE(f.resolve().has_value());
        f.sprite.set_pivot({.5f,1.1f});
        CHECK_FALSE(f.resolve().has_value());
        f.sprite.set_pivot({nan,0});
        CHECK_FALSE(f.resolve().has_value());
        f.sprite.set_pivot({.5f,.5f});
        f.sprite.set_offset({0,nan});
        CHECK_FALSE(f.resolve().has_value());
        f.sprite.set_offset({0,0});
        f.sprite.set_local_rotation(nan);
        CHECK_FALSE(f.resolve().has_value());
        f.sprite.set_local_rotation(0);
        f.sprite.set_color(Color{1,1,1,nan});
        CHECK_FALSE(f.resolve().has_value());
        f.sprite.set_color(White);
        f.tr().set_position(nan,0,0);
        CHECK_FALSE(f.resolve().has_value());
        f.tr().set_position(0,0,0);
        f.sprite.set_use_entity_rotation(true);
        f.tr().set_scale(0,1,1);
        CHECK_FALSE(f.resolve().has_value());
    }

    // QA-006 teaching: An earlier resolved PlanarSprite remains an independent snapshot after Transform edits; renderer receives only the new value and borrowed cached texture pointer.
    TEST_CASE("resolved values are immutable snapshots consumed by common renderer") {
        Cri075aFixture f;
        auto a=f.resolve();
        REQUIRE(a.has_value());
        f.tr().set_position(1,2,0);
        f.sprite.set_offset({3,4});
        auto b=f.resolve();
        REQUIRE(b.has_value());
        expect_xy075(a->world_center,0,0);
        expect_xy075(b->world_center,4,6);
        const PlanarRenderView view{glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),
                                     {50,50},{100,100}};
        IRenderer* renderer=&f.renderer;
        renderer->draw_planar_sprite(f.sprite.get_texture(),*b,view);
        CHECK(f.renderer.planar_sprite_calls==1);
        CHECK(f.renderer.draw_sprite_call_count==0);
        CHECK(f.renderer.last_planar_sprite.world_center==b->world_center);
        CHECK(f.renderer.last_texture==f.sprite.get_texture());
        auto prepared=planar_detail::prepare(*b,view);
        REQUIRE(prepared.has_value());
        expect_xy075(prepared->center,90,-10);
    }
}

TEST_SUITE("CRI077b") {
    using namespace Salix;
    // QA-006 teaching: Rotation-disabled mode multiplies independently authored XY scale before sprite-local rotation while retaining the top-left pivot; UV flips do not move geometry.
    TEST_CASE("independent scale applies before sprite-local rotation and preserves top-left pivot") {
        Cri075aFixture f;
        f.tr().set_position(3,4,0);
        f.tr().set_rotation(20,30,45);
        f.tr().set_scale(2,-3,1);
        f.sprite.set_use_entity_rotation(false);
        f.sprite.set_local_rotation(90);
        f.sprite.set_offset({1,-2});
        f.sprite.set_pivot({0,0});
        auto s=f.resolve();
        REQUIRE(s.has_value());
        expect_xy075(s->unit_to_world[0],0,-6);
        expect_xy075(s->unit_to_world[1],-2,0);
        expect_xy075(s->world_center,6,7);
        expect_xy075(point075(*s,0,0),5,10);
        CHECK(glm::determinant(s->unit_to_world)<0);
        f.sprite.set_flip_h(true);
        f.sprite.set_flip_v(true);
        auto flipped=f.resolve();
        REQUIRE(flipped.has_value());
        CHECK(flipped->unit_to_world==s->unit_to_world);
        CHECK(flipped->world_center==s->world_center);
        CHECK(flipped->flip==SpriteFlip::Both);
    }

    // QA-006 teaching: Signed XY scale is multiplied through all ancestors and freshly resolved on each call, without accidentally inheriting rotational shear.
    TEST_CASE("signed scale multiplies across all ancestors and refreshes without shear") {
        Entity grandparent;
        Entity parent;
        Cri075aFixture f;
        parent.set_parent(&grandparent);
        f.owner.set_parent(&parent);
        grandparent.get_transform()->set_scale(-2,3,1);
        grandparent.get_transform()->set_rotation(0,0,90);
        parent.get_transform()->set_scale(-3,2,1);
        parent.get_transform()->set_rotation(0,0,35);
        f.tr().set_scale(.5f,-2,1);
        f.tr().set_rotation(0,0,25);
        auto a=f.resolve();
        REQUIRE(a.has_value());
        expect_xy075(a->unit_to_world[0],6,0);
        expect_xy075(a->unit_to_world[1],0,-12);
        expect_xy075(a->world_center,0,0);
        grandparent.get_transform()->set_scale(4,3,1);
        auto b=f.resolve();
        REQUIRE(b.has_value());
        expect_xy075(b->unit_to_world[0],-12,0);
        expect_xy075(b->unit_to_world[1],0,-12);
        expect_xy075(a->unit_to_world[0],6,0);
        CHECK(glm::determinant(a->unit_to_world)<0);
        CHECK(glm::determinant(b->unit_to_world)>0);
    }

    // QA-006 teaching: Zero/nonfinite XY ancestor scale invalidates geometry, but Z-only scale zero and negative XY reflection are allowed for a purely planar sprite.
    TEST_CASE("rotation-disabled mode rejects degenerate and nonfinite XY scales") {
        Entity parent;
        Cri075aFixture f;
        f.owner.set_parent(&parent);
        f.sprite.set_use_entity_rotation(false);
        f.tr().set_scale(0,1,1);
        CHECK_FALSE(f.resolve().has_value());
        f.tr().set_scale(1,1,1);
        parent.get_transform()->set_scale(1,0,1);
        CHECK_FALSE(f.resolve().has_value());
        parent.get_transform()->set_scale(std::numeric_limits<float>::infinity(),1,1);
        CHECK_FALSE(f.resolve().has_value());
        parent.get_transform()->set_scale(1,1,1);
        f.tr().set_scale(1,1,0);
        REQUIRE(f.resolve().has_value()); // Z scale is not planar geometry.
        f.tr().set_scale(-1,1,1);
        REQUIRE(f.resolve().has_value());
    }
}
