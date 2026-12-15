// QA-006: CameraPreset changes a real Camera's projection and its owner's Transform orientation, not a global scene or immutable screenshot.
// Axis projection tests use square logical viewport and GLM view/projection matrices to verify geometric isometric/dimetric ratios, not actual GPU pixels.
// The Camera borrows its owning Entity; unknown presets and unowned cameras must not mutate existing state.
#include <doctest.h>
#include <Salix/ecs/CameraPresets.h>
#include <Salix/ecs/Entity.h>
#include <cmath>
#include <initializer_list>

namespace {
    using namespace Salix;

    // Square logical canvas: NDC X/Y have the same screen scale.
    glm::vec2 projected_axis(Camera& camera, const glm::vec3& axis) {
        return glm::vec2(camera.get_projection_matrix() *
            camera.get_view_matrix() * glm::vec4(axis, 0.0f));
    }

    void check_vector(const glm::vec3& actual, const glm::vec3& expected) {
        CHECK(actual.x == doctest::Approx(expected.x).epsilon(0.0001));
        CHECK(actual.y == doctest::Approx(expected.y).epsilon(0.0001));
        CHECK(actual.z == doctest::Approx(expected.z).epsilon(0.0001));
    }
}

TEST_SUITE("CRI074p") {
    using namespace Salix;

    // QA-006 teaching: Basic Perspective, Orthographic and SideScrolling presets reuse the existing projection enums and reset expected forward direction.
    TEST_CASE("ordinary and side-scrolling presets use existing projection modes") {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        for (const auto preset : {CameraPreset::Perspective, CameraPreset::Orthographic,
                                  CameraPreset::SideScrolling}) {
            owner.get_transform()->set_rotation(10.0f, 20.0f, 30.0f);
            REQUIRE(apply_camera_preset(camera, preset));
            CHECK(camera.get_projection_mode() == (preset == CameraPreset::Perspective
                ? ProjectionMode::Perspective : ProjectionMode::Orthographic));
            check_vector(owner.get_transform()->get_forward(), {0.0f, 0.0f, -1.0f});
        }
    }

    // QA-006 teaching: FirstPerson and ThirdPerson are perspective orientations that remain editable after applying a preset.
    TEST_CASE("first and third person provide editable perspective orientations") {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        REQUIRE(apply_camera_preset(camera, CameraPreset::FirstPerson));
        CHECK(camera.get_projection_mode() == ProjectionMode::Perspective);
        check_vector(owner.get_transform()->get_forward(), {0.0f, 0.0f, -1.0f});
        REQUIRE(apply_camera_preset(camera, CameraPreset::ThirdPerson));
        CHECK(camera.get_projection_mode() == ProjectionMode::Perspective);
        check_vector(owner.get_transform()->get_forward(),
            {0.0f, -0.258819045f, -0.965925826f});
    }

    // QA-006 teaching: Isometric projection should render the three world axes at equal lengths and expected inter-axis angle on a square logical canvas.
    TEST_CASE("isometric camera projects three principal axes at equal lengths") {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        camera.set_viewport_size(100, 100);
        camera.set_orthographic_size(10.0f);
        REQUIRE(apply_camera_preset(camera, CameraPreset::Isometric));
        CHECK(camera.get_projection_mode() == ProjectionMode::Orthographic);
        const float diagonal = 1.0f / std::sqrt(3.0f);
        check_vector(owner.get_transform()->get_forward(), {-diagonal, -diagonal, -diagonal});
        const auto x = projected_axis(camera, {1,0,0});
        const auto y = projected_axis(camera, {0,1,0});
        const auto z = projected_axis(camera, {0,0,1});
        const float expected = 0.2f * std::sqrt(2.0f / 3.0f);
        CHECK(glm::length(x) == doctest::Approx(expected));
        CHECK(glm::length(y) == doctest::Approx(expected));
        CHECK(glm::length(z) == doctest::Approx(expected));
        CHECK(glm::dot(x, -z) / (glm::length(x) * glm::length(z)) == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Dimetric 2:1 uses orthographic projection with opposing half-slope ground axes rather than a generic isometric pose.
    TEST_CASE("dimetric camera projects ground axes at two to one tile slopes") {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        camera.set_viewport_size(100, 100);
        REQUIRE(apply_camera_preset(camera, CameraPreset::Dimetric2To1));
        CHECK(camera.get_projection_mode() == ProjectionMode::Orthographic);
        const auto x = projected_axis(camera, {1,0,0});
        const auto z = projected_axis(camera, {0,0,1});
        REQUIRE(std::abs(x.x) > 0.01f);
        REQUIRE(std::abs(z.x) > 0.01f);
        CHECK(x.y / x.x == doctest::Approx(-0.5f));
        CHECK(z.y / z.x == doctest::Approx(0.5f));
        CHECK(glm::length(x) == doctest::Approx(glm::length(z)));
    }

    // QA-006 teaching: TopDown orients camera forward along -Y, keeps a finite view matrix and valid orthogonal handedness.
    TEST_CASE("top-down camera looks along negative Y with a finite view") {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        REQUIRE(apply_camera_preset(camera, CameraPreset::TopDown));
        CHECK(camera.get_projection_mode() == ProjectionMode::Orthographic);
        check_vector(owner.get_transform()->get_forward(), {0.0f,-1.0f,0.0f});
        check_vector(owner.get_transform()->get_up(), {0.0f,0.0f,-1.0f});
        const auto& view = camera.get_view_matrix();
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r) CHECK(std::isfinite(view[c][r]));
        CHECK(glm::determinant(view) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Applying preset changes orientation/projection but preserves position, scale, clip planes, FOV, ortho size and active flag so authors can edit afterward.
    TEST_CASE("applying a preset preserves authored non-orientation settings and permits edits") {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        auto* transform = owner.get_transform();
        transform->set_position(3.0f, 5.0f, 7.0f);
        transform->set_scale(2.0f, 3.0f, 4.0f);
        camera.set_orthographic_size(24.0f);
        camera.set_field_of_view(65.0f);
        camera.set_near_clip(0.5f);
        camera.set_far_clip(250.0f);
        camera.activate();
        REQUIRE(apply_camera_preset(camera, CameraPreset::Isometric));
        check_vector(transform->get_position().to_glm(), {3,5,7});
        check_vector(transform->get_scale().to_glm(), {2,3,4});
        CHECK(camera.get_orthographic_size() == doctest::Approx(24.0f));
        CHECK(camera.get_field_of_view() == doctest::Approx(65.0f));
        CHECK(camera.get_near_clip() == doctest::Approx(0.5f));
        CHECK(camera.get_far_clip() == doctest::Approx(250.0f));
        CHECK(camera.get_is_active());
        transform->set_rotation(0.0f, 0.0f, 90.0f);
        camera.set_orthographic_size(12.0f);
        check_vector(transform->get_up(), {-1,0,0});
        CHECK(camera.get_orthographic_size() == doctest::Approx(12.0f));
    }

    // QA-006 teaching: Preset application to one camera must not activate or change another Camera, its owner or matrix.
    TEST_CASE("presets change only the explicitly selected camera") {
        Entity first_owner;
        Entity second_owner;
        Camera first;
        Camera second;
        first.set_owner(&first_owner);
        second.set_owner(&second_owner);
        second.activate();
        const auto before = second.get_view_matrix();
        REQUIRE(apply_camera_preset(first, CameraPreset::Isometric));
        CHECK_FALSE(first.get_is_active());
        CHECK(second.get_is_active());
        CHECK(second.get_projection_mode() == ProjectionMode::Perspective);
        CHECK(second.get_view_matrix() == before);
        check_vector(second_owner.get_transform()->get_forward(), {0,0,-1});
    }

    // QA-006 teaching: Custom and unknown presets, and requests without an owner Transform, reject without altering prior view or projection.
    TEST_CASE("custom unknown and ownerless preset requests do not mutate state") {
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        owner.get_transform()->set_rotation(12.0f, 34.0f, 56.0f);
        const auto before = camera.get_view_matrix();
        CHECK_FALSE(get_camera_preset(CameraPreset::Custom).has_value());
        CHECK_FALSE(get_camera_preset(static_cast<CameraPreset>(99)).has_value());
        CHECK_FALSE(apply_camera_preset(camera, CameraPreset::Custom));
        CHECK_FALSE(apply_camera_preset(camera, static_cast<CameraPreset>(99)));
        CHECK(camera.get_view_matrix() == before);
        CHECK(camera.get_projection_mode() == ProjectionMode::Perspective);
        Camera ownerless;
        CHECK_FALSE(apply_camera_preset(ownerless, CameraPreset::Isometric));
        CHECK(ownerless.get_projection_mode() == ProjectionMode::Perspective);
    }
}
