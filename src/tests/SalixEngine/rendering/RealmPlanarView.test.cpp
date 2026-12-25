// Contract: RealmPlanarView.h resolves a value mapping for an explicitly chosen planar pass; these are mapping and eligibility tests, not renderer-backend or pixel tests.
// RealmViewFixture owns the Realm, which owns its Entity, Camera and Transform; owner/camera are borrowed. Creating the Camera neither selects it by ID nor activates it.
// Invalid-selection checks also exercise the inline PlanarPresentationPass.h wrapper with a mock. The final case owns a separate Realm and directly tests the PlanarSpritePass.h eligibility predicate.
#include <doctest.h>
#include <Salix/rendering/PlanarPresentationPass.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <limits>

namespace {
    using namespace Salix;
    struct RealmViewFixture {
        Realm realm{"Planar selection"};
        Entity* owner=realm.create_entity("MainCamera");
        Camera* camera=owner->add_element<Camera>();
        RealmViewFixture() {
            REQUIRE(camera);
            camera->set_projection_mode(ProjectionMode::Orthographic);
            camera->set_orthographic_size(4.8f);
            owner->get_transform()->set_position(1,2,10);
        }
        void select() { realm.set_main_camera_entity(owner->get_id()); }
        auto resolve(double ppu=100) { return resolve_realm_planar_view(realm,640,480,ppu); }
    };
    void check_point076d(const glm::dvec2& p,double x,double y) {
        CHECK(p.x==doctest::Approx(x).epsilon(1e-5));
        CHECK(p.y==doctest::Approx(y).epsilon(1e-5));
    }
}
TEST_SUITE("CRI076d") {
    using namespace Salix;
    // An unselected Camera is still present in the fixture: default framing must depend on selection, not Camera existence. Check bottom-left world origin, Y-down logical pixels, negative coordinates and inverse mapping; selection stays invalid, active camera null and entity count one.
    TEST_CASE("camera-free explicitly planar pass frames world origin at bottom left") {
        RealmViewFixture f;
        REQUIRE_FALSE(f.realm.get_main_camera_entity_id().is_valid());
        auto r=f.resolve();
        CHECK(r.source==RealmPlanarViewSource::DefaultFraming);
        REQUIRE(r.view.has_value());
        check_point076d(world_to_logical(*r.view,{0,0}),0,480);
        check_point076d(world_to_logical(*r.view,{6.4,4.8}),640,0);
        check_point076d(world_to_logical(*r.view,{-1,-1}),-100,580);
        check_point076d(logical_to_world(*r.view,{320,240}),3.2,2.4);
        CHECK_FALSE(f.realm.get_main_camera_entity_id().is_valid());
        CHECK(f.realm.get_active_camera()==nullptr);
        CHECK(f.realm.get_entities().size()==1);
    }

    // Selecting the orthographic Camera by owner ID is independent of Entity visibility and Camera active state. Passing two valid PPU arguments (25 and 200) to the resolver must leave the selected-camera mapping equal; no renderer density setter or native rendering is exercised.
    TEST_CASE("selected camera view ignores visibility active flag and texture density") {
        RealmViewFixture f; f.select();
        f.owner->set_visible(false);
        REQUIRE_FALSE(f.camera->get_is_active());
        auto r=f.resolve(25);
        CHECK(r.source==RealmPlanarViewSource::SelectedCamera);
        REQUIRE(r.view.has_value());
        check_point076d(world_to_logical(*r.view,{1,2}),320,240);
        check_point076d(world_to_logical(*r.view,{2,3}),420,140);
        auto b=f.resolve(200);
        REQUIRE(b.view.has_value());
        CHECK(b.view->world_to_logical_linear==r.view->world_to_logical_linear);
        CHECK(b.view->logical_offset==r.view->logical_offset);
        CHECK_FALSE(f.camera->get_is_active());
        CHECK(f.realm.get_active_camera()==nullptr);
        CHECK(f.realm.get_main_camera_entity_id()==f.owner->get_id());
    }

    // Each subcase invalidates a selected Camera relationship and must return InvalidSelection with no view. The inline presentation wrapper reports no submission and the mock records no clear/sprite calls; this is fail-closed API evidence, not an SDL/OpenGL pixel or state-restoration test.
    TEST_CASE("missing noncamera purged and wrong owner selections never default") {
        RealmViewFixture f; f.select();
        SUBCASE("missing") {
            auto id=SimpleGuid::from_value(76040001ULL);
            REQUIRE(f.realm.get_entity_by_id(id)==nullptr);
            f.realm.set_main_camera_entity(id);
        }
        SUBCASE("noncamera") {
            auto* other=f.realm.create_entity("No camera");
            f.realm.set_main_camera_entity(other->get_id());
        }
        SUBCASE("purged") { f.owner->simple_purge(); }
        SUBCASE("wrong owner") { f.camera->set_owner(nullptr); }
        auto r=f.resolve();
        CHECK(r.source==RealmPlanarViewSource::InvalidSelection);
        CHECK_FALSE(r.view.has_value());
        MockIRenderer renderer;
        const auto fit=make_drawable_fit_viewport(640,480,800,600);
        REQUIRE(fit.has_value());
        const auto result=present_planar_realm(f.realm,renderer,*fit);
        CHECK(result.camera.source==RealmPlanarViewSource::InvalidSelection);
        CHECK_FALSE(result.submission.has_value());
        CHECK(renderer.clear_calls==0);
        CHECK(renderer.planar_sprite_calls==0);
    }

    // Keep a resolvable selected Camera, then independently use perspective projection, a tilted pose or zero orthographic extent. Each must report InvalidView and no fallback mapping; this case does not invoke presentation.
    TEST_CASE("selected spatial and malformed cameras reject without fallback") {
        RealmViewFixture f; f.select();
        SUBCASE("perspective") { f.camera->set_projection_mode(ProjectionMode::Perspective); }
        SUBCASE("tilted") { f.owner->get_transform()->set_rotation(35,45,0); }
        SUBCASE("invalid extent") { f.camera->set_orthographic_size(0); }
        auto r=f.resolve();
        CHECK(r.source==RealmPlanarViewSource::InvalidView);
        CHECK_FALSE(r.view.has_value());
    }

    // Keep the first returned mapping after moving the Camera: its old center remains valid while a newly resolved mapping changes. Clearing only the selected ID then restores default framing; the values are snapshots, not aliases to mutable Camera pose.
    TEST_CASE("view snapshots follow new selection and updated camera pose") {
        RealmViewFixture f; f.select();
        auto a=f.resolve();
        REQUIRE(a.view.has_value());
        f.owner->get_transform()->set_position(2,3,10);
        auto b=f.resolve();
        REQUIRE(b.view.has_value());
        check_point076d(world_to_logical(*a.view,{1,2}),320,240);
        check_point076d(world_to_logical(*b.view,{1,2}),220,340);
        f.realm.set_main_camera_entity(SimpleGuid{});
        auto c=f.resolve();
        CHECK(c.source==RealmPlanarViewSource::DefaultFraming);
        REQUIRE(c.view.has_value());
        check_point076d(world_to_logical(*c.view,{0,0}),0,480);
    }

    // No Camera is selected in this case. Invalid dimensions and nonpositive/nonfinite PPU must reject; the extreme positive doubles also reject default framing when its mapping is not usable. Do not generalize these extreme-PPU observations to the selected-camera path.
    TEST_CASE("invalid planar pass dimensions and density reject") {
        RealmViewFixture f;
        for (double ppu : {0.0,-1.0,std::numeric_limits<double>::infinity(),
                          std::numeric_limits<double>::quiet_NaN(),
                          std::numeric_limits<double>::min(),
                          (std::numeric_limits<double>::max)()}) {
            CHECK_FALSE(f.resolve(ppu).view.has_value());
        }
        CHECK_FALSE(resolve_realm_planar_view(f.realm,0,480,100).view.has_value());
        CHECK_FALSE(resolve_realm_planar_view(f.realm,640,-1,100).view.has_value());
    }
}

namespace {
    struct Cri077c2OtherRenderable final : Salix::RenderableElement {
        const char* get_class_name() const override {return "OtherRenderable";}
        void on_load(const Salix::InitContext&) override {}
        void render(Salix::IRenderer*) override {}
    };
}
TEST_SUITE("CRI077c2") {
    // Direct PlanarSpritePass.h predicate test with its own Realm, not RealmViewFixture: Camera and an untextured Sprite2D are eligible; a visible OtherRenderable rejects. Hiding that component, hiding its Entity, or purging its Entity permits eligibility. No component purge, sprite submission or pixel output is checked.
    TEST_CASE("Whole Realm planar dispatch refuses visible unsupported renderables but allows nonrenderables") {
        using namespace Salix;
        Realm realm{"Mixed"};
        realm.create_entity("Camera")->add_element<Camera>();
        realm.create_entity("Sprite")->add_element<Sprite2D>();
        CHECK(realm_has_only_planar_renderables(realm));
        auto* other=realm.create_entity("Other");
        auto* element=other->add_element<Cri077c2OtherRenderable>();
        CHECK_FALSE(realm_has_only_planar_renderables(realm));
        element->set_visibility(false);
        CHECK(realm_has_only_planar_renderables(realm));
        element->set_visibility(true);
        other->set_visible(false);
        CHECK(realm_has_only_planar_renderables(realm));
        other->set_visible(true);
        other->simple_purge();
        CHECK(realm_has_only_planar_renderables(realm));
    }
}
