// QA-006: Real Camera/Entity/Transform fixtures resolve the authored XY orthographic view into a logical Y-down mapping; no framebuffer is drawn.
// The owner and its parent own Transform storage. Returned PlanarRenderView values are independent snapshots, and invalid perspective/tilted/nonfinite inputs fail rather than guess a camera.
#include <doctest.h>
#include <Salix/math/PlanarCameraView.h>
#include <Salix/ecs/CameraPresets.h>
#include <Salix/ecs/Entity.h>
#include <limits>
#include <initializer_list>

namespace {
    using namespace Salix;
    struct PlanarCameraFixture {
        Entity owner;
        Camera camera;
        PlanarCameraFixture() {
            camera.set_owner(&owner);
            camera.set_projection_mode(ProjectionMode::Orthographic);
            camera.set_orthographic_size(10.0f);
            owner.get_transform()->set_position(0,0,10);
        }
        auto resolve(int w=1000,int h=500) {
            return resolve_planar_camera_view(camera,w,h);
        }
    };

    void expect_xy(const glm::dvec2& p,double x,double y) {
        CHECK(p.x == doctest::Approx(x).epsilon(0.00001));
        CHECK(p.y == doctest::Approx(y).epsilon(0.00001));
    }
}

TEST_SUITE("CRI074a") {
    using namespace Salix;

    // QA-006 teaching: Orthographic world origin maps to logical canvas centre with Y down; inverse mapping must recover the upper-left world corner.
    TEST_CASE("real orthographic camera frames XY with logical Y down") {
        PlanarCameraFixture f;
        auto v=f.resolve();
        REQUIRE(v);
        expect_xy(v->logical_extent,1000,500);
        expect_xy(world_to_logical(*v,{0,0}),500,250);
        expect_xy(world_to_logical(*v,{-10,5}),0,0);
        expect_xy(world_to_logical(*v,{10,-5}),1000,500);
        expect_xy(logical_to_world(*v,{0,0}),-10,5);
    }

    // QA-006 teaching: Pan and orthographic zoom update the new mapping without moving world points or rewriting an earlier resolved view snapshot.
    TEST_CASE("pan and zoom affect resolved view without moving world or old snapshot") {
        PlanarCameraFixture f;
        auto old=f.resolve();
        REQUIRE(old);
        f.owner.get_transform()->set_position(2,3,10);
        f.camera.get_orthographic_size()=5;
        auto v=f.resolve();
        REQUIRE(v);
        expect_xy(world_to_logical(*v,{2,3}),500,250);
        expect_xy(world_to_logical(*v,{1,2}),400,350);
        expect_xy(world_to_logical(*old,{1,2}),550,150);
        expect_xy(logical_to_world(*v,{400,350}),1,2);
    }

    // QA-006 teaching: Camera roll rotates the XY mapping and its inverse consistently, not merely the cached screen centre.
    TEST_CASE("ninety degree roll rotates the planar view and inverse") {
        PlanarCameraFixture f;
        f.owner.get_transform()->set_rotation(0,0,90);
        auto v=f.resolve();
        REQUIRE(v);
        expect_xy(world_to_logical(*v,{2,0}),500,350);
        expect_xy(world_to_logical(*v,{0,2}),600,250);
        expect_xy(logical_to_world(*v,{600,350}),2,2);
    }

    // QA-006 teaching: Looking at XY from the opposite Z direction changes horizontal handedness while preserving invertible world mapping.
    TEST_CASE("opposite XY viewing direction reflects horizontal mapping") {
        PlanarCameraFixture f;
        f.owner.get_transform()->set_position(0,0,-10);
        f.owner.get_transform()->set_rotation(0,180,0);
        auto v=f.resolve();
        REQUIRE(v);
        expect_xy(world_to_logical(*v,{2,3}),400,100);
        expect_xy(logical_to_world(*v,{400,100}),2,3);
    }

    // QA-006 teaching: Logical canvas aspect, not a stale native camera viewport, controls the returned view; resolution must not mutate Camera projection state.
    TEST_CASE("logical canvas aspect is authoritative without mutating camera projection") {
        PlanarCameraFixture f;
        f.camera.set_viewport_size(300,200);
        const auto prior=f.camera.get_projection_matrix();
        auto v=f.resolve(640,480);
        REQUIRE(v);
        expect_xy(world_to_logical(*v,{1,2}),368,144);
        CHECK(f.camera.get_projection_matrix()==prior);
        // With matching canvas dimensions, native camera clip XY and
        // logical mapping agree for asymmetric points.
        f.camera.set_viewport_size(640,480);
        f.owner.get_transform()->set_position(1,2,10);
        f.owner.get_transform()->set_rotation(0,0,37);
        v=f.resolve(640,480);
        REQUIRE(v);
        for (auto p : {glm::dvec2(2,3),glm::dvec2(-1,4),glm::dvec2(5,-2)}) {
            const auto clip=f.camera.get_projection_matrix()*f.camera.get_view_matrix()*
                glm::vec4(static_cast<float>(p.x),static_cast<float>(p.y),0,1);
            const auto logical=world_to_logical(*v,p);
            expect_xy(logical,(clip.x/clip.w+1.0)*320.0,(1.0-clip.y/clip.w)*240.0);
            expect_xy(logical_to_world(*v,logical),p.x,p.y);
        }
    }

    // QA-006 teaching: A parented Camera inherits world translation and planar rotation but must not apply ancestor scale as extra orthographic zoom.
    TEST_CASE("parented camera inherits scaled offset and rotation but not zoom") {
        Entity parent, child;
        child.set_parent(&parent);
        parent.get_transform()->set_position(5,7,0);
        parent.get_transform()->set_scale(2,3,1);
        parent.get_transform()->set_rotation(0,0,90);
        child.get_transform()->set_position(1,0,10);
        auto* c=child.add_element<Camera>();
        REQUIRE(c);
        c->set_projection_mode(ProjectionMode::Orthographic);
        c->set_orthographic_size(10);
        auto v=resolve_planar_camera_view(*c,1000,500);
        REQUIRE(v);
        expect_xy(world_to_logical(*v,{5,9}),500,250);
        expect_xy(world_to_logical(*v,{5,11}),600,250);
        expect_xy(logical_to_world(*v,{600,250}),5,11);
    }

    // QA-006 teaching: Composing a rotated camera view with Fit and inverse drawable input returns the same world point across different output sizes.
    TEST_CASE("Fit input composition preserves world coordinates across drawable sizes") {
        PlanarCameraFixture f;
        f.owner.get_transform()->set_rotation(0,0,180);
        auto v=f.resolve(640,480);
        REQUIRE(v);
        const glm::dvec2 world(1,2);
        const auto logical=world_to_logical(*v,world);
        for (auto size : {glm::ivec2(1920,1080),glm::ivec2(800,1200)}) {
            auto fit=make_fit_viewport(640,480,size.x,size.y);
            REQUIRE(fit);
            auto input=drawable_to_logical(*fit,logical_to_drawable(*fit,logical));
            REQUIRE(input);
            expect_xy(logical_to_world(*v,*input),1,2);
            CHECK_FALSE(drawable_to_logical(*fit,{0,0}).has_value());
        }
    }

    // QA-006 teaching: Perspective, isometric, dimetric and top-down tilted presets do not meet the planar XY constraint; side scrolling does.
    TEST_CASE("perspective and tilted orthographic presets are not planar") {
        PlanarCameraFixture f;
        for (auto preset : {CameraPreset::Perspective,CameraPreset::Isometric,
                            CameraPreset::Dimetric2To1,CameraPreset::TopDown}) {
            REQUIRE(apply_camera_preset(f.camera,preset));
            CHECK_FALSE(f.resolve().has_value());
        }
        REQUIRE(apply_camera_preset(f.camera,CameraPreset::SideScrolling));
        CHECK(f.resolve().has_value());
        f.camera.set_projection_mode(static_cast<ProjectionMode>(99));
        CHECK_FALSE(f.resolve().has_value());
    }

    // QA-006 teaching: Zero/negative logical sizes, missing owner, invalid orthographic range and nonfinite near/far clips reject resolution.
    TEST_CASE("invalid dimensions owner and authored projection ranges are rejected") {
        PlanarCameraFixture f;
        CHECK_FALSE(f.resolve(0,500).has_value());
        CHECK_FALSE(f.resolve(1000,-1).has_value());
        Camera ownerless;
        ownerless.set_projection_mode(ProjectionMode::Orthographic);
        CHECK_FALSE(resolve_planar_camera_view(ownerless,1000,500).has_value());
        for (float size : {0.0f,-1.0f,std::numeric_limits<float>::infinity(),
                           std::numeric_limits<float>::quiet_NaN()}) {
            f.camera.set_orthographic_size(size);
            CHECK_FALSE(f.resolve().has_value());
        }
        f.camera.set_orthographic_size(10);
        f.camera.set_far_clip(0.1f);
        CHECK_FALSE(f.resolve().has_value());
        f.camera.set_far_clip(std::numeric_limits<float>::infinity());
        CHECK_FALSE(f.resolve().has_value());
        f.camera.set_far_clip(1000);
        f.camera.set_near_clip(std::numeric_limits<float>::quiet_NaN());
        CHECK_FALSE(f.resolve().has_value());
    }

    // QA-006 teaching: Nonfinite Transform or tilted ancestor must fail closed, without falling back to a 2D approximation.
    TEST_CASE("nonfinite pose and parent tilt are rejected instead of falling back") {
        PlanarCameraFixture f;
        f.owner.get_transform()->set_position(std::numeric_limits<float>::infinity(),0,10);
        CHECK_FALSE(f.resolve().has_value());
        f.owner.get_transform()->set_position(0,0,10);
        f.owner.get_transform()->set_rotation(0,std::numeric_limits<float>::quiet_NaN(),0);
        CHECK_FALSE(f.resolve().has_value());

        Entity parent, child;
        child.set_parent(&parent);
        parent.get_transform()->set_rotation(20,0,0);
        auto* c=child.add_element<Camera>();
        REQUIRE(c);
        c->set_projection_mode(ProjectionMode::Orthographic);
        CHECK_FALSE(resolve_planar_camera_view(*c,1000,500).has_value());
    }
}
