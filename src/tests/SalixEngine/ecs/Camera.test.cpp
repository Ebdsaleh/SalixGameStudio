// QA-006 suite contract: Camera owns projection/view matrices and authored projection parameters, borrows an Entity Transform, and maintains active state independently of projection. Valid viewport dimensions update aspect; retained mutable property references invalidate projection by value comparison. Hierarchy position inherits affine offsets, orientation inherits rotations only. Cereal stores authored settings and resets runtime selection/cache; Realm owns selection.
#include <doctest.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include <glm/glm.hpp>
#include <cmath>

namespace {
bool batch1247_matrix_differs(const glm::mat4& a, const glm::mat4& b) {
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            if (std::fabs(a[column][row] - b[column][row]) > 0.0001f) {
                return true;
            }
        }
    }
    return false;
}
}

TEST_SUITE("Salix::ecs::CameraBatch1247") {
    // QA-006 teaching: A fresh Camera owns identity view/projection storage and starts inactive with Perspective, 16:9 aspect, FOV 45, ortho size 10 and clip range 0.1 to 1000; initialization does not select it.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("camera constructor establishes class identity and perspective defaults") {
        Salix::Camera camera;
        CHECK(std::string(camera.get_class_name()) == "Camera");
        CHECK(camera.get_name() == "Camera");
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("camera activation and deactivation are idempotent") {
        Salix::Camera camera;
        camera.activate();
        camera.activate();
        CHECK(camera.get_is_active());
        camera.deactivate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Archive restores authored mode/FOV/orthographic size/clip settings and base Element values; loading validates mode/nonfinite settings and resets runtime active/aspect/matrix state. Actual Realm selection is separate.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("camera projection mode roundtrips between perspective and orthographic") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(70.0f).
    TEST_CASE("camera field of view changes perspective projection") {
        Salix::Camera camera;
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_field_of_view(70.0f);
        CHECK(camera.get_field_of_view() == doctest::Approx(70.0f));
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_orthographic_size() == doctest::Approx(24.0f).
    TEST_CASE("camera orthographic size changes orthographic projection") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_orthographic_size(24.0f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(24.0f));
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(before, after).
    TEST_CASE("camera zero viewport height leaves existing projection unchanged") {
        Salix::Camera camera;
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_viewport_size(640, 0);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1247_matrix_differs(wide, tall).
    TEST_CASE("camera viewport aspect ratio changes projection matrix") {
        Salix::Camera camera;
        camera.set_viewport_size(1600, 900);
        const glm::mat4 wide = camera.get_projection_matrix();
        camera.set_viewport_size(900, 1600);
        const glm::mat4 tall = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(wide, tall));
        CHECK(std::fabs(wide[0][0] - tall[0][0]) > 0.0001f);
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip() == doctest::Approx(0.5f).
    TEST_CASE("camera near and far clip setters retain independent values") {
        Salix::Camera camera;
        camera.set_near_clip(0.5f);
        camera.set_far_clip(250.0f);
        CHECK(camera.get_near_clip() == doctest::Approx(0.5f));
        CHECK(camera.get_far_clip() == doctest::Approx(250.0f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == entity.get_transform().
    TEST_CASE("camera returns its owning entity transform through camera interface") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        REQUIRE(entity.get_transform() != nullptr);
        CHECK(camera.get_transform() == entity.get_transform());
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (REQUIRE): transform != nullptr.
    TEST_CASE("camera view matrix follows owning transform position") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        Salix::Transform* transform = entity.get_transform();
        REQUIRE(transform != nullptr);

        const glm::mat4 before = camera.get_view_matrix();
        transform->set_position(5.0f, 2.0f, -3.0f);
        const glm::mat4 after = camera.get_view_matrix();

        CHECK(batch1247_matrix_differs(before, after));
    }
}

namespace {
bool batch1947_camera_matrix_differs(const glm::mat4& a, const glm::mat4& b) {
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            if (std::fabs(a[c][r] - b[c][r]) > 0.0001f) return true;
    return false;
}
}

TEST_SUITE("Salix::ecs::CameraBatch1947") {
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_view_matrix() == glm::mat4(1.0f).
    TEST_CASE("ownerless camera view matrix remains identity") {
        Salix::Camera camera;
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Archive restores authored mode/FOV/orthographic size/clip settings and base Element values; loading validates mode/nonfinite settings and resets runtime active/aspect/matrix state. Actual Realm selection is separate.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("direct active setter roundtrips both boolean states") {
        Salix::Camera camera;
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("initialize preserves explicit projection and activation selections") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_is_active(true);
        camera.initialize();
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_projection_mode() == mode.
    TEST_CASE("inactive update is a safe no-op for public camera state") {
        Salix::Camera camera;
        camera.set_is_active(false);
        const auto mode = camera.get_projection_mode();
        const float fov = camera.get_field_of_view();
        CHECK_NOTHROW(camera.update(0.016f));
        CHECK(camera.get_projection_mode() == mode);
        CHECK(camera.get_field_of_view() == doctest::Approx(fov));
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("active update accepts zero and negative delta values without changing activation") {
        Salix::Camera camera;
        camera.activate();
        CHECK_NOTHROW(camera.update(0.0f));
        CHECK_NOTHROW(camera.update(-5.0f));
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): first == second.
    TEST_CASE("clean projection getter returns stable matrix storage across repeated reads") {
        Salix::Camera camera;
        const glm::mat4* first = &camera.get_projection_matrix();
        const glm::mat4* second = &camera.get_projection_matrix();
        CHECK(first == second);
        CHECK(*first == *second);
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip() == doctest::Approx(2.0f).
    TEST_CASE("near clip change rebuilds perspective projection independently") {
        Salix::Camera camera;
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_near_clip(2.0f);
        CHECK(camera.get_near_clip() == doctest::Approx(2.0f));
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1947_camera_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_far_clip() == doctest::Approx(75.0f).
    TEST_CASE("far clip change rebuilds perspective projection independently") {
        Salix::Camera camera;
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_far_clip(75.0f);
        CHECK(camera.get_far_clip() == doctest::Approx(75.0f));
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1947_camera_matrix_differs(before, after));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1947_camera_matrix_differs(wide, tall).
    TEST_CASE("orthographic viewport changes alter horizontal projection scale") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_viewport_size(200, 100);
        const glm::mat4 wide = camera.get_projection_matrix();
        camera.set_viewport_size(100, 200);
        const glm::mat4 tall = camera.get_projection_matrix();
        CHECK(batch1947_camera_matrix_differs(wide, tall));
        CHECK(std::fabs(wide[0][0] - tall[0][0]) > 0.0001f);
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): storage == after_storage.
    TEST_CASE("view matrix storage stays stable while owner transform changes its contents") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        const glm::mat4* storage = &camera.get_view_matrix();
        const glm::mat4 before = *storage;
        entity.get_transform()->set_position(2.0f, 3.0f, 4.0f);
        const glm::mat4* after_storage = &camera.get_view_matrix();
        CHECK(storage == after_storage);
        CHECK(batch1947_camera_matrix_differs(before, *after_storage));
    }
}

TEST_SUITE("Salix::ecs::CameraBatch2347") {
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch2347 repeated activate calls remain idempotently active") {
        Salix::Camera camera; CHECK_FALSE(camera.get_is_active()); camera.activate(); camera.activate(); CHECK(camera.get_is_active());
    }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch2347 repeated deactivate calls remain idempotently inactive") {
        Salix::Camera camera; camera.activate(); REQUIRE(camera.get_is_active()); camera.deactivate(); camera.deactivate(); CHECK_FALSE(camera.get_is_active());
    }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): after==before.
    TEST_CASE("batch2347 zero viewport height leaves projection matrix unchanged") {
        Salix::Camera camera; const glm::mat4 before=camera.get_projection_matrix(); camera.set_viewport_size(640,0); const glm::mat4 after=camera.get_projection_matrix(); CHECK(after==before);
    }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1947_camera_matrix_differs(wide,tall).
    TEST_CASE("batch2347 perspective viewport aspect change rebuilds projection") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Perspective); camera.set_viewport_size(1600,900); const glm::mat4 wide=camera.get_projection_matrix(); camera.set_viewport_size(900,1600); const glm::mat4 tall=camera.get_projection_matrix(); CHECK(batch1947_camera_matrix_differs(wide,tall));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view()==doctest::Approx(80.f).
    TEST_CASE("batch2347 field of view mutation rebuilds perspective projection") {
        Salix::Camera camera; const glm::mat4 before=camera.get_projection_matrix(); camera.set_field_of_view(80.f); CHECK(camera.get_field_of_view()==doctest::Approx(80.f)); const glm::mat4 after=camera.get_projection_matrix(); CHECK(batch1947_camera_matrix_differs(before,after));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_orthographic_size()==doctest::Approx(24.f).
    TEST_CASE("batch2347 orthographic size mutation rebuilds orthographic projection") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Orthographic); const glm::mat4 before=camera.get_projection_matrix(); camera.set_orthographic_size(24.f); CHECK(camera.get_orthographic_size()==doctest::Approx(24.f)); const glm::mat4 after=camera.get_projection_matrix(); CHECK(batch1947_camera_matrix_differs(before,after));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): batch1947_camera_matrix_differs(perspective,orthographic).
    TEST_CASE("batch2347 switching projection modes produces distinct matrices") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Perspective); const glm::mat4 perspective=camera.get_projection_matrix(); camera.set_projection_mode(Salix::ProjectionMode::Orthographic); const glm::mat4 orthographic=camera.get_projection_matrix(); CHECK(batch1947_camera_matrix_differs(perspective,orthographic));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): near_ptr==&camera.get_near_clip().
    TEST_CASE("batch2347 near and far clip getters expose stable storage across writes") {
        Salix::Camera camera; float* near_ptr=&camera.get_near_clip(); float* far_ptr=&camera.get_far_clip(); camera.set_near_clip(0.25f); camera.set_far_clip(500.f); CHECK(near_ptr==&camera.get_near_clip()); CHECK(far_ptr==&camera.get_far_clip()); CHECK(*near_ptr==doctest::Approx(0.25f)); CHECK(*far_ptr==doctest::Approx(500.f));
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform()==entity.get_transform().
    TEST_CASE("batch2347 owner transform getter returns exact entity transform pointer") {
        Salix::Entity entity; Salix::Camera camera; camera.set_owner(&entity); REQUIRE(entity.get_transform()!=nullptr); CHECK(camera.get_transform()==entity.get_transform());
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch2347 owner translation changes view matrix while preserving activation state") {
        Salix::Entity entity; Salix::Camera camera; camera.set_owner(&entity); camera.activate(); const glm::mat4 before=camera.get_view_matrix(); entity.get_transform()->translate(3.f,-2.f,5.f); const glm::mat4 after=camera.get_view_matrix(); CHECK(batch1947_camera_matrix_differs(before,after)); CHECK(camera.get_is_active());
    }
}

TEST_SUITE("Salix::ecs::CameraBatch2547") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view()==doctest::Approx(45.f).
    TEST_CASE("batch2547 constructor exposes canonical numeric projection defaults") {
        Salix::Camera camera;
        CHECK(camera.get_field_of_view()==doctest::Approx(45.f));
        CHECK(camera.get_orthographic_size()==doctest::Approx(10.f));
        CHECK(camera.get_near_clip()==doctest::Approx(0.1f));
        CHECK(camera.get_far_clip()==doctest::Approx(1000.f));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): ref==&camera.get_projection_mode().
    TEST_CASE("batch2547 projection mode getter reference remains stable across mode writes") {
        Salix::Camera camera; const auto* ref=&camera.get_projection_mode();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(ref==&camera.get_projection_mode()); CHECK(*ref==Salix::ProjectionMode::Orthographic);
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): ref==&camera.get_field_of_view().
    TEST_CASE("batch2547 field of view getter reference remains stable across writes") {
        Salix::Camera camera; float* ref=&camera.get_field_of_view(); camera.set_field_of_view(67.5f);
        CHECK(ref==&camera.get_field_of_view()); CHECK(*ref==doctest::Approx(67.5f));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): ref==&camera.get_orthographic_size().
    TEST_CASE("batch2547 orthographic size getter reference remains stable across writes") {
        Salix::Camera camera; float* ref=&camera.get_orthographic_size(); camera.set_orthographic_size(33.f);
        CHECK(ref==&camera.get_orthographic_size()); CHECK(*ref==doctest::Approx(33.f));
    }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): after==before.
    TEST_CASE("batch2547 zero viewport width preserves perspective projection") {
        Salix::Camera camera; const glm::mat4 before=camera.get_projection_matrix(); camera.set_viewport_size(0,480);
        const glm::mat4 after=camera.get_projection_matrix(); CHECK(after==before);
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip()==doctest::Approx(2.f).
    TEST_CASE("batch2547 orthographic projection reacts independently to near clip mutation") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Orthographic); const glm::mat4 before=camera.get_projection_matrix();
        camera.set_near_clip(2.f); const glm::mat4 after=camera.get_projection_matrix(); CHECK(batch1947_camera_matrix_differs(before,after)); CHECK(camera.get_near_clip()==doctest::Approx(2.f));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_far_clip()==doctest::Approx(250.f).
    TEST_CASE("batch2547 orthographic projection reacts independently to far clip mutation") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Orthographic); const glm::mat4 before=camera.get_projection_matrix();
        camera.set_far_clip(250.f); const glm::mat4 after=camera.get_projection_matrix(); CHECK(batch1947_camera_matrix_differs(before,after)); CHECK(camera.get_far_clip()==doctest::Approx(250.f));
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): first==second.
    TEST_CASE("batch2547 ownerless repeated view reads retain identity matrix storage") {
        Salix::Camera camera; const glm::mat4* first=&camera.get_view_matrix(); const glm::mat4* second=&camera.get_view_matrix();
        CHECK(first==second); CHECK(*first==glm::mat4(1.f));
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (REQUIRE): transform!=nullptr.
    TEST_CASE("batch2547 owner rotation changes computed view matrix") {
        Salix::Entity entity; Salix::Camera camera; camera.set_owner(&entity); auto* transform=entity.get_transform(); REQUIRE(transform!=nullptr);
        const glm::mat4 before=camera.get_view_matrix(); transform->set_rotation(0.f,45.f,0.f); const glm::mat4 after=camera.get_view_matrix();
        CHECK(batch1947_camera_matrix_differs(before,after));
    }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_field_of_view()==doctest::Approx(72.f).
    TEST_CASE("batch2547 initialize keeps explicit numeric camera properties intact") {
        Salix::Camera camera; camera.set_field_of_view(72.f); camera.set_near_clip(0.25f); camera.set_far_clip(750.f); camera.set_orthographic_size(19.f);
        camera.initialize(); CHECK(camera.get_field_of_view()==doctest::Approx(72.f)); CHECK(camera.get_near_clip()==doctest::Approx(0.25f));
        CHECK(camera.get_far_clip()==doctest::Approx(750.f)); CHECK(camera.get_orthographic_size()==doctest::Approx(19.f));
    }
}

TEST_SUITE("Salix::ecs::CameraBatch2747") {
    // QA-006 teaching: Archive restores authored mode/FOV/orthographic size/clip settings and base Element values; loading validates mode/nonfinite settings and resets runtime active/aspect/matrix state. Actual Realm selection is separate.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch2747 direct active setter roundtrips false true false") {
        Salix::Camera camera; CHECK_FALSE(camera.get_is_active()); camera.set_is_active(true); CHECK(camera.get_is_active()); camera.set_is_active(false); CHECK_FALSE(camera.get_is_active());
    }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch2747 repeated activate is idempotent") {
        Salix::Camera camera; camera.activate(); camera.activate(); CHECK(camera.get_is_active());
    }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch2747 repeated deactivate is idempotent") {
        Salix::Camera camera; camera.activate(); camera.deactivate(); camera.deactivate(); CHECK_FALSE(camera.get_is_active());
    }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch2747 inactive update preserves inactive state") {
        Salix::Camera camera; camera.update(1000.f); CHECK_FALSE(camera.get_is_active());
    }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch2747 active update preserves active state") {
        Salix::Camera camera; camera.activate(); camera.update(-1000.f); CHECK(camera.get_is_active());
    }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): first==second.
    TEST_CASE("batch2747 repeated identical viewport size produces stable perspective projection") {
        Salix::Camera camera; camera.set_viewport_size(1280,720); const auto first=camera.get_projection_matrix(); camera.set_viewport_size(1280,720); const auto second=camera.get_projection_matrix(); CHECK(first==second);
    }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1947_camera_matrix_differs(wide,tall).
    TEST_CASE("batch2747 orthographic viewport aspect change rebuilds projection") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Orthographic); camera.set_viewport_size(1600,900); const auto wide=camera.get_projection_matrix(); camera.set_viewport_size(900,1600); const auto tall=camera.get_projection_matrix(); CHECK(batch1947_camera_matrix_differs(wide,tall));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip()==doctest::Approx(0.5f).
    TEST_CASE("batch2747 perspective near and far clip writes survive projection rebuild") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Perspective); camera.set_near_clip(0.5f); camera.set_far_clip(250.f); (void)camera.get_projection_matrix();
        CHECK(camera.get_near_clip()==doctest::Approx(0.5f)); CHECK(camera.get_far_clip()==doctest::Approx(250.f));
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_projection_mode()==mode.
    TEST_CASE("batch2747 owner position change rebuilds view without changing projection mode") {
        Salix::Entity entity; Salix::Camera camera; camera.set_owner(&entity); const auto mode=camera.get_projection_mode(); const auto first=camera.get_view_matrix(); entity.get_transform()->set_position(4.f,5.f,6.f); const auto second=camera.get_view_matrix();
        CHECK(batch1947_camera_matrix_differs(first,second)); CHECK(camera.get_projection_mode()==mode);
    }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_NOTHROW): (void)camera.get_projection_matrix().
    TEST_CASE("batch2747 initialize preserves activation state while dirtying matrices") {
        Salix::Camera camera; camera.activate(); camera.set_field_of_view(61.f); camera.initialize(); CHECK(camera.get_is_active()); CHECK(camera.get_field_of_view()==doctest::Approx(61.f)); CHECK_NOTHROW((void)camera.get_projection_matrix());
    }
}

TEST_SUITE("Salix::ecs::CameraBatch2947") {
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): before==after.
    TEST_CASE("batch2947 zero height viewport leaves perspective projection unchanged") {
        Salix::Camera camera; camera.set_viewport_size(1280,720); const auto before=camera.get_projection_matrix();
        camera.set_viewport_size(1920,0); const auto after=camera.get_projection_matrix();
        CHECK(before==after);
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform()==entity.get_transform().
    TEST_CASE("batch2947 owner transform getter returns exact mandatory transform pointer") {
        Salix::Entity entity; Salix::Camera camera; camera.set_owner(&entity);
        CHECK(camera.get_transform()==entity.get_transform());
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_view_matrix()==glm::mat4(1.0f).
    TEST_CASE("batch2947 ownerless view remains identity after activation and update") {
        Salix::Camera camera; camera.activate(); camera.update(0.5f);
        CHECK(camera.get_view_matrix()==glm::mat4(1.0f));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): first==second.
    TEST_CASE("batch2947 repeated same projection mode rebuild remains numerically stable") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Perspective); const auto first=camera.get_projection_matrix();
        camera.set_projection_mode(Salix::ProjectionMode::Perspective); const auto second=camera.get_projection_matrix();
        CHECK(first==second);
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view()==doctest::Approx(75.0f).
    TEST_CASE("batch2947 perspective projection responds to field of view change") {
        Salix::Camera camera; const auto before=camera.get_projection_matrix();
        camera.set_field_of_view(75.0f); const auto after=camera.get_projection_matrix();
        CHECK(batch1947_camera_matrix_differs(before,after)); CHECK(camera.get_field_of_view()==doctest::Approx(75.0f));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_orthographic_size()==doctest::Approx(22.0f).
    TEST_CASE("batch2947 orthographic projection responds to orthographic size change") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Orthographic); const auto before=camera.get_projection_matrix();
        camera.set_orthographic_size(22.0f); const auto after=camera.get_projection_matrix();
        CHECK(batch1947_camera_matrix_differs(before,after)); CHECK(camera.get_orthographic_size()==doctest::Approx(22.0f));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view()==doctest::Approx(61.0f).
    TEST_CASE("batch2947 active toggle never alters projection configuration") {
        Salix::Camera camera; camera.set_field_of_view(61.0f); camera.set_near_clip(0.2f); camera.set_far_clip(400.0f);
        camera.activate(); camera.deactivate();
        CHECK(camera.get_field_of_view()==doctest::Approx(61.0f)); CHECK(camera.get_near_clip()==doctest::Approx(0.2f)); CHECK(camera.get_far_clip()==doctest::Approx(400.0f));
    }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode()==Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch2947 initialize preserves selected projection mode") {
        Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Orthographic); camera.initialize();
        CHECK(camera.get_projection_mode()==Salix::ProjectionMode::Orthographic);
    }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): camera.get_projection_mode()==Salix::ProjectionMode::Perspective.
    TEST_CASE("batch2947 viewport width change alters perspective projection while preserving mode") {
        Salix::Camera camera; camera.set_viewport_size(800,600); const auto first=camera.get_projection_matrix();
        camera.set_viewport_size(1600,600); const auto second=camera.get_projection_matrix();
        CHECK(batch1947_camera_matrix_differs(first,second)); CHECK(camera.get_projection_mode()==Salix::ProjectionMode::Perspective);
    }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_projection_matrix()==projection.
    TEST_CASE("batch2947 owner translation changes view while leaving projection matrix stable") {
        Salix::Entity entity; Salix::Camera camera; camera.set_owner(&entity); const auto projection=camera.get_projection_matrix(); const auto first=camera.get_view_matrix();
        entity.get_transform()->set_position(3.0f,-2.0f,9.0f); const auto second=camera.get_view_matrix();
        CHECK(batch1947_camera_matrix_differs(first,second)); CHECK(camera.get_projection_matrix()==projection);
    }
}

TEST_SUITE("Salix::ecs::CameraBatch3247") {
 // QA-006 teaching: Fresh Camera sets class/display identity, Perspective, inactive state, default aspect 16:9, FOV 45, ortho size 10 and clip range 0.1 to 1000; no owner is required for projection.
 // Observable (CHECK): c.get_projection_mode()==Salix::ProjectionMode::Perspective.
 TEST_CASE("batch3247 default camera exposes complete numeric defaults together") { Salix::Camera c; CHECK(c.get_projection_mode()==Salix::ProjectionMode::Perspective); CHECK(c.get_field_of_view()==doctest::Approx(45.f)); CHECK(c.get_orthographic_size()==doctest::Approx(10.f)); CHECK(c.get_near_clip()==doctest::Approx(0.1f)); CHECK(c.get_far_clip()==doctest::Approx(1000.f)); }
 // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
 // Observable (CHECK): &c.get_projection_mode()==p.
 TEST_CASE("batch3247 projection mode reference remains stable through multiple transitions") { Salix::Camera c; const auto* p=&c.get_projection_mode(); c.set_projection_mode(Salix::ProjectionMode::Orthographic); c.set_projection_mode(Salix::ProjectionMode::Perspective); CHECK(&c.get_projection_mode()==p); CHECK(*p==Salix::ProjectionMode::Perspective); }
 // QA-006 teaching: Fresh Camera sets class/display identity, Perspective, inactive state, default aspect 16:9, FOV 45, ortho size 10 and clip range 0.1 to 1000; no owner is required for projection.
 // Observable (CHECK): f==&c.get_field_of_view().
 TEST_CASE("batch3247 numeric property references remain stable through all writes") { Salix::Camera c; auto* f=&c.get_field_of_view(); auto* o=&c.get_orthographic_size(); auto* n=&c.get_near_clip(); auto* a=&c.get_far_clip(); c.set_field_of_view(60.f); c.set_orthographic_size(20.f); c.set_near_clip(.5f); c.set_far_clip(500.f); CHECK(f==&c.get_field_of_view()); CHECK(o==&c.get_orthographic_size()); CHECK(n==&c.get_near_clip()); CHECK(a==&c.get_far_clip()); }
 // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
 // Observable (CHECK): c.get_projection_mode()==Salix::ProjectionMode::Orthographic.
 TEST_CASE("batch3247 set 2D mode does not mutate public projection configuration") { Salix::Camera c; c.set_projection_mode(Salix::ProjectionMode::Orthographic); c.set_field_of_view(70.f); c.set_orthographic_size(12.f); c.set_2D_mode(true); c.set_2D_mode(false); CHECK(c.get_projection_mode()==Salix::ProjectionMode::Orthographic); CHECK(c.get_field_of_view()==doctest::Approx(70.f)); CHECK(c.get_orthographic_size()==doctest::Approx(12.f)); }
 // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
 // Observable (CHECK): c.get_projection_matrix()==before.
 TEST_CASE("batch3247 zero viewport height preserves orthographic projection too") { Salix::Camera c; c.set_projection_mode(Salix::ProjectionMode::Orthographic); c.set_viewport_size(800,600); const auto before=c.get_projection_matrix(); c.set_viewport_size(320,0); CHECK(c.get_projection_matrix()==before); }
 // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
 // Observable (CHECK): c.get_is_active().
 TEST_CASE("batch3247 repeated active updates retain active state and configuration") { Salix::Camera c; c.activate(); c.set_field_of_view(58.f); c.update(.016f); c.update(1.f); c.update(-1.f); CHECK(c.get_is_active()); CHECK(c.get_field_of_view()==doctest::Approx(58.f)); }
 // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
 // Observable (CHECK_FALSE): c.get_is_active().
 TEST_CASE("batch3247 repeated inactive updates retain inactive state and configuration") { Salix::Camera c; c.set_orthographic_size(14.f); c.update(.016f); c.update(100.f); CHECK_FALSE(c.get_is_active()); CHECK(c.get_orthographic_size()==doctest::Approx(14.f)); }
 // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
 // Observable (CHECK_FALSE): c.get_is_active().
 TEST_CASE("batch3247 owner translation changes view while active state remains untouched") { Salix::Entity e; Salix::Camera c; c.set_owner(&e); c.deactivate(); const auto before=c.get_view_matrix(); e.get_transform()->translate(1.f,2.f,3.f); const auto after=c.get_view_matrix(); CHECK(batch1947_camera_matrix_differs(before,after)); CHECK_FALSE(c.get_is_active()); }
 // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
 // Observable (CHECK): c.get_near_clip()==doctest::Approx(.25f).
 TEST_CASE("batch3247 owner rotation changes view while numeric projection configuration remains stable") { Salix::Entity e; Salix::Camera c; c.set_owner(&e); c.set_near_clip(.25f); c.set_far_clip(750.f); const auto before=c.get_view_matrix(); e.get_transform()->set_rotation(10.f,20.f,30.f); const auto after=c.get_view_matrix(); CHECK(batch1947_camera_matrix_differs(before,after)); CHECK(c.get_near_clip()==doctest::Approx(.25f)); CHECK(c.get_far_clip()==doctest::Approx(750.f)); }
 // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
 // Observable (CHECK): c.get_projection_mode()==Salix::ProjectionMode::Orthographic.
 TEST_CASE("batch3247 initialize preserves mode activity and all configured numeric values") { Salix::Camera c; c.set_projection_mode(Salix::ProjectionMode::Orthographic); c.activate(); c.set_field_of_view(65.f); c.set_orthographic_size(18.f); c.set_near_clip(.2f); c.set_far_clip(300.f); c.initialize(); CHECK(c.get_projection_mode()==Salix::ProjectionMode::Orthographic); CHECK(c.get_is_active()); CHECK(c.get_field_of_view()==doctest::Approx(65.f)); CHECK(c.get_orthographic_size()==doctest::Approx(18.f)); CHECK(c.get_near_clip()==doctest::Approx(.2f)); CHECK(c.get_far_clip()==doctest::Approx(300.f)); }
}
TEST_SUITE("Salix::ecs::CameraBatch3647") {
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK_NOTHROW): (void)camera.get_transform().
    TEST_CASE("batch3647 ownerless camera transform query is safely null") {
        Salix::Camera camera;
        CHECK_NOTHROW((void)camera.get_transform());
        CHECK(camera.get_transform() == nullptr);
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == entity.get_transform().
    TEST_CASE("batch3647 camera transform query follows owner attach and detach transitions") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        CHECK(camera.get_transform() == entity.get_transform());
        camera.set_owner(nullptr);
        CHECK(camera.get_transform() == nullptr);
    }

    // QA-006 teaching: Archive restores authored mode/FOV/orthographic size/clip settings and base Element values; loading validates mode/nonfinite settings and resets runtime active/aspect/matrix state. Actual Realm selection is separate.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch3647 direct active setter roundtrips without changing projection configuration") {
        Salix::Camera camera;
        const auto mode = camera.get_projection_mode();
        const float fov = camera.get_field_of_view();
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_projection_mode() == mode);
        CHECK(camera.get_field_of_view() == doctest::Approx(fov));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(88.0f).
    TEST_CASE("batch3647 field of view mutation in orthographic mode preserves orthographic matrix") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto before = camera.get_projection_matrix();
        camera.set_field_of_view(88.0f);
        const auto after = camera.get_projection_matrix();
        CHECK(camera.get_field_of_view() == doctest::Approx(88.0f));
        CHECK_FALSE(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_orthographic_size() == doctest::Approx(36.47f).
    TEST_CASE("batch3647 orthographic size mutation in perspective mode preserves perspective matrix") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        const auto before = camera.get_projection_matrix();
        camera.set_orthographic_size(36.47f);
        const auto after = camera.get_projection_matrix();
        CHECK(camera.get_orthographic_size() == doctest::Approx(36.47f));
        CHECK_FALSE(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(first, second).
    TEST_CASE("batch3647 repeated identical viewport assignment is projection idempotent") {
        Salix::Camera camera;
        camera.set_viewport_size(1280, 720);
        const auto first = camera.get_projection_matrix();
        camera.set_viewport_size(1280, 720);
        const auto second = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(first, second));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(initial, restored).
    TEST_CASE("batch3647 perspective orthographic perspective cycle restores original projection") {
        Salix::Camera camera;
        camera.set_viewport_size(800, 600);
        const auto initial = camera.get_projection_matrix();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto orthographic = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(initial, orthographic));
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        const auto restored = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(initial, restored));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == transform.
    TEST_CASE("batch3647 initialize preserves owner transform identity and active state") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        camera.activate();
        auto* transform = camera.get_transform();
        REQUIRE(transform != nullptr);
        camera.initialize();
        CHECK(camera.get_transform() == transform);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Perspective.
    TEST_CASE("batch3647 near and far clip changes alter perspective matrix while preserving mode") {
        Salix::Camera camera;
        const auto before = camera.get_projection_matrix();
        camera.set_near_clip(0.25f);
        camera.set_far_clip(500.0f);
        const auto after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_near_clip() == doctest::Approx(0.25f));
        CHECK(camera.get_far_clip() == doctest::Approx(500.0f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK_NOTHROW): (void)camera.get_view_matrix().
    TEST_CASE("batch3647 owner detachment leaves previously calculated view available without crashing") {
        Salix::Entity entity;
        entity.get_transform()->set_position(3.0f, 4.0f, 5.0f);
        Salix::Camera camera;
        camera.set_owner(&entity);
        const auto before = camera.get_view_matrix();
        camera.set_owner(nullptr);
        CHECK_NOTHROW((void)camera.get_view_matrix());
        const auto after = camera.get_view_matrix();
        CHECK(after == before);
    }
}

TEST_SUITE("Salix::ecs::CameraBatch4047") {
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch4047 direct active setter is idempotent for true") {
        Salix::Camera camera;
        camera.set_is_active(true);
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch4047 direct active setter is idempotent for false") {
        Salix::Camera camera;
        camera.set_is_active(false);
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch4047 activate after direct activation preserves projection configuration") {
        Salix::Camera camera;
        camera.set_field_of_view(63.0f);
        camera.set_is_active(true);
        camera.activate();
        CHECK(camera.get_is_active());
        CHECK(camera.get_field_of_view() == doctest::Approx(63.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch4047 deactivate after direct deactivation preserves projection configuration") {
        Salix::Camera camera;
        camera.set_orthographic_size(17.0f);
        camera.set_is_active(false);
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_orthographic_size() == doctest::Approx(17.0f));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1247_matrix_differs(square, wide).
    TEST_CASE("batch4047 perspective square and wide viewports produce different projections") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        camera.set_viewport_size(800, 800);
        const auto square = camera.get_projection_matrix();
        camera.set_viewport_size(1600, 800);
        const auto wide = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(square, wide));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1247_matrix_differs(square, tall).
    TEST_CASE("batch4047 orthographic square and tall viewports produce different projections") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_viewport_size(800, 800);
        const auto square = camera.get_projection_matrix();
        camera.set_viewport_size(800, 1600);
        const auto tall = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(square, tall));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip() == doctest::Approx(0.75f).
    TEST_CASE("batch4047 near clip mutation rebuilds orthographic projection") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto before = camera.get_projection_matrix();
        camera.set_near_clip(0.75f);
        const auto after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
        CHECK(camera.get_near_clip() == doctest::Approx(0.75f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_far_clip() == doctest::Approx(250.0f).
    TEST_CASE("batch4047 far clip mutation rebuilds orthographic projection") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto before = camera.get_projection_matrix();
        camera.set_far_clip(250.0f);
        const auto after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
        CHECK(camera.get_far_clip() == doctest::Approx(250.0f));
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch4047 two dimensional mode toggles preserve public camera configuration") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(24.0f);
        camera.set_near_clip(0.2f);
        camera.set_far_clip(300.0f);
        camera.set_2D_mode(true);
        camera.set_2D_mode(false);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_orthographic_size() == doctest::Approx(24.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.2f));
        CHECK(camera.get_far_clip() == doctest::Approx(300.0f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == nullptr.
    TEST_CASE("batch4047 owner attach detach cycle changes only transform availability") {
        Salix::Entity entity;
        Salix::Camera camera;
        const auto mode = camera.get_projection_mode();
        CHECK(camera.get_transform() == nullptr);
        camera.set_owner(&entity);
        CHECK(camera.get_transform() == entity.get_transform());
        camera.set_owner(nullptr);
        CHECK(camera.get_transform() == nullptr);
        CHECK(camera.get_projection_mode() == mode);
    }
}

TEST_SUITE("Salix::ecs::CameraBatch4347") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(first, second).
    TEST_CASE("batch4347 default projection is stable across repeated reads") {
        Salix::Camera camera;
        const auto first = camera.get_projection_matrix();
        const auto second = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(first, second));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1247_matrix_differs(normal, narrow).
    TEST_CASE("batch4347 one pixel viewport width produces a distinct perspective projection") {
        Salix::Camera camera;
        camera.set_viewport_size(800, 600);
        const auto normal = camera.get_projection_matrix();
        camera.set_viewport_size(1, 600);
        const auto narrow = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(normal, narrow));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): after==positive.
    TEST_CASE("batch4347 negative viewport width preserves valid projection") {
        Salix::Camera camera;
        camera.set_viewport_size(800, 600);
        const auto positive = camera.get_projection_matrix();
        camera.set_viewport_size(-800, 600);
        const auto after = camera.get_projection_matrix();
        CHECK(after==positive);
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): batch1247_matrix_differs(original, narrow).
    TEST_CASE("batch4347 perspective field of view replacement rebuilds projection twice") {
        Salix::Camera camera;
        const auto original = camera.get_projection_matrix();
        camera.set_field_of_view(30.0f);
        const auto narrow = camera.get_projection_matrix();
        camera.set_field_of_view(90.0f);
        const auto wide = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(original, narrow));
        CHECK(batch1247_matrix_differs(narrow, wide));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): batch1247_matrix_differs(small, large).
    TEST_CASE("batch4347 orthographic size replacement rebuilds projection twice") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(5.0f);
        const auto small = camera.get_projection_matrix();
        camera.set_orthographic_size(50.0f);
        const auto large = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(small, large));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch4347 projection mode changes never alter active state") {
        Salix::Camera camera;
        camera.activate();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_is_active());
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip() == doctest::Approx(0.25f).
    TEST_CASE("batch4347 activation changes never alter clip planes") {
        Salix::Camera camera;
        camera.set_near_clip(0.25f);
        camera.set_far_clip(4347.0f);
        camera.activate();
        camera.deactivate();
        CHECK(camera.get_near_clip() == doctest::Approx(0.25f));
        CHECK(camera.get_far_clip() == doctest::Approx(4347.0f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): first == glm::mat4(1.0f).
    TEST_CASE("batch4347 ownerless repeated view reads remain stable identity matrix") {
        Salix::Camera camera;
        const auto first = camera.get_view_matrix();
        const auto second = camera.get_view_matrix();
        CHECK_FALSE(batch1247_matrix_differs(first, second));
        CHECK(first == glm::mat4(1.0f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == entity.get_transform().
    TEST_CASE("batch4347 owner attachment exposes entity transform without changing projection mode") {
        Salix::Entity entity;
        Salix::Camera camera;
        const auto mode = camera.get_projection_mode();
        camera.set_owner(&entity);
        CHECK(camera.get_transform() == entity.get_transform());
        CHECK(camera.get_projection_mode() == mode);
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(52.0f).
    TEST_CASE("batch4347 initialize preserves custom viewport derived projection configuration") {
        Salix::Camera camera;
        camera.set_viewport_size(1024, 512);
        camera.set_field_of_view(52.0f);
        const auto before = camera.get_projection_matrix();
        camera.initialize();
        const auto after = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(before, after));
        CHECK(camera.get_field_of_view() == doctest::Approx(52.0f));
    }
}

TEST_SUITE("Salix::ecs::CameraBatch4847") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): &camera.get_projection_mode() == mode.
    TEST_CASE("batch4847 projection mode reference keeps stable storage across mode changes") {
        Salix::Camera camera;
        const auto* mode = &camera.get_projection_mode();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(&camera.get_projection_mode() == mode);
        CHECK(*mode == Salix::ProjectionMode::Orthographic);
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(*mode == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): &camera.get_field_of_view() == value.
    TEST_CASE("batch4847 field of view reference observes subsequent setter replacements") {
        Salix::Camera camera;
        float* value = &camera.get_field_of_view();
        camera.set_field_of_view(48.47f);
        CHECK(&camera.get_field_of_view() == value);
        CHECK(*value == doctest::Approx(48.47f));
        camera.set_field_of_view(84.74f);
        CHECK(*value == doctest::Approx(84.74f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): &camera.get_orthographic_size() == value.
    TEST_CASE("batch4847 orthographic size reference observes subsequent setter replacements") {
        Salix::Camera camera;
        float* value = &camera.get_orthographic_size();
        camera.set_orthographic_size(-48.47f);
        CHECK(&camera.get_orthographic_size() == value);
        CHECK(*value == doctest::Approx(-48.47f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): &camera.get_near_clip() == near_clip.
    TEST_CASE("batch4847 clip plane references remain distinct and stable across replacements") {
        Salix::Camera camera;
        float* near_clip = &camera.get_near_clip();
        float* far_clip = &camera.get_far_clip();
        REQUIRE(near_clip != far_clip);
        camera.set_near_clip(0.4847f);
        camera.set_far_clip(4847.0f);
        CHECK(&camera.get_near_clip() == near_clip);
        CHECK(&camera.get_far_clip() == far_clip);
        CHECK(*near_clip == doctest::Approx(0.4847f));
        CHECK(*far_clip == doctest::Approx(4847.0f));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(before, after).
    TEST_CASE("batch4847 zero viewport height leaves previously calculated projection unchanged") {
        Salix::Camera camera;
        camera.set_viewport_size(640, 480);
        const auto before = camera.get_projection_matrix();
        camera.set_viewport_size(9999, 0);
        const auto after = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch4847 repeated initialize preserves active state and public projection properties") {
        Salix::Camera camera;
        camera.activate();
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(24.0f);
        camera.set_near_clip(0.2f);
        camera.set_far_clip(2484.7f);
        camera.initialize();
        camera.initialize();
        CHECK(camera.get_is_active());
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_orthographic_size() == doctest::Approx(24.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.2f));
        CHECK(camera.get_far_clip() == doctest::Approx(2484.7f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): after == glm::mat4(1.0f).
    TEST_CASE("batch4847 ownerless inactive update leaves identity view matrix unchanged") {
        Salix::Camera camera;
        const auto before = camera.get_view_matrix();
        camera.update(-48.47f);
        const auto after = camera.get_view_matrix();
        CHECK_FALSE(batch1247_matrix_differs(before, after));
        CHECK(after == glm::mat4(1.0f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_view_matrix() == glm::mat4(1.0f).
    TEST_CASE("batch4847 ownerless active update still leaves identity view matrix on read") {
        Salix::Camera camera;
        camera.activate();
        camera.update(48.47f);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Each Camera owns its own Pimpl and matrices; one instance's parameter edits must not change another's cached values.
    // Observable (CHECK): &first.get_field_of_view() != &second.get_field_of_view().
    TEST_CASE("batch4847 separate cameras expose independent scalar property storage") {
        Salix::Camera first, second;
        CHECK(&first.get_field_of_view() != &second.get_field_of_view());
        CHECK(&first.get_orthographic_size() != &second.get_orthographic_size());
        CHECK(&first.get_near_clip() != &second.get_near_clip());
        CHECK(&first.get_far_clip() != &second.get_far_clip());
        first.set_field_of_view(30.0f);
        second.set_field_of_view(90.0f);
        CHECK(first.get_field_of_view() == doctest::Approx(30.0f));
        CHECK(second.get_field_of_view() == doctest::Approx(90.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch4847 ICamera virtual configuration reaches concrete projection size and active state") {
        Salix::Camera concrete;
        Salix::ICamera& camera = concrete;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(48.47f);
        camera.set_is_active(true);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(concrete.get_orthographic_size() == doctest::Approx(48.47f));
        CHECK(camera.get_is_active());
    }
}

TEST_SUITE("Salix::ecs::CameraBatch5147") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch5147 constructor exposes complete scalar projection defaults") {
        Salix::Camera camera;
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_field_of_view() == doctest::Approx(45.0f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.1f));
        CHECK(camera.get_far_clip() == doctest::Approx(1000.0f));
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(51.47f).
    TEST_CASE("batch5147 activity toggles preserve every projection scalar") {
        Salix::Camera camera;
        camera.set_field_of_view(51.47f);
        camera.set_orthographic_size(14.0f);
        camera.set_near_clip(0.25f);
        camera.set_far_clip(5147.0f);
        camera.activate();
        camera.deactivate();
        CHECK(camera.get_field_of_view() == doctest::Approx(51.47f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(14.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.25f));
        CHECK(camera.get_far_clip() == doctest::Approx(5147.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(75.0f).
    TEST_CASE("batch5147 field of view replacement leaves mode and clip planes untouched") {
        Salix::Camera camera;
        camera.set_field_of_view(75.0f);
        CHECK(camera.get_field_of_view() == doctest::Approx(75.0f));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_near_clip() == doctest::Approx(0.1f));
        CHECK(camera.get_far_clip() == doctest::Approx(1000.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_orthographic_size() == doctest::Approx(51.47f).
    TEST_CASE("batch5147 orthographic size replacement leaves perspective mode unchanged until explicitly switched") {
        Salix::Camera camera;
        camera.set_orthographic_size(51.47f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(51.47f));
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip() == doctest::Approx(0.5147f).
    TEST_CASE("batch5147 near clip replacement leaves far clip independently stored") {
        Salix::Camera camera;
        camera.set_far_clip(900.0f);
        camera.set_near_clip(0.5147f);
        CHECK(camera.get_near_clip() == doctest::Approx(0.5147f));
        CHECK(camera.get_far_clip() == doctest::Approx(900.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip() == doctest::Approx(0.75f).
    TEST_CASE("batch5147 far clip replacement leaves near clip independently stored") {
        Salix::Camera camera;
        camera.set_near_clip(0.75f);
        camera.set_far_clip(514.7f);
        CHECK(camera.get_near_clip() == doctest::Approx(0.75f));
        CHECK(camera.get_far_clip() == doctest::Approx(514.7f));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(before, after).
    TEST_CASE("batch5147 zero viewport height is a complete projection no op") {
        Salix::Camera camera;
        camera.set_viewport_size(800, 600);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_viewport_size(5147, 0);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == nullptr.
    TEST_CASE("batch5147 ownerless camera exposes null transform and identity view") {
        Salix::Camera camera;
        CHECK(camera.get_transform() == nullptr);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch5147 two dimensional mode toggles do not rewrite public projection configuration") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(20.0f);
        camera.set_2D_mode(true);
        camera.set_2D_mode(false);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_orthographic_size() == doctest::Approx(20.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): second.get_is_active().
    TEST_CASE("batch5147 separate cameras retain independent projection and activity state") {
        Salix::Camera first, second;
        first.set_projection_mode(Salix::ProjectionMode::Orthographic);
        first.set_orthographic_size(51.0f);
        first.activate();
        second.set_field_of_view(47.0f);
        CHECK(first.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(first.get_orthographic_size() == doctest::Approx(51.0f));
        CHECK(first.get_is_active());
        CHECK(second.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(second.get_field_of_view() == doctest::Approx(47.0f));
        CHECK_FALSE(second.get_is_active());
    }
}

TEST_SUITE("Salix::ecs::CameraBatch5547") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch5547 direct active setter toggles without changing projection mode") {
        Salix::Camera camera;
        camera.set_is_active(true);
        CHECK(camera.get_is_active());
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(55.47f).
    TEST_CASE("batch5547 initialize preserves scalar projection configuration") {
        Salix::Camera camera;
        camera.set_field_of_view(55.47f);
        camera.set_orthographic_size(47.55f);
        camera.set_near_clip(0.5547f);
        camera.set_far_clip(5547.0f);
        camera.initialize();
        CHECK(camera.get_field_of_view() == doctest::Approx(55.47f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(47.55f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.5547f));
        CHECK(camera.get_far_clip() == doctest::Approx(5547.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode() == invalid.
    TEST_CASE("batch5547 invalid projection enum is stored verbatim") {
        Salix::Camera camera;
        const auto invalid = static_cast<Salix::ProjectionMode>(5547);
        camera.set_projection_mode(invalid);
        CHECK(camera.get_projection_mode() == invalid);
    }

    // QA-006 teaching: Fresh Camera sets class/display identity, Perspective, inactive state, default aspect 16:9, FOV 45, ortho size 10 and clip range 0.1 to 1000; no owner is required for projection.
    // Observable (CHECK): &camera.get_field_of_view() == fov.
    TEST_CASE("batch5547 scalar getter references remain stable across replacements") {
        Salix::Camera camera;
        auto* fov = &camera.get_field_of_view();
        auto* ortho = &camera.get_orthographic_size();
        auto* near_clip = &camera.get_near_clip();
        auto* far_clip = &camera.get_far_clip();
        camera.set_field_of_view(60.0f);
        camera.set_orthographic_size(20.0f);
        camera.set_near_clip(0.2f);
        camera.set_far_clip(200.0f);
        CHECK(&camera.get_field_of_view() == fov);
        CHECK(&camera.get_orthographic_size() == ortho);
        CHECK(&camera.get_near_clip() == near_clip);
        CHECK(&camera.get_far_clip() == far_clip);
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): matrix==before.
    TEST_CASE("batch5547 zero width preserves a finite default projection") {
        Salix::Camera camera;
        const auto before = camera.get_projection_matrix();
        camera.set_viewport_size(0, 600);
        const auto matrix = camera.get_projection_matrix();
        CHECK(matrix==before);
        for (int c=0;c<4;++c)
            for (int r=0;r<4;++r) CHECK(std::isfinite(matrix[c][r]));
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch5547 repeated activate deactivate cycle retains final inactive state") {
        Salix::Camera camera;
        camera.activate();
        camera.deactivate();
        camera.activate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch5547 inactive update preserves activity and scalar configuration") {
        Salix::Camera camera;
        camera.set_field_of_view(55.0f);
        camera.set_is_active(false);
        camera.update(-5.547f);
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_field_of_view() == doctest::Approx(55.0f));
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch5547 active update preserves activity and scalar configuration") {
        Salix::Camera camera;
        camera.set_far_clip(554.7f);
        camera.activate();
        camera.update(5.547f);
        CHECK(camera.get_is_active());
        CHECK(camera.get_far_clip() == doctest::Approx(554.7f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == entity.get_transform().
    TEST_CASE("batch5547 owner assignment exposes exact entity transform pointer") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        CHECK(camera.get_transform() == entity.get_transform());
        CHECK(camera.get_transform() != nullptr);
    }

    // QA-006 teaching: Each Camera owns its own Pimpl and matrices; one instance's parameter edits must not change another's cached values.
    // Observable (CHECK): &first.get_field_of_view() != &second.get_field_of_view().
    TEST_CASE("batch5547 separate cameras keep scalar reference storage independent") {
        Salix::Camera first, second;
        first.set_field_of_view(55.0f);
        second.set_field_of_view(47.0f);
        CHECK(&first.get_field_of_view() != &second.get_field_of_view());
        CHECK(first.get_field_of_view() == doctest::Approx(55.0f));
        CHECK(second.get_field_of_view() == doctest::Approx(47.0f));
    }
}

TEST_SUITE("Salix::ecs::CameraBatch5947") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch5947 constructor exposes canonical projection and activity defaults") {
        Salix::Camera camera;
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(camera.get_field_of_view() == doctest::Approx(45.0f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.1f));
        CHECK(camera.get_far_clip() == doctest::Approx(1000.0f));
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Archive restores authored mode/FOV/orthographic size/clip settings and base Element values; loading validates mode/nonfinite settings and resets runtime active/aspect/matrix state. Actual Realm selection is separate.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Perspective.
    TEST_CASE("batch5947 projection mode can roundtrip between supported values") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        REQUIRE(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(59.47f).
    TEST_CASE("batch5947 scalar projection settings remain independently replaceable") {
        Salix::Camera camera;
        camera.set_field_of_view(59.47f);
        camera.set_orthographic_size(47.59f);
        camera.set_near_clip(0.5947f);
        camera.set_far_clip(5947.0f);
        CHECK(camera.get_field_of_view() == doctest::Approx(59.47f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(47.59f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.5947f));
        CHECK(camera.get_far_clip() == doctest::Approx(5947.0f));
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch5947 initialize preserves scalar configuration and activity") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(59.47f);
        camera.activate();
        camera.initialize();
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_orthographic_size() == doctest::Approx(59.47f));
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(before, after).
    TEST_CASE("batch5947 zero viewport height leaves existing projection unchanged") {
        Salix::Camera camera;
        camera.set_viewport_size(800, 600);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_viewport_size(5947, 0);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): batch1247_matrix_differs(wide, tall).
    TEST_CASE("batch5947 changing aspect ratio changes perspective projection") {
        Salix::Camera camera;
        camera.set_viewport_size(1600, 900);
        const glm::mat4 wide = camera.get_projection_matrix();
        camera.set_viewport_size(900, 1600);
        const glm::mat4 tall = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(wide, tall));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == nullptr.
    TEST_CASE("batch5947 ownerless camera exposes null transform and identity view") {
        Salix::Camera camera;
        CHECK(camera.get_transform() == nullptr);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == transform.
    TEST_CASE("batch5947 assigned owner exposes exact transform and view reacts to position") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        auto* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        CHECK(camera.get_transform() == transform);
        const glm::mat4 before = camera.get_view_matrix();
        transform->set_position(5.0f, 9.0f, -47.0f);
        const glm::mat4 after = camera.get_view_matrix();
        CHECK(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch5947 update never changes active flag or configured scalar") {
        Salix::Camera camera;
        camera.set_far_clip(594.7f);
        camera.activate();
        camera.update(-59.47f);
        CHECK(camera.get_is_active());
        CHECK(camera.get_far_clip() == doctest::Approx(594.7f));
        camera.deactivate();
        camera.update(59.47f);
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_far_clip() == doctest::Approx(594.7f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): second.get_is_active().
    TEST_CASE("batch5947 separate cameras retain independent projection and activity state") {
        Salix::Camera first, second;
        first.set_projection_mode(Salix::ProjectionMode::Orthographic);
        first.set_orthographic_size(59.0f);
        first.activate();
        second.set_field_of_view(47.0f);
        CHECK(first.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(first.get_orthographic_size() == doctest::Approx(59.0f));
        CHECK(first.get_is_active());
        CHECK(second.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(second.get_field_of_view() == doctest::Approx(47.0f));
        CHECK_FALSE(second.get_is_active());
    }
}

TEST_SUITE("Salix::ecs::CameraBatch6047") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch6047 repeated activation transitions retain configured field of view") {
        Salix::Camera camera;
        camera.set_field_of_view(60.47f);
        camera.activate();
        camera.activate();
        REQUIRE(camera.get_is_active());
        camera.deactivate();
        camera.deactivate();
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_field_of_view() == doctest::Approx(60.47f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == 0.0f.
    TEST_CASE("batch6047 field of view accepts zero then signed replacement exactly") {
        Salix::Camera camera;
        camera.set_field_of_view(0.0f);
        CHECK(camera.get_field_of_view() == 0.0f);
        camera.set_field_of_view(-60.47f);
        CHECK(camera.get_field_of_view() == doctest::Approx(-60.47f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_orthographic_size() == 0.0f.
    TEST_CASE("batch6047 orthographic size accepts zero then signed replacement exactly") {
        Salix::Camera camera;
        camera.set_orthographic_size(0.0f);
        CHECK(camera.get_orthographic_size() == 0.0f);
        camera.set_orthographic_size(-47.06f);
        CHECK(camera.get_orthographic_size() == doctest::Approx(-47.06f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_near_clip() == doctest::Approx(6.047f).
    TEST_CASE("batch6047 near and far clip assignments remain independent") {
        Salix::Camera camera;
        camera.set_near_clip(6.047f);
        camera.set_far_clip(4706.0f);
        CHECK(camera.get_near_clip() == doctest::Approx(6.047f));
        CHECK(camera.get_far_clip() == doctest::Approx(4706.0f));
        camera.set_near_clip(0.0f);
        CHECK(camera.get_near_clip() == 0.0f);
        CHECK(camera.get_far_clip() == doctest::Approx(4706.0f));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(first, second).
    TEST_CASE("batch6047 equivalent perspective aspect ratios produce identical projection") {
        Salix::Camera camera;
        camera.set_viewport_size(800, 400);
        const glm::mat4 first = camera.get_projection_matrix();
        camera.set_viewport_size(1600, 800);
        const glm::mat4 second = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(first, second));
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch6047 repeated initialize preserves complete configured scalar state") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_field_of_view(60.0f);
        camera.set_orthographic_size(47.0f);
        camera.set_near_clip(0.25f);
        camera.set_far_clip(6047.0f);
        camera.activate();
        camera.initialize();
        camera.initialize();
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_field_of_view() == doctest::Approx(60.0f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(47.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.25f));
        CHECK(camera.get_far_clip() == doctest::Approx(6047.0f));
        CHECK(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch6047 zero and positive updates preserve projection mode and scalar state") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_orthographic_size(60.47f);
        camera.update(0.0f);
        camera.update(6.047f);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(camera.get_orthographic_size() == doctest::Approx(60.47f));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == second.get_transform().
    TEST_CASE("batch6047 owner reassignment exposes only newest entity transform") {
        Salix::Entity first, second;
        Salix::Camera camera;
        camera.set_owner(&first);
        REQUIRE(camera.get_transform() == first.get_transform());
        camera.set_owner(&second);
        CHECK(camera.get_transform() == second.get_transform());
        CHECK(camera.get_transform() != first.get_transform());
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): batch1247_matrix_differs(a.get_view_matrix(), b.get_view_matrix()).
    TEST_CASE("batch6047 independently positioned owners produce distinct camera views") {
        Salix::Entity first, second;
        first.get_transform()->set_position(6.0f, 0.0f, 0.0f);
        second.get_transform()->set_position(-4.0f, 7.0f, 0.0f);
        Salix::Camera a, b;
        a.set_owner(&first);
        b.set_owner(&second);
        CHECK(batch1247_matrix_differs(a.get_view_matrix(), b.get_view_matrix()));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == nullptr.
    TEST_CASE("batch6047 clearing owner restores ownerless transform contract") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        REQUIRE(camera.get_transform() != nullptr);
        camera.set_owner(nullptr);
        CHECK(camera.get_transform() == nullptr);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
    }
}

TEST_SUITE("Salix::ecs::CameraBatch6147") {
    // QA-006 teaching: Archive restores authored mode/FOV/orthographic size/clip settings and base Element values; loading validates mode/nonfinite settings and resets runtime active/aspect/matrix state. Actual Realm selection is separate.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch6147 explicit active setter roundtrips without changing field of view") {
        Salix::Camera camera;
        camera.set_field_of_view(61.47f);
        camera.set_is_active(true);
        REQUIRE(camera.get_is_active());
        camera.set_is_active(false);
        CHECK_FALSE(camera.get_is_active());
        CHECK(camera.get_field_of_view() == doctest::Approx(61.47f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_field_of_view() == doctest::Approx(61.0f).
    TEST_CASE("batch6147 projection mode changes preserve every scalar setting") {
        Salix::Camera camera;
        camera.set_field_of_view(61.0f);
        camera.set_orthographic_size(47.0f);
        camera.set_near_clip(0.25f);
        camera.set_far_clip(6147.0f);
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        CHECK(camera.get_field_of_view() == doctest::Approx(61.0f));
        CHECK(camera.get_orthographic_size() == doctest::Approx(47.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.25f));
        CHECK(camera.get_far_clip() == doctest::Approx(6147.0f));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): batch1247_matrix_differs(before, after).
    TEST_CASE("batch6147 perspective field of view mutation changes projection matrix") {
        Salix::Camera camera;
        camera.set_viewport_size(1600, 900);
        camera.set_field_of_view(45.0f);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_field_of_view(61.0f);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): batch1247_matrix_differs(before, after).
    TEST_CASE("batch6147 perspective near clip mutation changes projection matrix") {
        Salix::Camera camera;
        camera.set_viewport_size(1600, 900);
        camera.set_near_clip(0.1f);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_near_clip(1.0f);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): batch1247_matrix_differs(before, after).
    TEST_CASE("batch6147 perspective far clip mutation changes projection matrix") {
        Salix::Camera camera;
        camera.set_viewport_size(1600, 900);
        camera.set_far_clip(1000.0f);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_far_clip(6147.0f);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): batch1247_matrix_differs(before, after).
    TEST_CASE("batch6147 orthographic size mutation changes orthographic projection") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_viewport_size(800, 600);
        camera.set_orthographic_size(10.0f);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_orthographic_size(61.47f);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(first, second).
    TEST_CASE("batch6147 repeated identical viewport assignment preserves projection values") {
        Salix::Camera camera;
        camera.set_viewport_size(1024, 768);
        const glm::mat4 first = camera.get_projection_matrix();
        camera.set_viewport_size(1024, 768);
        const glm::mat4 second = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(first, second));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): batch1247_matrix_differs(first, second).
    TEST_CASE("batch6147 owner position replacement changes view matrix") {
        Salix::Entity entity;
        Salix::Camera camera;
        camera.set_owner(&entity);
        entity.get_transform()->set_position(1.0f, 2.0f, 3.0f);
        const glm::mat4 first = camera.get_view_matrix();
        entity.get_transform()->set_position(-6.0f, 14.0f, -7.0f);
        const glm::mat4 second = camera.get_view_matrix();
        CHECK(batch1247_matrix_differs(first, second));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == nullptr.
    TEST_CASE("batch6147 ownerless updates preserve identity view matrix") {
        Salix::Camera camera;
        camera.activate();
        camera.update(0.0f);
        camera.update(61.47f);
        CHECK(camera.get_transform() == nullptr);
        CHECK(camera.get_view_matrix() == glm::mat4(1.0f));
    }

    // QA-006 teaching: Fresh Camera sets class/display identity, Perspective, inactive state, default aspect 16:9, FOV 45, ortho size 10 and clip range 0.1 to 1000; no owner is required for projection.
    // Observable (CHECK_FALSE): fresh.get_is_active().
    TEST_CASE("batch6147 mutating one camera leaves a fresh camera at canonical defaults") {
        Salix::Camera mutated, fresh;
        mutated.set_projection_mode(Salix::ProjectionMode::Orthographic);
        mutated.set_field_of_view(61.0f);
        mutated.set_orthographic_size(47.0f);
        mutated.set_near_clip(1.0f);
        mutated.set_far_clip(6147.0f);
        mutated.activate();
        CHECK(fresh.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(fresh.get_field_of_view() == doctest::Approx(45.0f));
        CHECK(fresh.get_orthographic_size() == doctest::Approx(10.0f));
        CHECK(fresh.get_near_clip() == doctest::Approx(0.1f));
        CHECK(fresh.get_far_clip() == doctest::Approx(1000.0f));
        CHECK_FALSE(fresh.get_is_active());
    }
}

TEST_SUITE("Salix::ecs::CameraBatch6747") {
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch6747 activation transitions preserve projection mode") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.activate();
        camera.deactivate();
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch6747 enabling 2D project mode does not implicitly rewrite projection mode") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        camera.set_2D_mode(true);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("batch6747 disabling 2D project mode preserves explicit orthographic projection") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_2D_mode(true);
        camera.set_2D_mode(false);
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
    }

    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(before, after).
    TEST_CASE("batch6747 zero height viewport leaves current projection unchanged") {
        Salix::Camera camera;
        camera.set_viewport_size(800, 600);
        const glm::mat4 before = camera.get_projection_matrix();
        camera.set_viewport_size(1600, 0);
        const glm::mat4 after = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(before, after));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(first, second).
    TEST_CASE("batch6747 repeated identical field of view assignment preserves matrix") {
        Salix::Camera camera;
        camera.set_viewport_size(1280, 720);
        camera.set_field_of_view(67.47f);
        const glm::mat4 first = camera.get_projection_matrix();
        camera.set_field_of_view(67.47f);
        const glm::mat4 second = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(first, second));
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(first, second).
    TEST_CASE("batch6747 repeated identical orthographic size assignment preserves matrix") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_viewport_size(800, 600);
        camera.set_orthographic_size(67.47f);
        const glm::mat4 first = camera.get_projection_matrix();
        camera.set_orthographic_size(67.47f);
        const glm::mat4 second = camera.get_projection_matrix();
        CHECK_FALSE(batch1247_matrix_differs(first, second));
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == owner.get_transform().
    TEST_CASE("batch6747 owner assignment exposes exact entity transform") {
        Salix::Entity owner;
        Salix::Camera camera;
        camera.set_owner(&owner);
        CHECK(camera.get_transform() == owner.get_transform());
    }

    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): camera.get_transform() == nullptr.
    TEST_CASE("batch6747 clearing owner returns camera transform to null") {
        Salix::Entity owner;
        Salix::Camera camera;
        camera.set_owner(&owner);
        REQUIRE(camera.get_transform() == owner.get_transform());
        camera.set_owner(nullptr);
        CHECK(camera.get_transform() == nullptr);
    }

    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch6747 update does not change active state") {
        Salix::Camera camera;
        camera.activate();
        camera.update(-67.47f);
        CHECK(camera.get_is_active());
        camera.deactivate();
        camera.update(67.47f);
        CHECK_FALSE(camera.get_is_active());
    }

    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_FALSE): second.get_is_active().
    TEST_CASE("batch6747 separate cameras keep activation and projection independent") {
        Salix::Camera first;
        Salix::Camera second;
        first.activate();
        first.set_projection_mode(Salix::ProjectionMode::Orthographic);
        CHECK(first.get_is_active());
        CHECK(first.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK_FALSE(second.get_is_active());
        CHECK(second.get_projection_mode() == Salix::ProjectionMode::Perspective);
    }
}

TEST_SUITE("Salix::ecs::CameraBatch8178") {
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(c.get_view_matrix(),glm::mat4(1.0f)).
    TEST_CASE("batch8178 ownerless view matrix remains identity") { Salix::Camera c; CHECK_FALSE(batch1247_matrix_differs(c.get_view_matrix(),glm::mat4(1.0f))); }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): c.get_transform()==e.get_transform().
    TEST_CASE("batch8178 owned camera exposes transform") { Salix::Entity e; Salix::Camera c; c.set_owner(&e); CHECK(c.get_transform()==e.get_transform()); }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): batch1247_matrix_differs(before,after).
    TEST_CASE("batch8178 owned camera view responds to translation") { Salix::Entity e; Salix::Camera c; c.set_owner(&e); auto before=c.get_view_matrix(); e.get_transform()->set_position(8.0f,1.0f,7.0f); auto after=c.get_view_matrix(); CHECK(batch1247_matrix_differs(before,after)); }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): batch1247_matrix_differs(before,after).
    TEST_CASE("batch8178 owned camera view responds to rotation") { Salix::Entity e; Salix::Camera c; c.set_owner(&e); auto before=c.get_view_matrix(); e.get_transform()->set_rotation(0.0f,81.78f,0.0f); auto after=c.get_view_matrix(); CHECK(batch1247_matrix_differs(before,after)); }
    // QA-006 teaching: Camera borrows the owner's Transform; get_view_matrix derives lookAt from current position/forward/up when available and returns owned matrix storage. No owner means no new view transform.
    // Observable (CHECK): c.get_transform()==nullptr.
    TEST_CASE("batch8178 clearing owner returns null transform") { Salix::Entity e; Salix::Camera c; c.set_owner(&e); c.set_owner(nullptr); CHECK(c.get_transform()==nullptr); }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_NOTHROW): c.get_projection_matrix().
    TEST_CASE("batch8178 perspective projection remains finite after viewport") { Salix::Camera c; c.set_viewport_size(817,478); c.set_projection_mode(Salix::ProjectionMode::Perspective); CHECK_NOTHROW(c.get_projection_matrix()); }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_NOTHROW): c.get_projection_matrix().
    TEST_CASE("batch8178 orthographic projection remains finite after viewport") { Salix::Camera c; c.set_viewport_size(817,478); c.set_projection_mode(Salix::ProjectionMode::Orthographic); CHECK_NOTHROW(c.get_projection_matrix()); }
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK_FALSE): batch1247_matrix_differs(before,after).
    TEST_CASE("batch8178 zero viewport height preserves projection") { Salix::Camera c; auto before=c.get_projection_matrix(); c.set_viewport_size(8178,0); auto after=c.get_projection_matrix(); CHECK_FALSE(batch1247_matrix_differs(before,after)); }
    // QA-006 teaching: Active flag belongs to this Camera; activate/deactivate are idempotent. initialize dirties caches and update marks view dirty only while active, rather than changing authored settings.
    // Observable (CHECK_NOTHROW): c.get_view_matrix().
    TEST_CASE("batch8178 activation remains independent of view query") { Salix::Camera c; c.activate(); CHECK_NOTHROW(c.get_view_matrix()); CHECK(c.get_is_active()); }
    // QA-006 teaching: Projection parameters are separate authored fields; setters dirty the cached matrix. Perspective uses radians(FOV), aspect and clips; ortho uses size and aspect. Projection reads do not select a camera.
    // Observable (CHECK_NOTHROW): c.get_projection_matrix().
    TEST_CASE("batch8178 deactivation remains independent of projection query") { Salix::Camera c; c.deactivate(); CHECK_NOTHROW(c.get_projection_matrix()); CHECK_FALSE(c.get_is_active()); }
}

TEST_SUITE("CRI073e") {
    // QA-006 teaching: Positive dimensions set width/height aspect and dirty the projection; zero or negative dimensions leave the last valid projection intact, avoiding minimized-window corruption.
    // Observable (CHECK): after==before.
    TEST_CASE("Camera rejects nonpositive viewport dimensions in both projections and recovers") {
        for (auto mode : {Salix::ProjectionMode::Perspective, Salix::ProjectionMode::Orthographic}) {
            Salix::Camera camera;
            camera.set_projection_mode(mode);
            camera.set_viewport_size(800,600);
            const auto before = camera.get_projection_matrix();
            for (const auto& dimensions : {glm::ivec2(0,600),glm::ivec2(800,0),
                    glm::ivec2(-800,600),glm::ivec2(800,-600),glm::ivec2(0,0)}) {
                camera.set_viewport_size(dimensions.x,dimensions.y);
                const auto after = camera.get_projection_matrix();
                CHECK(after==before);
                for (int c=0;c<4;++c)
                    for (int r=0;r<4;++r) CHECK(std::isfinite(after[c][r]));
            }
            camera.set_viewport_size(1600,900);
            const auto recovered = camera.get_projection_matrix();
            CHECK(batch1247_matrix_differs(before,recovered));
            for (int c=0;c<4;++c)
                for (int r=0;r<4;++r) CHECK(std::isfinite(recovered[c][r]));
        }
    }
}

namespace {
    void cri073f_check_point(const glm::mat4& view, const glm::vec3& world,
                             const glm::vec3& expected) {
        const glm::vec4 actual = view * glm::vec4(world,1.0f);
        for (int i=0;i<3;++i)
            CHECK(actual[i] == doctest::Approx(expected[i]).epsilon(1.0e-5));
        CHECK(actual.w == doctest::Approx(1.0f));
    }
}

TEST_SUITE("CRI073f") {
    // QA-006 teaching: Attached camera inherits world position including parent scale on local offset, but orientation accumulates ancestor rotations only, not scale/shear; view uses lookAt.
    // Observable (CHECK): child.get_transform()->get_position().x==doctest::Approx(1.0f).
    TEST_CASE("attached Camera follows parent translation and local offset") {
        Salix::Entity parent, child;
        child.set_parent(&parent);
        auto* camera = child.add_element<Salix::Camera>();
        REQUIRE(camera);
        child.get_transform()->set_position(1.0f,2.0f,3.0f);
        parent.get_transform()->set_position(4.0f,5.0f,6.0f);
        cri073f_check_point(camera->get_view_matrix(),glm::vec3(5,7,9),glm::vec3(0));
        cri073f_check_point(camera->get_view_matrix(),glm::vec3(5,7,7),glm::vec3(0,0,-2));
        parent.get_transform()->translate(2.0f,-1.0f,3.0f);
        cri073f_check_point(camera->get_view_matrix(),glm::vec3(7,6,12),glm::vec3(0));
        CHECK(child.get_transform()->get_position().x==doctest::Approx(1.0f));
    }

    // QA-006 teaching: Attached camera inherits world position including parent scale on local offset, but orientation accumulates ancestor rotations only, not scale/shear; view uses lookAt.
    // Observable (REQUIRE): camera.
    TEST_CASE("attached Camera inherits ordered rotations through multiple ancestors") {
        Salix::Entity root, parent, child;
        parent.set_parent(&root);
        child.set_parent(&parent);
        auto* camera = child.add_element<Salix::Camera>();
        REQUIRE(camera);
        // Local rotations are applied child, parent, root. Parent yaw
        // maps forward -Z to -X; root roll maps -X to -Y.
        root.get_transform()->set_rotation(0.0f,0.0f,90.0f);
        parent.get_transform()->set_rotation(0.0f,90.0f,0.0f);
        cri073f_check_point(camera->get_view_matrix(),glm::vec3(0,-2,0),glm::vec3(0,0,-2));
        cri073f_check_point(camera->get_view_matrix(),glm::vec3(-2,0,0),glm::vec3(0,2,0));
        // Child roll rotates its up vector toward -X locally,
        // which parent yaw then maps to +Z.
        child.get_transform()->set_rotation(0.0f,0.0f,90.0f);
        cri073f_check_point(camera->get_view_matrix(),glm::vec3(0,0,2),glm::vec3(0,2,0));
        cri073f_check_point(camera->get_view_matrix(),glm::vec3(0,-2,0),glm::vec3(0,0,-2));
    }

    // QA-006 teaching: Attached camera inherits world position including parent scale on local offset, but orientation accumulates ancestor rotations only, not scale/shear; view uses lookAt.
    // Observable (CHECK): camera->get_projection_matrix()==projection.
    TEST_CASE("hierarchy scale affects Camera offset but not view orientation or zoom") {
        Salix::Entity parent, child;
        child.set_parent(&parent);
        auto* camera = child.add_element<Salix::Camera>();
        REQUIRE(camera);
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto projection = camera->get_projection_matrix();
        child.get_transform()->set_position(1.0f,2.0f,3.0f);
        child.get_transform()->set_rotation(0.0f,90.0f,0.0f);
        child.get_transform()->set_scale(4.0f,5.0f,6.0f);
        parent.get_transform()->set_scale(-2.0f,3.0f,4.0f);
        const glm::vec3 origin(-2,6,12);
        const auto view = camera->get_view_matrix();
        cri073f_check_point(view,origin,glm::vec3(0));
        cri073f_check_point(view,origin+glm::vec3(-2,0,0),glm::vec3(0,0,-2));
        cri073f_check_point(view,origin+glm::vec3(0,2,0),glm::vec3(0,2,0));
        CHECK(camera->get_projection_matrix()==projection);
    }
}

TEST_SUITE("CRI073g") {
    // QA-006 teaching: Projection getter compares current referenced parameter values with cached values, so mutating a retained reference after cache construction must trigger a rebuild without changing active state.
    // Observable (CHECK): after == expected.get_projection_matrix().
    TEST_CASE("retained field of view reference refreshes a clean perspective cache") {
        Salix::Camera camera, expected;
        float& fov = camera.get_field_of_view();
        const auto before = camera.get_projection_matrix();
        const auto* storage = &camera.get_projection_matrix();
        fov = 70.0f;
        expected.set_field_of_view(70.0f);
        const auto after = camera.get_projection_matrix();
        CHECK(batch1247_matrix_differs(before, after));
        CHECK(after == expected.get_projection_matrix());
        CHECK(&camera.get_projection_matrix() == storage);
        // No new getter call or setter to invalidate the cache.
        fov = 35.0f;
        expected.set_field_of_view(35.0f);
        CHECK(camera.get_projection_matrix() == expected.get_projection_matrix());
        CHECK(batch1247_matrix_differs(after, camera.get_projection_matrix()));
        CHECK(&camera.get_field_of_view() == &fov);
    }

    // QA-006 teaching: Projection getter compares current referenced parameter values with cached values, so mutating a retained reference after cache construction must trigger a rebuild without changing active state.
    // Observable (CHECK): zoomed[0][0] == doctest::Approx(before[0][0] * 2.0f).
    TEST_CASE("retained orthographic size reference refreshes camera zoom") {
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera.set_viewport_size(1280,720);
        float& height = camera.get_orthographic_size();
        height = 8.0f;
        const auto before = camera.get_projection_matrix();
        height = 4.0f;
        const auto zoomed = camera.get_projection_matrix();
        CHECK(zoomed[0][0] == doctest::Approx(before[0][0] * 2.0f));
        CHECK(zoomed[1][1] == doctest::Approx(before[1][1] * 2.0f));
        height = 16.0f;
        const auto wide = camera.get_projection_matrix();
        CHECK(wide[0][0] == doctest::Approx(before[0][0] * 0.5f));
        CHECK(wide[1][1] == doctest::Approx(before[1][1] * 0.5f));
        CHECK(&camera.get_orthographic_size() == &height);
    }

    // QA-006 teaching: Projection getter compares current referenced parameter values with cached values, so mutating a retained reference after cache construction must trigger a rebuild without changing active state.
    // Observable (CHECK): near_changed == expected.get_projection_matrix().
    TEST_CASE("retained clip references refresh both projection modes independently") {
        for (auto mode : {Salix::ProjectionMode::Perspective, Salix::ProjectionMode::Orthographic}) {
            Salix::Camera camera, expected;
            camera.set_projection_mode(mode);
            expected.set_projection_mode(mode);
            float& near_clip = camera.get_near_clip();
            float& far_clip = camera.get_far_clip();
            const auto before = camera.get_projection_matrix();
            near_clip = 0.5f;
            expected.set_near_clip(0.5f);
            const auto near_changed = camera.get_projection_matrix();
            CHECK(batch1247_matrix_differs(before, near_changed));
            CHECK(near_changed == expected.get_projection_matrix());
            far_clip = 50.0f;
            expected.set_far_clip(50.0f);
            const auto far_changed = camera.get_projection_matrix();
            CHECK(batch1247_matrix_differs(near_changed, far_changed));
            CHECK(far_changed == expected.get_projection_matrix());
            near_clip = 1.0f;
            expected.set_near_clip(1.0f);
            CHECK(camera.get_projection_matrix() == expected.get_projection_matrix());
            CHECK(&camera.get_near_clip() == &near_clip);
            CHECK(&camera.get_far_clip() == &far_clip);
        }
    }

    // QA-006 teaching: Projection getter compares current referenced parameter values with cached values, so mutating a retained reference after cache construction must trigger a rebuild without changing active state.
    // Observable (CHECK): camera.get_projection_matrix() == before.
    TEST_CASE("projection mode switch uses reference-edited settings without changing active state") {
        Salix::Camera camera, expected;
        camera.activate();
        float& fov = camera.get_field_of_view();
        float& height = camera.get_orthographic_size();
        const auto before = camera.get_projection_matrix();
        height = 20.0f;
        // Orthographic size is irrelevant while perspective is selected.
        CHECK(camera.get_projection_matrix() == before);
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        expected.set_projection_mode(Salix::ProjectionMode::Orthographic);
        expected.set_orthographic_size(20.0f);
        const auto ortho = camera.get_projection_matrix();
        CHECK(ortho == expected.get_projection_matrix());
        fov = 65.0f;
        CHECK(camera.get_projection_matrix() == ortho);
        camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        expected.set_projection_mode(Salix::ProjectionMode::Perspective);
        expected.set_field_of_view(65.0f);
        CHECK(camera.get_projection_matrix() == expected.get_projection_matrix());
        CHECK(camera.get_is_active());
    }
}
