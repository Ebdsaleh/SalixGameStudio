// QA-006 suite contract: Screen-to-ray unprojects viewport-relative NDC near/far points with inverse projection*view; origin comes from inverse view, direction is normalized. AABB uses slab intervals, selecting forward exit for inside origins and preserving distance on miss. OBB transforms into model-local space and normalizes direction; scaled-model distance is a local ray parameter. Camera fixture matrices, not physical input or native pixels.
// =================================================================================
// Filename:    src/Tests/SalixEngine/math/RayCasting.test.cpp
// Description: Contains unit tests for the RayCasting functions.
// ================================================================================= 
#include <doctest.h>
#include <Salix/math/RayCasting.h>
#include <Salix/math/Vector2.h>
#include <Salix/math/Vector3.h>
#include <Salix/rendering/ICamera.h>
#include <glm/gtc/matrix_transform.hpp>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h> // Assuming this mock is available

// Helper for comparing glm::vec3 with tolerance
void check_vec3_approx(const glm::vec3& result, const glm::vec3& expected) {
    CHECK(result.x == doctest::Approx(expected.x));
    CHECK(result.y == doctest::Approx(expected.y));
    CHECK(result.z == doctest::Approx(expected.z));
}

TEST_SUITE("Salix::math::RayCasting") {

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): ray.direction.x < 0.0f.
    TEST_CASE("CreateRayFromScreen generates a correct world-space ray") {
        // ARRANGE
        MockICamera camera;
        auto* transform = camera.get_transform();

        // Position the camera at (0, 0, 5) looking towards the origin (0, 0, 0)
        transform->set_position(0.0f, 0.0f, 5.0f);

        // Manually set view and projection matrices for a predictable test
        glm::mat4& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        view = glm::lookAt(glm::vec3(0, 0, 5), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));

        glm::mat4& proj = const_cast<glm::mat4&>(camera.get_projection_matrix());
        proj = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);
        
        Salix::Vector2 viewport_pos(0.0f, 0.0f);
        Salix::Vector2 viewport_size(800.0f, 600.0f);
        SUBCASE("ray from center of screen points forward") {
            // ACT: Create a ray from the dead center of the viewport.
            Salix::Ray ray = Salix::Raycast::CreateRayFromScreen(&camera, {400.0f, 300.0f}, viewport_pos, viewport_size);

            // ASSERT: The ray should originate at the camera and point straight ahead.
            check_vec3_approx(ray.origin, {0.0f, 0.0f, 5.0f});
            check_vec3_approx(ray.direction, {0.0f, 0.0f, -1.0f});
        }
        SUBCASE("ray from top-left of screen points up and left") {
            // ACT: Create a ray from the top-left corner.
            Salix::Ray ray = Salix::Raycast::CreateRayFromScreen(&camera, {0.0f, 0.0f}, viewport_pos, viewport_size);

            // ASSERT: The ray's direction should be angled correctly.
            check_vec3_approx(ray.origin, {0.0f, 0.0f, 5.0f});
            CHECK(ray.direction.x < 0.0f); // Points left
            CHECK(ray.direction.y > 0.0f); // Points up
            CHECK(ray.direction.z < 0.0f); // Points forward (into the screen)
        }
        SUBCASE("ImVec2 overload correctly wraps the core function") {
            // ARRANGE: Use ImVec2 types for this test
            ImVec2 viewport_pos_imgui(0.0f, 0.0f);
            ImVec2 viewport_size_imgui(800.0f, 600.0f);
            ImVec2 mouse_pos_imgui(400.0f, 300.0f);

            // ACT: Call the ImVec2 overload.
            Salix::Ray ray = Salix::Raycast::CreateRayFromScreen(&camera, mouse_pos_imgui, viewport_pos_imgui, viewport_size_imgui);

            // ASSERT: The result should be identical to the core Vector2 version.
            check_vec3_approx(ray.origin, {0.0f, 0.0f, 5.0f});
            check_vec3_approx(ray.direction, {0.0f, 0.0f, -1.0f});
        }
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): hit == true.
    TEST_CASE("IntersectsAABB correctly detects hits and misses") {
        // ARRANGE: A 2x2x2 cube centered at the origin.
        Salix::Vector3 box_min(-1.0f, -1.0f, -1.0f);
        Salix::Vector3 box_max(1.0f, 1.0f, 1.0f);
        float distance = 0.0f;
        SUBCASE("ray pointing at the box hits") {
            // ACT: A ray from (0,0,5) pointing straight at the box.
            Salix::Ray ray = {{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -1.0f}};
            bool hit = Salix::Raycast::IntersectsAABB(ray, box_min, box_max, distance);

            // ASSERT: Should hit the box at z=1, so distance is 4 (from 5 to 1).
            CHECK(hit == true);
            CHECK(distance == doctest::Approx(4.0f));
        }
        SUBCASE("ray pointing away from the box misses") {
            // ACT: A ray pointing away from the box.
            Salix::Ray ray = {{0.0f, 0.0f, 5.0f}, {0.0f, 1.0f, 0.0f}};
            bool hit = Salix::Raycast::IntersectsAABB(ray, box_min, box_max, distance);

            // ASSERT: Should not hit.
            CHECK(hit == false);
        }
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): hit == true.
    TEST_CASE("IntersectsOBB correctly detects hits on a transformed box") {
        // ARRANGE: A 2x2x2 cube (half-extents of 1) moved and rotated.
        glm::vec3 half_extents = {1.0f, 1.0f, 1.0f};
        glm::mat4 model_matrix = glm::translate(glm::mat4(1.0f), glm::vec3(10.0f, 0.0f, 0.0f));
        model_matrix = glm::rotate(model_matrix, glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        float distance = 0.0f;
        SUBCASE("ray pointing at the OBB hits") {
            // ACT: A ray aimed at the center of the transformed box.
            Salix::Ray ray = {{10.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -1.0f}};
            bool hit = Salix::Raycast::IntersectsOBB(ray, model_matrix, half_extents, distance);

            // ASSERT: It should hit, and the distance should be positive.
            CHECK(hit == true);
            CHECK(distance > 0.0f);
        }
        SUBCASE("ray pointing away from the OBB misses") {
            // ACT: A ray aimed at the world origin, far from the box.
            Salix::Ray ray = {{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -1.0f}};
            bool hit = Salix::Raycast::IntersectsOBB(ray, model_matrix, half_extents, distance);

            // ASSERT
            CHECK(hit == false);
        }

    }
}

// Additional cases preserved from the separate regression suite.
// Ray and volume picking regression checks; all geometry is in memory.
#include <doctest.h>
#include <Salix/math/RayCasting.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

TEST_SUITE("Salix::math::RayCastingRegression") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.f).
    TEST_CASE("raycasting forward ray hits nearest axis aligned face at expected distance") {
        const Salix::Ray ray{{0.f, 0.f, -5.f}, {0.f, 0.f, 1.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f), glm::vec3(1.f), distance));
        CHECK(distance == doctest::Approx(4.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 123.f.
    TEST_CASE("raycasting ray pointed away from box reports miss without mutating output") {
        const Salix::Ray ray{{0.f, 0.f, -5.f}, {0.f, 0.f, -1.f}};
        float distance = 123.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f), glm::vec3(1.f), distance));
        CHECK(distance == 123.f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(1.f).
    TEST_CASE("raycasting ray starting inside box returns forward exit distance") {
        const Salix::Ray ray{{0.f, 0.f, 0.f}, {0.f, 0.f, 1.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f), glm::vec3(1.f), distance));
        CHECK(distance == doctest::Approx(1.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 77.f.
    TEST_CASE("raycasting parallel off axis ray misses and retains sentinel distance") {
        const Salix::Ray ray{{3.f, 0.f, -4.f}, {0.f, 0.f, 1.f}};
        float distance = 77.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f), glm::vec3(1.f), distance));
        CHECK(distance == 77.f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f), glm::vec3(1.f), distance).
    TEST_CASE("raycasting diagonal normalized ray intersects the front face at a longer path") {
        const Salix::Ray ray{{0.f, 0.f, -5.f}, glm::normalize(glm::vec3(0.1f, 0.f, 1.f))};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f), glm::vec3(1.f), distance));
        CHECK(distance > 4.f);
        CHECK(distance < 4.1f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): glm_hit == vector_hit.
    TEST_CASE("raycasting Vector3 overload agrees with GLM overload on hit and distance") {
        const Salix::Ray ray{{0.f, 0.f, -5.f}, {0.f, 0.f, 1.f}};
        float glm_distance = -1.f;
        float vector_distance = -1.f;
        const bool glm_hit = Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.f, -2.f, -2.f), glm::vec3(2.f, 2.f, 2.f), glm_distance);
        const bool vector_hit = Salix::Raycast::IntersectsAABB(ray, Salix::Vector3(-2.f, -2.f, -2.f), Salix::Vector3(2.f, 2.f, 2.f), vector_distance);
        CHECK(glm_hit);
        CHECK(glm_hit == vector_hit);
        CHECK(glm_distance == doctest::Approx(vector_distance));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): obb == doctest::Approx(aabb).
    TEST_CASE("raycasting identity oriented box matches axis aligned box distance") {
        const Salix::Ray ray{{0.f, 0.f, -5.f}, {0.f, 0.f, 1.f}};
        float obb = -1.f;
        float aabb = -1.f;
        CHECK(Salix::Raycast::IntersectsOBB(ray, glm::mat4(1.f), glm::vec3(1.f), obb));
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f), glm::vec3(1.f), aabb));
        CHECK(obb == doctest::Approx(aabb));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(14.f).
    TEST_CASE("raycasting translated oriented box is intersected at its translated near face") {
        const Salix::Ray ray{{0.f, 0.f, -5.f}, {0.f, 0.f, 1.f}};
        const glm::mat4 model = glm::translate(glm::mat4(1.f), glm::vec3(0.f, 0.f, 10.f));
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.f), distance));
        CHECK(distance == doctest::Approx(14.f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.f).epsilon(0.001).
    TEST_CASE("raycasting rotating anisotropic oriented box changes its ray entry distance") {
        const Salix::Ray ray{{0.f, 0.f, -10.f}, {0.f, 0.f, 1.f}};
        const auto model = glm::rotate(glm::mat4(1.f), glm::radians(90.f), glm::vec3(0.f, 1.f, 0.f));
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(2.f, 1.f, 0.5f), distance));
        CHECK(distance == doctest::Approx(8.f).epsilon(0.001));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 99.f.
    TEST_CASE("raycasting oriented box miss behind the ray leaves distance unchanged") {
        const Salix::Ray ray{{0.f, 0.f, 5.f}, {0.f, 0.f, 1.f}};
        const glm::mat4 model = glm::mat4(1.f);
        float distance = 99.f;
        CHECK_FALSE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.f), distance));
        CHECK(distance == 99.f);
    }
}

// Signed axis slabs, inside-origin exit faces and offset viewport equivalence.
TEST_SUITE("Salix::math::RayCastingAdditional") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.f).
    TEST_CASE("ray positive X ray reaches first X slab at predicted distance") {
        const Salix::Ray ray{{-7.f, 0.f, 0.f}, {1.f, 0.f, 0.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.f, -1.f, -1.f), glm::vec3(2.f, 1.f, 1.f), distance));
        CHECK(distance == doctest::Approx(5.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.f).
    TEST_CASE("ray negative X ray reaches far-side X slab from the right") {
        const Salix::Ray ray{{7.f, 0.f, 0.f}, {-1.f, 0.f, 0.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.f, -1.f, -1.f), glm::vec3(2.f, 1.f, 1.f), distance));
        CHECK(distance == doctest::Approx(5.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.f).
    TEST_CASE("ray positive Y ray intersects an elongated vertical box at lower face") {
        const Salix::Ray ray{{0.f, -8.f, 0.f}, {0.f, 1.f, 0.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f, -3.f, -1.f), glm::vec3(1.f, 3.f, 1.f), distance));
        CHECK(distance == doctest::Approx(5.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.f).
    TEST_CASE("ray negative Y ray intersects at the upper face from above") {
        const Salix::Ray ray{{0.f, 8.f, 0.f}, {0.f, -1.f, 0.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f, -3.f, -1.f), glm::vec3(1.f, 3.f, 1.f), distance));
        CHECK(distance == doctest::Approx(5.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.f).
    TEST_CASE("ray positive Z ray encounters a box whose near face is negative") {
        const Salix::Ray ray{{0.f, 0.f, -9.f}, {0.f, 0.f, 1.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f, -1.f, -4.f), glm::vec3(1.f, 1.f, 2.f), distance));
        CHECK(distance == doctest::Approx(5.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(7.f).
    TEST_CASE("ray negative Z ray encounters a box whose near face is positive") {
        const Salix::Ray ray{{0.f, 0.f, 9.f}, {0.f, 0.f, -1.f}};
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f, -1.f, -4.f), glm::vec3(1.f, 1.f, 2.f), distance));
        CHECK(distance == doctest::Approx(7.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): x == doctest::Approx(5.f).
    TEST_CASE("ray rays originating within asymmetric box use forward exit face") {
        const Salix::Ray ray_x{{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}};
        const Salix::Ray ray_y{{0.f, 0.f, 0.f}, {0.f, -1.f, 0.f}};
        float x = -1.f, y = -1.f;
        CHECK(Salix::Raycast::IntersectsAABB(ray_x, glm::vec3(-2.f, -3.f, -4.f), glm::vec3(5.f, 6.f, 7.f), x));
        CHECK(Salix::Raycast::IntersectsAABB(ray_y, glm::vec3(-2.f, -3.f, -4.f), glm::vec3(5.f, 6.f, 7.f), y));
        CHECK(x == doctest::Approx(5.f));
        CHECK(y == doctest::Approx(3.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 314.f.
    TEST_CASE("ray ray with parallel axis outside slab is rejected without altering output") {
        const Salix::Ray ray{{0.f, 8.f, -5.f}, {0.f, 0.f, 1.f}};
        float distance = 314.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.f, -1.f, -1.f), glm::vec3(1.f, 1.f, 1.f), distance));
        CHECK(distance == 314.f);
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(13.f).
    TEST_CASE("ray translated oriented box along X reports correct near face") {
        const Salix::Ray ray{{-5.f, 0.f, 0.f}, {1.f, 0.f, 0.f}};
        const glm::mat4 transform = glm::translate(glm::mat4(1.f), glm::vec3(10.f, 0.f, 0.f));
        float distance = -1.f;
        CHECK(Salix::Raycast::IntersectsOBB(ray, transform, glm::vec3(2.f, 1.f, 1.f), distance));
        CHECK(distance == doctest::Approx(13.f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): vector_ray.origin.z == doctest::Approx(5.f).
    TEST_CASE("ray viewport offset produces identical center ray in both coordinate overloads") {
        MockICamera camera;
        const glm::mat4 view = glm::lookAt(glm::vec3(0.f, 0.f, 5.f), glm::vec3(0.f, 0.f, 0.f), glm::vec3(0.f, 1.f, 0.f));
        const glm::mat4 projection = glm::perspective(glm::radians(60.f), 4.f / 3.f, 0.1f, 100.f);
        const_cast<glm::mat4&>(camera.get_view_matrix()) = view;
        const_cast<glm::mat4&>(camera.get_projection_matrix()) = projection;
        const auto vector_ray = Salix::Raycast::CreateRayFromScreen(&camera, Salix::Vector2(500.f, 350.f), Salix::Vector2(100.f, 50.f), Salix::Vector2(800.f, 600.f));
        const auto imgui_ray = Salix::Raycast::CreateRayFromScreen(&camera, ImVec2(500.f, 350.f), ImVec2(100.f, 50.f), ImVec2(800.f, 600.f));
        CHECK(vector_ray.origin.z == doctest::Approx(5.f));
        CHECK(vector_ray.direction.x == doctest::Approx(0.f).epsilon(0.001));
        CHECK(vector_ray.direction.y == doctest::Approx(0.f).epsilon(0.001));
        CHECK(vector_ray.direction.z == doctest::Approx(-1.f));
        CHECK(imgui_ray.direction.x == doctest::Approx(vector_ray.direction.x));
        CHECK(imgui_ray.direction.y == doctest::Approx(vector_ray.direction.y));
        CHECK(imgui_ray.direction.z == doctest::Approx(vector_ray.direction.z));
    }
}

// Regression coverage for additional system invariants; original tests retained.
TEST_SUITE("Salix::math::RayCastingBatch647") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance==doctest::Approx(4.f*glm::sqrt(3.f)).
    TEST_CASE("a diagonal normalized ray enters a cube through its shared corner") {
        const Salix::Ray ray{{-5.f,-5.f,-5.f},glm::normalize(glm::vec3(1.f,1.f,1.f))};
        float distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),distance));
        CHECK(distance==doctest::Approx(4.f*glm::sqrt(3.f)));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance==314.f.
    TEST_CASE("a parallel off-axis ray never alters the distance sentinel") {
        const Salix::Ray ray{{-10.f,4.f,0.f},{1.f,0.f,0.f}};
        float distance=314.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),distance));
        CHECK(distance==314.f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance==28.f.
    TEST_CASE("a ray pointing away from a displaced AABB misses") {
        const Salix::Ray ray{{0.f,0.f,0.f},{0.f,0.f,-1.f}};
        float distance=28.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f,-1.f,5.f),glm::vec3(1.f,1.f,7.f),distance));
        CHECK(distance==28.f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): near_distance==doctest::Approx(5.f).
    TEST_CASE("two boxes along a ray yield increasing pick distances") {
        const Salix::Ray ray{{0.f,0.f,-10.f},{0.f,0.f,1.f}};
        float near_distance=-1.f,far_distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f,-1.f,-5.f),glm::vec3(1.f,1.f,-3.f),near_distance));
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f,-1.f,2.f),glm::vec3(1.f,1.f,4.f),far_distance));
        CHECK(near_distance==doctest::Approx(5.f));
        CHECK(far_distance==doctest::Approx(12.f));
        CHECK(near_distance<far_distance);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): first==doctest::Approx(4.f).
    TEST_CASE("opposing normalized rays hit opposing faces at equal distances") {
        const Salix::Ray a{{0.f,0.f,-6.f},{0.f,0.f,1.f}};
        const Salix::Ray b{{0.f,0.f,6.f},{0.f,0.f,-1.f}};
        float first=-1.f,second=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(a,glm::vec3(-2.f),glm::vec3(2.f),first));
        REQUIRE(Salix::Raycast::IntersectsAABB(b,glm::vec3(-2.f),glm::vec3(2.f),second));
        CHECK(first==doctest::Approx(4.f));
        CHECK(second==doctest::Approx(first));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): first==doctest::Approx(9.f).
    TEST_CASE("moving the AABB closer by two units shifts the entry distance by two") {
        const Salix::Ray ray{{0.f,0.f,-10.f},{0.f,0.f,1.f}};
        float first=-1.f,second=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f,-1.f,-1.f),glm::vec3(1.f),first));
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f,-1.f,-3.f),glm::vec3(1.f,1.f,-1.f),second));
        CHECK(first==doctest::Approx(9.f));
        CHECK(second==doctest::Approx(7.f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): a==b.
    TEST_CASE("Salix Vector3 bounds agree with GLM bounds for an asymmetric box") {
        const Salix::Ray ray{{3.f,-1.f,-8.f},{0.f,0.f,1.f}};
        float native=-1.f,glm_value=-1.f;
        const auto lower=Salix::Vector3(1.f,-2.f,-4.f),upper=Salix::Vector3(5.f,1.f,2.f);
        const bool a=Salix::Raycast::IntersectsAABB(ray,lower,upper,native);
        const bool b=Salix::Raycast::IntersectsAABB(ray,lower.to_glm(),upper.to_glm(),glm_value);
        CHECK(a==b);
        REQUIRE(a);
        CHECK(native==doctest::Approx(4.f));
        CHECK(glm_value==doctest::Approx(native));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): first==doctest::Approx(11.f).
    TEST_CASE("translation of an OBB along Z changes its entry distance") {
        const Salix::Ray ray{{0.f,0.f,-12.f},{0.f,0.f,1.f}};
        float first=-1.f,second=-1.f;
        const auto identity=glm::mat4(1.f);
        const auto translated=glm::translate(identity,glm::vec3(0.f,0.f,4.f));
        REQUIRE(Salix::Raycast::IntersectsOBB(ray,identity,glm::vec3(1.f),first));
        REQUIRE(Salix::Raycast::IntersectsOBB(ray,translated,glm::vec3(1.f),second));
        CHECK(first==doctest::Approx(11.f));
        CHECK(second==doctest::Approx(15.f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance==777.f.
    TEST_CASE("a ray offset outside a translated OBB misses without corrupting output") {
        const Salix::Ray ray{{8.f,0.f,-10.f},{0.f,0.f,1.f}};
        const auto transform=glm::translate(glm::mat4(1.f),glm::vec3(0.f,0.f,2.f));
        float distance=777.f;
        CHECK_FALSE(Salix::Raycast::IntersectsOBB(ray,transform,glm::vec3(1.f),distance));
        CHECK(distance==777.f);
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): obb==doctest::Approx(aabb).
    TEST_CASE("an unrotated OBB and equivalent AABB agree on the front-face hit") {
        const Salix::Ray ray{{0.f,0.f,-8.f},{0.f,0.f,1.f}};
        const auto transform=glm::translate(glm::mat4(1.f),glm::vec3(0.f,0.f,2.f));
        float aabb=-1.f,obb=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-2.f,-1.f,1.f),glm::vec3(2.f,1.f,3.f),aabb));
        REQUIRE(Salix::Raycast::IntersectsOBB(ray,transform,glm::vec3(2.f,1.f,1.f),obb));
        CHECK(obb==doctest::Approx(aabb));
        CHECK(obb==doctest::Approx(9.f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch947") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("parallel ray inside the other two slabs reaches the X face") {
        const Salix::Ray ray{{-5.0f, 0.5f, 0.25f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("ray beginning at box center reports forward exit distance") {
        const Salix::Ray ray{{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.0f), glm::vec3(2.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("non-normalized double-speed ray reports ray parameter rather than world distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 2.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.0f).
    TEST_CASE("non-normalized half-speed ray reports correspondingly larger ray parameter") {
        const Salix::Ray ray{{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 0.5f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(8.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.0f).
    TEST_CASE("inside asymmetric AABB exits through positive Y face at expected distance") {
        const Salix::Ray ray{{0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-1.0f, -2.0f, -3.0f), glm::vec3(4.0f, 5.0f, 6.0f), distance));
        CHECK(distance == doctest::Approx(5.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.0f).
    TEST_CASE("identity OBB with nonuniform half extents reports X-face entry distance") {
        const Salix::Ray ray{{-10.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(
            ray, glm::mat4(1.0f), glm::vec3(2.0f, 3.0f, 4.0f), distance));
        CHECK(distance == doctest::Approx(8.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(11.0f).
    TEST_CASE("translated nonuniform OBB reports translated near X face") {
        const Salix::Ray ray{{-10.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(3.0f, 0.0f, 0.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(2.0f, 1.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(11.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (check_vec3_approx): ray.origin, glm::vec3(2.0f, -3.0f, 7.0f).
    TEST_CASE("center screen ray origin follows translated camera while direction stays forward") {
        MockICamera camera;
        camera.get_transform()->set_position(2.0f, -3.0f, 7.0f);
        glm::mat4& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        view = glm::lookAt(glm::vec3(2.0f, -3.0f, 7.0f), glm::vec3(2.0f, -3.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4& proj = const_cast<glm::mat4&>(camera.get_projection_matrix());
        proj = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 100.0f);
        const auto ray = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(200.0f, 200.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(400.0f, 400.0f));
        check_vec3_approx(ray.origin, glm::vec3(2.0f, -3.0f, 7.0f));
        check_vec3_approx(ray.direction, glm::vec3(0.0f, 0.0f, -1.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): top_right.direction.x == doctest::Approx(-bottom_left.direction.x).epsilon(0.001).
    TEST_CASE("opposite viewport corners produce mirrored X and Y ray components") {
        MockICamera camera;
        camera.get_transform()->set_position(0.0f, 0.0f, 5.0f);
        glm::mat4& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        view = glm::lookAt(glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::mat4& proj = const_cast<glm::mat4&>(camera.get_projection_matrix());
        proj = glm::perspective(glm::radians(45.0f), 1.0f, 0.1f, 100.0f);
        const auto top_right = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(400.0f, 0.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(400.0f, 400.0f));
        const auto bottom_left = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(0.0f, 400.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(400.0f, 400.0f));
        CHECK(top_right.direction.x == doctest::Approx(-bottom_left.direction.x).epsilon(0.001));
        CHECK(top_right.direction.y == doctest::Approx(-bottom_left.direction.y).epsilon(0.001));
        CHECK(top_right.direction.z == doctest::Approx(bottom_left.direction.z).epsilon(0.001));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): salix_hit == glm_hit.
    TEST_CASE("Vector3 and GLM overloads agree for a ray originating inside asymmetric bounds") {
        const Salix::Ray ray{{1.0f, 2.0f, 3.0f}, {0.0f, 0.0f, -1.0f}};
        const Salix::Vector3 lower(-2.0f, -3.0f, -4.0f);
        const Salix::Vector3 upper(5.0f, 6.0f, 7.0f);
        float salix_distance = -1.0f, glm_distance = -1.0f;
        const bool salix_hit = Salix::Raycast::IntersectsAABB(ray, lower, upper, salix_distance);
        const bool glm_hit = Salix::Raycast::IntersectsAABB(ray, lower.to_glm(), upper.to_glm(), glm_distance);
        CHECK(salix_hit == glm_hit);
        REQUIRE(salix_hit);
        CHECK(salix_distance == doctest::Approx(glm_distance));
        CHECK(salix_distance == doctest::Approx(7.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch2247") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): d==doctest::Approx(4.f).
    TEST_CASE("batch2247 positive X ray hits symmetric AABB at near face") {
        const Salix::Ray ray{{-5.f,0.f,0.f},{1.f,0.f,0.f}}; float d=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),d));
        CHECK(d==doctest::Approx(4.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): d==doctest::Approx(4.f).
    TEST_CASE("batch2247 negative X ray hits symmetric AABB at near face") {
        const Salix::Ray ray{{5.f,0.f,0.f},{-1.f,0.f,0.f}}; float d=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),d));
        CHECK(d==doctest::Approx(4.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): d==123.f.
    TEST_CASE("batch2247 parallel ray outside slab misses without overwriting distance") {
        const Salix::Ray ray{{2.f,0.f,-5.f},{0.f,0.f,1.f}}; float d=123.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),d));
        CHECK(d==123.f);
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): d==55.f.
    TEST_CASE("batch2247 ray directed away from box entirely behind origin misses") {
        const Salix::Ray ray{{0.f,0.f,5.f},{0.f,0.f,1.f}}; float d=55.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),d));
        CHECK(d==55.f);
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): d==doctest::Approx(1.f).
    TEST_CASE("batch2247 ray starting inside box reports forward exit face") {
        const Salix::Ray ray{{0.25f,-0.5f,0.f},{0.f,0.f,1.f}}; float d=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),d));
        CHECK(d==doctest::Approx(1.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): ra==rb.
    TEST_CASE("batch2247 Vector3 AABB overload matches GLM overload for miss result and output preservation") {
        const Salix::Ray ray{{10.f,10.f,10.f},{1.f,0.f,0.f}}; const Salix::Vector3 lo(-1.f),hi(1.f);
        float a=7.f,b=7.f; const bool ra=Salix::Raycast::IntersectsAABB(ray,lo,hi,a); const bool rb=Salix::Raycast::IntersectsAABB(ray,lo.to_glm(),hi.to_glm(),b);
        CHECK(ra==rb); CHECK_FALSE(ra); CHECK(a==7.f); CHECK(b==7.f);
    }
    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): a==doctest::Approx(b).
    TEST_CASE("batch2247 identity OBB agrees with equivalent AABB for centered hit") {
        const Salix::Ray ray{{0.f,0.f,-10.f},{0.f,0.f,1.f}}; float a=-1.f,b=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-2.f,-3.f,-4.f),glm::vec3(2.f,3.f,4.f),a));
        REQUIRE(Salix::Raycast::IntersectsOBB(ray,glm::mat4(1.f),glm::vec3(2.f,3.f,4.f),b));
        CHECK(a==doctest::Approx(b)); CHECK(b==doctest::Approx(6.f));
    }
    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): d==doctest::Approx(14.f).
    TEST_CASE("batch2247 translated OBB hit distance follows translated front face") {
        const Salix::Ray ray{{0.f,0.f,-10.f},{0.f,0.f,1.f}};
        const auto model=glm::translate(glm::mat4(1.f),glm::vec3(0.f,0.f,5.f)); float d=-1.f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray,model,glm::vec3(1.f),d)); CHECK(d==doctest::Approx(14.f));
    }
    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (check_vec3_approx): a.origin,b.origin.
    TEST_CASE("batch2247 ImVec2 screen-ray wrapper exactly matches Vector2 core overload") {
        MockICamera camera; glm::mat4& view=const_cast<glm::mat4&>(camera.get_view_matrix()); view=glm::mat4(1.f);
        glm::mat4& proj=const_cast<glm::mat4&>(camera.get_projection_matrix()); proj=glm::mat4(1.f);
        const auto a=Salix::Raycast::CreateRayFromScreen(&camera,Salix::Vector2(25.f,75.f),Salix::Vector2(10.f,20.f),Salix::Vector2(200.f,100.f));
        const auto b=Salix::Raycast::CreateRayFromScreen(&camera,ImVec2(25.f,75.f),ImVec2(10.f,20.f),ImVec2(200.f,100.f));
        check_vec3_approx(a.origin,b.origin); check_vec3_approx(a.direction,b.direction);
    }
    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(ray.direction)==doctest::Approx(1.f).
    TEST_CASE("batch2247 generated screen ray direction remains normalized") {
        MockICamera camera; glm::mat4& view=const_cast<glm::mat4&>(camera.get_view_matrix()); view=glm::mat4(1.f);
        glm::mat4& proj=const_cast<glm::mat4&>(camera.get_projection_matrix()); proj=glm::mat4(1.f);
        const auto ray=Salix::Raycast::CreateRayFromScreen(&camera,Salix::Vector2(10.f,90.f),Salix::Vector2(0.f,0.f),Salix::Vector2(100.f,100.f));
        CHECK(glm::length(ray.direction)==doctest::Approx(1.f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch2847") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance==doctest::Approx(4.f).
    TEST_CASE("batch2847 positive Y ray hits lower face at expected parameter") {
        const Salix::Ray ray{{0.f,-5.f,0.f},{0.f,1.f,0.f}}; float distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),distance));
        CHECK(distance==doctest::Approx(4.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance==doctest::Approx(4.f).
    TEST_CASE("batch2847 negative Y ray hits upper face at expected parameter") {
        const Salix::Ray ray{{0.f,5.f,0.f},{0.f,-1.f,0.f}}; float distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),distance));
        CHECK(distance==doctest::Approx(4.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance==doctest::Approx(6.f).
    TEST_CASE("batch2847 positive Z ray hits near face at expected parameter") {
        const Salix::Ray ray{{0.f,0.f,-8.f},{0.f,0.f,1.f}}; float distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-2.f),glm::vec3(2.f),distance));
        CHECK(distance==doctest::Approx(6.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance==doctest::Approx(6.f).
    TEST_CASE("batch2847 negative Z ray hits far side from positive origin") {
        const Salix::Ray ray{{0.f,0.f,8.f},{0.f,0.f,-1.f}}; float distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-2.f),glm::vec3(2.f),distance));
        CHECK(distance==doctest::Approx(6.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance==2847.f.
    TEST_CASE("batch2847 parallel ray outside X slab misses and preserves output distance") {
        const Salix::Ray ray{{3.f,0.f,-5.f},{0.f,0.f,1.f}}; float distance=2847.f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),distance));
        CHECK(distance==2847.f);
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance==doctest::Approx(6.f).
    TEST_CASE("batch2847 ray starting inside asymmetric box exits through positive X face") {
        const Salix::Ray ray{{1.f,2.f,3.f},{1.f,0.f,0.f}}; float distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-4.f,-5.f,-6.f),glm::vec3(7.f,8.f,9.f),distance));
        CHECK(distance==doctest::Approx(6.f));
    }
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): a==doctest::Approx(b).
    TEST_CASE("batch2847 Vector3 and GLM AABB overloads agree on asymmetric hit") {
        const Salix::Ray ray{{-10.f,1.f,2.f},{1.f,0.f,0.f}};
        const Salix::Vector3 lower(-3.f,-2.f,-1.f),upper(4.f,5.f,6.f);
        float a=-1.f,b=-1.f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,lower,upper,a));
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,lower.to_glm(),upper.to_glm(),b));
        CHECK(a==doctest::Approx(b)); CHECK(a==doctest::Approx(7.f));
    }
    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance==doctest::Approx(13.f).
    TEST_CASE("batch2847 translated OBB along X reports translated entry distance") {
        const Salix::Ray ray{{-10.f,0.f,0.f},{1.f,0.f,0.f}};
        const auto model=glm::translate(glm::mat4(1.f),glm::vec3(5.f,0.f,0.f)); float distance=-1.f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray,model,glm::vec3(2.f,1.f,1.f),distance));
        CHECK(distance==doctest::Approx(13.f));
    }
    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance==123.f.
    TEST_CASE("batch2847 translated OBB miss leaves caller distance untouched") {
        const Salix::Ray ray{{-10.f,10.f,0.f},{1.f,0.f,0.f}};
        const auto model=glm::translate(glm::mat4(1.f),glm::vec3(5.f,0.f,0.f)); float distance=123.f;
        CHECK_FALSE(Salix::Raycast::IntersectsOBB(ray,model,glm::vec3(2.f,1.f,1.f),distance));
        CHECK(distance==123.f);
    }
    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction)==doctest::Approx(1.f).
    TEST_CASE("batch2847 Vector2 and ImVec2 screen wrappers agree away from viewport origin") {
        MockICamera camera;
        glm::mat4& view=const_cast<glm::mat4&>(camera.get_view_matrix()); view=glm::mat4(1.f);
        glm::mat4& projection=const_cast<glm::mat4&>(camera.get_projection_matrix()); projection=glm::mat4(1.f);
        const auto a=Salix::Raycast::CreateRayFromScreen(&camera,Salix::Vector2(125.f,90.f),Salix::Vector2(25.f,40.f),Salix::Vector2(200.f,100.f));
        const auto b=Salix::Raycast::CreateRayFromScreen(&camera,ImVec2(125.f,90.f),ImVec2(25.f,40.f),ImVec2(200.f,100.f));
        check_vec3_approx(a.origin,b.origin);
        check_vec3_approx(a.direction,b.direction);
        CHECK(glm::length(a.direction)==doctest::Approx(1.f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch3247") {
 // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
 // Observable (CHECK): d==doctest::Approx(7.f).
 TEST_CASE("batch3247 positive X ray hits asymmetric box at expected near face") { const Salix::Ray ray{{-10.f,1.f,2.f},{1.f,0.f,0.f}}; float d=-1.f; REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-3.f,-2.f,-1.f),glm::vec3(4.f,5.f,6.f),d)); CHECK(d==doctest::Approx(7.f)); }
 // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
 // Observable (CHECK): d==doctest::Approx(6.f).
 TEST_CASE("batch3247 negative X ray hits asymmetric box at expected near face") { const Salix::Ray ray{{10.f,1.f,2.f},{-1.f,0.f,0.f}}; float d=-1.f; REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-3.f,-2.f,-1.f),glm::vec3(4.f,5.f,6.f),d)); CHECK(d==doctest::Approx(6.f)); }
 // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
 // Observable (CHECK): d==doctest::Approx(8.f).
 TEST_CASE("batch3247 positive Y ray from inside XZ slabs hits lower face") { const Salix::Ray ray{{1.f,-10.f,2.f},{0.f,1.f,0.f}}; float d=-1.f; REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-3.f,-2.f,-1.f),glm::vec3(4.f,5.f,6.f),d)); CHECK(d==doctest::Approx(8.f)); }
 // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
 // Observable (CHECK): d==doctest::Approx(4.f).
 TEST_CASE("batch3247 negative Z ray from positive side hits upper Z face") { const Salix::Ray ray{{1.f,2.f,10.f},{0.f,0.f,-1.f}}; float d=-1.f; REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-3.f,-2.f,-1.f),glm::vec3(4.f,5.f,6.f),d)); CHECK(d==doctest::Approx(4.f)); }
 // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
 // Observable (CHECK): d==doctest::Approx(2.f).
 TEST_CASE("batch3247 ray starting at box center reports forward exit distance") { const Salix::Ray ray{{0.f,0.f,0.f},{0.f,1.f,0.f}}; float d=-1.f; REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-2.f),glm::vec3(2.f),d)); CHECK(d==doctest::Approx(2.f)); }
 // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
 // Observable (CHECK): d==3247.f.
 TEST_CASE("batch3247 parallel outside Y slab misses without touching caller distance") { const Salix::Ray ray{{0.f,3.f,-5.f},{0.f,0.f,1.f}}; float d=3247.f; CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-1.f),glm::vec3(1.f),d)); CHECK(d==3247.f); }
 // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
 // Observable (CHECK): a==doctest::Approx(b).
 TEST_CASE("batch3247 Vector3 overload matches GLM overload for inside-origin exit") { const Salix::Ray ray{{0.f,0.f,0.f},{1.f,0.f,0.f}}; const Salix::Vector3 lo(-2.f,-3.f,-4.f),hi(5.f,6.f,7.f); float a=-1.f,b=-1.f; REQUIRE(Salix::Raycast::IntersectsAABB(ray,lo,hi,a)); REQUIRE(Salix::Raycast::IntersectsAABB(ray,lo.to_glm(),hi.to_glm(),b)); CHECK(a==doctest::Approx(b)); CHECK(a==doctest::Approx(5.f)); }
 // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
 // Observable (CHECK): a==doctest::Approx(b).
 TEST_CASE("batch3247 identity OBB agrees with equivalent asymmetric AABB") { const Salix::Ray ray{{-10.f,0.f,0.f},{1.f,0.f,0.f}}; float a=-1.f,b=-1.f; REQUIRE(Salix::Raycast::IntersectsAABB(ray,glm::vec3(-2.f,-1.f,-3.f),glm::vec3(2.f,1.f,3.f),a)); REQUIRE(Salix::Raycast::IntersectsOBB(ray,glm::mat4(1.f),glm::vec3(2.f,1.f,3.f),b)); CHECK(a==doctest::Approx(b)); }
 // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. Miss leaves caller's distance untouched.
 // Observable (CHECK): d==88.f.
 TEST_CASE("batch3247 translated OBB miss preserves supplied distance") { const Salix::Ray ray{{0.f,10.f,0.f},{1.f,0.f,0.f}}; const auto model=glm::translate(glm::mat4(1.f),glm::vec3(5.f,0.f,0.f)); float d=88.f; CHECK_FALSE(Salix::Raycast::IntersectsOBB(ray,model,glm::vec3(1.f),d)); CHECK(d==88.f); }
 // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
 // Observable (CHECK): glm::length(a.direction)==doctest::Approx(1.f).
 TEST_CASE("batch3247 screen ray wrappers remain identical at viewport center offset") { MockICamera camera; auto& view=const_cast<glm::mat4&>(camera.get_view_matrix()); auto& proj=const_cast<glm::mat4&>(camera.get_projection_matrix()); view=glm::mat4(1.f); proj=glm::mat4(1.f); const auto a=Salix::Raycast::CreateRayFromScreen(&camera,Salix::Vector2(150.f,100.f),Salix::Vector2(50.f,50.f),Salix::Vector2(200.f,100.f)); const auto b=Salix::Raycast::CreateRayFromScreen(&camera,ImVec2(150.f,100.f),ImVec2(50.f,50.f),ImVec2(200.f,100.f)); check_vec3_approx(a.origin,b.origin); check_vec3_approx(a.direction,b.direction); CHECK(glm::length(a.direction)==doctest::Approx(1.f)); }
}
TEST_SUITE("Salix::math::RayCastingBatch3647") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch3647 nonunit positive X direction reports scaled ray parameter") {
        const Salix::Ray ray{{-5.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch3647 nonunit negative X direction reports scaled ray parameter") {
        const Salix::Ray ray{{5.0f, 0.0f, 0.0f}, {-2.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch3647 diagonal ray enters symmetric AABB when all slabs overlap") {
        const Salix::Ray ray{{-5.0f, -5.0f, -5.0f}, {1.0f, 1.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): a == doctest::Approx(b).
    TEST_CASE("batch3647 Vector3 and GLM overloads agree for nonunit asymmetric hit") {
        const Salix::Ray ray{{-10.0f, 1.0f, 2.0f}, {2.0f, 0.0f, 0.0f}};
        const Salix::Vector3 lower(-3.0f, -2.0f, -1.0f);
        const Salix::Vector3 upper(4.0f, 5.0f, 6.0f);
        float a = -1.0f, b = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, lower, upper, a));
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, lower.to_glm(), upper.to_glm(), b));
        CHECK(a == doctest::Approx(b));
        CHECK(a == doctest::Approx(3.5f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 3647.0f.
    TEST_CASE("batch3647 ray with box entirely behind origin preserves caller distance") {
        const Salix::Ray ray{{10.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = 3647.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.0f), glm::vec3(2.0f), distance));
        CHECK(distance == 3647.0f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(1.5f).
    TEST_CASE("batch3647 inside ray with nonunit direction reports scaled forward exit") {
        const Salix::Ray ray{{1.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-2.0f, -1.0f, -1.0f), glm::vec3(4.0f, 1.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(1.5f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch3647 identity OBB from inside reports forward local exit distance") {
        const Salix::Ray ray{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, glm::mat4(1.0f), glm::vec3(2.0f, 3.0f, 4.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.0f).epsilon(0.001).
    TEST_CASE("batch3647 ninety degree Y rotated OBB uses rotated long axis for entry distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        const auto model = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(2.0f, 1.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(8.0f).epsilon(0.001));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 73.0f.
    TEST_CASE("batch3647 identity OBB miss preserves caller supplied distance") {
        const Salix::Ray ray{{0.0f, 5.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = 73.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsOBB(ray, glm::mat4(1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == 73.0f);
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (check_vec3_approx): offset.origin, origin.origin.
    TEST_CASE("batch3647 equivalent viewport center coordinates produce identical core screen ray") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto offset = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(150.0f, 100.0f), Salix::Vector2(50.0f, 50.0f), Salix::Vector2(200.0f, 100.0f));
        const auto origin = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(100.0f, 50.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(200.0f, 100.0f));
        check_vec3_approx(offset.origin, origin.origin);
        check_vec3_approx(offset.direction, origin.direction);
    }
}

TEST_SUITE("Salix::math::RayCastingBatch4047") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.0f).
    TEST_CASE("batch4047 positive Y ray reaches asymmetric lower face at expected parameter") {
        const Salix::Ray ray{{1.0f, -10.0f, 2.0f}, {0.0f, 1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,
            glm::vec3(-3.0f, -2.0f, -1.0f), glm::vec3(4.0f, 5.0f, 6.0f), distance));
        CHECK(distance == doctest::Approx(8.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.0f).
    TEST_CASE("batch4047 negative Y ray reaches asymmetric upper face at expected parameter") {
        const Salix::Ray ray{{1.0f, 10.0f, 2.0f}, {0.0f, -1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,
            glm::vec3(-3.0f, -2.0f, -1.0f), glm::vec3(4.0f, 5.0f, 6.0f), distance));
        CHECK(distance == doctest::Approx(5.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(9.0f).
    TEST_CASE("batch4047 positive Z ray reaches asymmetric lower face at expected parameter") {
        const Salix::Ray ray{{1.0f, 2.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray,
            glm::vec3(-3.0f, -2.0f, -1.0f), glm::vec3(4.0f, 5.0f, 6.0f), distance));
        CHECK(distance == doctest::Approx(9.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch4047 nonunit positive Y direction reports scaled ray parameter") {
        const Salix::Ray ray{{0.0f, -5.0f, 0.0f}, {0.0f, 2.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 4047.0f.
    TEST_CASE("batch4047 parallel ray outside Z slab misses without changing distance") {
        const Salix::Ray ray{{0.0f, -5.0f, 3.0f}, {0.0f, 1.0f, 0.0f}};
        float distance = 4047.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == 4047.0f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.0f).
    TEST_CASE("batch4047 inside ray moving negative Y reports forward exit parameter") {
        const Salix::Ray ray{{0.0f, 1.0f, 0.0f}, {0.0f, -1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-2.0f, -4.0f, -2.0f), glm::vec3(2.0f, 3.0f, 2.0f), distance));
        CHECK(distance == doctest::Approx(5.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): a == doctest::Approx(b).
    TEST_CASE("batch4047 Vector3 and GLM AABB overloads agree for positive Z hit") {
        const Salix::Ray ray{{0.5f, -0.5f, -8.0f}, {0.0f, 0.0f, 2.0f}};
        const Salix::Vector3 lower(-1.0f, -2.0f, -3.0f);
        const Salix::Vector3 upper(2.0f, 3.0f, 4.0f);
        float a = -1.0f, b = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, lower, upper, a));
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, lower.to_glm(), upper.to_glm(), b));
        CHECK(a == doctest::Approx(b));
        CHECK(a == doctest::Approx(2.5f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(7.0f).
    TEST_CASE("batch4047 identity OBB respects nonuniform half extents on Y axis") {
        const Salix::Ray ray{{0.0f, -10.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(
            ray, glm::mat4(1.0f), glm::vec3(1.0f, 3.0f, 2.0f), distance));
        CHECK(distance == doctest::Approx(7.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(13.0f).
    TEST_CASE("batch4047 translated OBB along Y reports translated entry distance") {
        const Salix::Ray ray{{0.0f, -10.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 5.0f, 0.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f, 2.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(13.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch4047 Vector2 and ImVec2 screen wrappers agree at off center sample") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(75.0f, 25.0f), Salix::Vector2(10.0f, 5.0f), Salix::Vector2(200.0f, 100.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(75.0f, 25.0f), ImVec2(10.0f, 5.0f), ImVec2(200.0f, 100.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch4347") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch4347 diagonal unit ray hits symmetric AABB at common slab entry") {
        const Salix::Ray ray{{-5.0f, -5.0f, -5.0f}, {1.0f, 1.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch4347 nonunit diagonal ray reports scaled parameter") {
        const Salix::Ray ray{{-5.0f, -5.0f, -5.0f}, {2.0f, 2.0f, 2.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch4347 ray starting on minimum X face reports forward exit") {
        const Salix::Ray ray{{-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch4347 ray starting on maximum X face and moving inward reports opposite exit") {
        const Salix::Ray ray{{1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch4347 parallel ray inside fixed slabs still intersects along moving axis") {
        const Salix::Ray ray{{0.25f, 0.5f, -10.0f}, {0.0f, 0.0f, 2.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-1.0f, -1.0f, -2.0f), glm::vec3(1.0f, 1.0f, 3.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 4347.0f.
    TEST_CASE("batch4347 Vector3 AABB miss preserves caller supplied distance") {
        const Salix::Ray ray{{5.0f, 5.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = 4347.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(
            ray, Salix::Vector3(-1.0f), Salix::Vector3(1.0f), distance));
        CHECK(distance == 4347.0f);
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(13.0f).
    TEST_CASE("batch4347 translated OBB along Z reports translated entry distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 5.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f, 1.0f, 2.0f), distance));
        CHECK(distance == doctest::Approx(13.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.0f).epsilon(0.001).
    TEST_CASE("batch4347 Z rotated rectangular OBB still reports X axis hit distance") {
        const Salix::Ray ray{{-10.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        const auto model = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f, 2.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(8.0f).epsilon(0.001));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (check_vec3_approx): ray.origin, glm::vec3(0.0f).
    TEST_CASE("batch4347 identity screen ray at viewport center points positive Z") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto ray = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(50.0f, 50.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(100.0f, 100.0f));
        check_vec3_approx(ray.origin, glm::vec3(0.0f));
        check_vec3_approx(ray.direction, glm::vec3(0.0f, 0.0f, 1.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch4347 Vector2 and ImVec2 wrappers agree at lower right sample") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(190.0f, 90.0f), Salix::Vector2(10.0f, 10.0f), Salix::Vector2(200.0f, 100.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(190.0f, 90.0f), ImVec2(10.0f, 10.0f), ImVec2(200.0f, 100.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch4847") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.0f).
    TEST_CASE("batch4847 ray through zero thickness X plane AABB reports exact plane parameter") {
        const Salix::Ray ray{{-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(0.0f, -1.0f, -1.0f), glm::vec3(0.0f, 1.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(5.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch4847 ray through flat Z plane AABB reports plane parameter") {
        const Salix::Ray ray{{0.5f, -0.5f, -8.0f}, {0.0f, 0.0f, 2.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-1.0f, -1.0f, 0.0f), glm::vec3(1.0f, 1.0f, 0.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 4847.0f.
    TEST_CASE("batch4847 ray pointing away from box misses and preserves supplied distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, -1.0f}};
        float distance = 4847.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == 4847.0f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(3.0f).
    TEST_CASE("batch4847 negative X ray from positive side reports forward entry parameter") {
        const Salix::Ray ray{{10.0f, 0.0f, 0.0f}, {-2.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.0f), glm::vec3(4.0f), distance));
        CHECK(distance == doctest::Approx(3.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): a == 48.0f.
    TEST_CASE("batch4847 Vector3 and GLM overloads agree on miss and preserve independent sentinels") {
        const Salix::Ray ray{{10.0f, 10.0f, 10.0f}, {1.0f, 0.0f, 0.0f}};
        float a = 48.0f;
        float b = 47.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(
            ray, Salix::Vector3(-1.0f), Salix::Vector3(1.0f), a));
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-1.0f), glm::vec3(1.0f), b));
        CHECK(a == 48.0f);
        CHECK(b == 47.0f);
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): obb_distance == doctest::Approx(aabb_distance).
    TEST_CASE("batch4847 identity OBB hit matches equivalent centered AABB distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        const glm::vec3 half(2.0f, 3.0f, 4.0f);
        float aabb_distance = -1.0f;
        float obb_distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, -half, half, aabb_distance));
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, glm::mat4(1.0f), half, obb_distance));
        CHECK(obb_distance == doctest::Approx(aabb_distance));
        CHECK(obb_distance == doctest::Approx(6.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(13.0f).
    TEST_CASE("batch4847 translated OBB on negative X axis reports expected entry distance") {
        const Salix::Ray ray{{10.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(-5.0f, 0.0f, 0.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(2.0f, 1.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(13.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.0f).
    TEST_CASE("batch4847 zero thickness Z plane OBB at origin remains hittable") {
        const Salix::Ray ray{{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(
            ray, glm::mat4(1.0f), glm::vec3(0.5f, 0.5f, 0.0f), distance));
        CHECK(distance == doctest::Approx(5.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (check_vec3_approx): ray.origin, camera_position.
    TEST_CASE("batch4847 translated identity view screen ray exposes inverse view translation as origin") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        const glm::vec3 camera_position(4.0f, -8.0f, 47.0f);
        view = glm::translate(glm::mat4(1.0f), -camera_position);
        projection = glm::mat4(1.0f);
        const auto ray = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(25.0f, 75.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(100.0f, 100.0f));
        check_vec3_approx(ray.origin, camera_position);
        check_vec3_approx(ray.direction, glm::vec3(0.0f, 0.0f, 1.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch4847 Vector2 and ImVec2 wrappers agree with negative viewport origin") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(0.0f, 0.0f), Salix::Vector2(-50.0f, -25.0f), Salix::Vector2(200.0f, 100.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(0.0f, 0.0f), ImVec2(-50.0f, -25.0f), ImVec2(200.0f, 100.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch5147") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch5147 positive X axis ray reports expected AABB entry parameter") {
        const Salix::Ray ray{{-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.0f).
    TEST_CASE("batch5147 positive Y axis ray reports expected AABB entry parameter") {
        const Salix::Ray ray{{0.0f, -6.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(5.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch5147 nonunit negative Z direction reports ray parameter rather than Euclidean distance") {
        const Salix::Ray ray{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -2.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(1.0f).
    TEST_CASE("batch5147 ray beginning inside AABB returns forward exit parameter") {
        const Salix::Ray ray{{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(1.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 5147.0f.
    TEST_CASE("batch5147 parallel ray outside slab misses and preserves distance sentinel") {
        const Salix::Ray ray{{0.0f, 3.0f, -5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = 5147.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == 5147.0f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): a == doctest::Approx(b).
    TEST_CASE("batch5147 Vector3 and GLM AABB overloads agree on positive hit distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -8.0f}, {0.0f, 0.0f, 1.0f}};
        float a = -1.0f;
        float b = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, Salix::Vector3(-2.0f), Salix::Vector3(2.0f), a));
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.0f), glm::vec3(2.0f), b));
        CHECK(a == doctest::Approx(b));
        CHECK(a == doctest::Approx(6.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): obb == doctest::Approx(aabb).
    TEST_CASE("batch5147 identity OBB reports same entry parameter as equivalent AABB") {
        const Salix::Ray ray{{0.0f, 0.0f, -8.0f}, {0.0f, 0.0f, 1.0f}};
        const glm::vec3 half(2.0f, 3.0f, 4.0f);
        float aabb = -1.0f;
        float obb = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, -half, half, aabb));
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, glm::mat4(1.0f), half, obb));
        CHECK(obb == doctest::Approx(aabb));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(14.0f).
    TEST_CASE("batch5147 translated OBB along positive Z reports expected local entry distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 5.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(14.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (check_vec3_approx): ray.origin, glm::vec3(0.0f).
    TEST_CASE("batch5147 identity camera center ray respects nonzero viewport origin") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto ray = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(110.0f, 70.0f), Salix::Vector2(10.0f, 20.0f), Salix::Vector2(200.0f, 100.0f));
        check_vec3_approx(ray.origin, glm::vec3(0.0f));
        check_vec3_approx(ray.direction, glm::vec3(0.0f, 0.0f, 1.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch5147 Vector2 and ImVec2 screen ray wrappers agree off center") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(25.0f, 40.0f), Salix::Vector2(5.0f, 10.0f), Salix::Vector2(80.0f, 60.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(25.0f, 40.0f), ImVec2(5.0f, 10.0f), ImVec2(80.0f, 60.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch5547") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch5547 negative X axis ray reports expected AABB entry parameter") {
        const Salix::Ray ray{{5.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(5.0f).
    TEST_CASE("batch5547 negative Y axis ray reports expected AABB entry parameter") {
        const Salix::Ray ray{{0.0f, 6.0f, 0.0f}, {0.0f, -1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(5.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch5547 positive Z nonunit ray reports parameter distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 2.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch5547 ray originating on AABB face returns forward exit parameter") {
        const Salix::Ray ray{{-1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 5547.0f.
    TEST_CASE("batch5547 ray behind AABB misses and preserves distance sentinel") {
        const Salix::Ray ray{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = 5547.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == 5547.0f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): a == 55.0f.
    TEST_CASE("batch5547 Vector3 and GLM AABB overloads agree on miss and preserve sentinels") {
        const Salix::Ray ray{{5.0f, 5.0f, 5.0f}, {1.0f, 0.0f, 0.0f}};
        float a = 55.0f, b = 47.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, Salix::Vector3(-1.0f), Salix::Vector3(1.0f), a));
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), b));
        CHECK(a == 55.0f);
        CHECK(b == 47.0f);
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(14.0f).
    TEST_CASE("batch5547 translated OBB along positive X reports expected local entry") {
        const Salix::Ray ray{{-10.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, 0.0f, 0.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(14.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 5547.0f.
    TEST_CASE("batch5547 translated OBB outside parallel ray misses") {
        const Salix::Ray ray{{0.0f, 5.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 5.0f));
        float distance = 5547.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f), distance));
        CHECK(distance == 5547.0f);
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(ray.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch5547 identity camera center ray is normalized and points positive Z") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto ray = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(50.0f, 50.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(100.0f, 100.0f));
        check_vec3_approx(ray.origin, glm::vec3(0.0f));
        check_vec3_approx(ray.direction, glm::vec3(0.0f, 0.0f, 1.0f));
        CHECK(glm::length(ray.direction) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch5547 Vector2 and ImVec2 wrappers agree at bottom right corner under identity projection") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(100.0f, 100.0f), Salix::Vector2(0.0f, 0.0f), Salix::Vector2(100.0f, 100.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(100.0f, 100.0f), ImVec2(0.0f, 0.0f), ImVec2(100.0f, 100.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
        check_vec3_approx(a.direction, glm::vec3(0.0f, 0.0f, 1.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch5947") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch5947 positive X axis ray hits AABB at expected entry parameter") {
        const Salix::Ray ray{{-5.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch5947 negative X axis ray hits AABB at expected entry parameter") {
        const Salix::Ray ray{{5.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch5947 ray starting inside AABB returns forward exit parameter") {
        const Salix::Ray ray{{0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-2.0f), glm::vec3(2.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 5947.0f.
    TEST_CASE("batch5947 ray pointing away from AABB misses and preserves sentinel") {
        const Salix::Ray ray{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = 5947.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == 5947.0f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 47.0f.
    TEST_CASE("batch5947 parallel ray outside slab misses without mutating distance") {
        const Salix::Ray ray{{0.0f, 3.0f, -5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = 47.0f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == 47.0f);
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): vector_distance == doctest::Approx(glm_distance).
    TEST_CASE("batch5947 Vector3 and GLM AABB overloads agree on hit distance") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        float vector_distance = -1.0f;
        float glm_distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, Salix::Vector3(-2.0f), Salix::Vector3(2.0f), vector_distance));
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-2.0f), glm::vec3(2.0f), glm_distance));
        CHECK(vector_distance == doctest::Approx(glm_distance));
        CHECK(vector_distance == doctest::Approx(8.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): obb == doctest::Approx(aabb).
    TEST_CASE("batch5947 identity OBB agrees with equivalent AABB") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        const glm::vec3 half_extents(2.0f, 3.0f, 4.0f);
        float aabb = -1.0f;
        float obb = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, -half_extents, half_extents, aabb));
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, glm::mat4(1.0f), half_extents, obb));
        CHECK(obb == doctest::Approx(aabb));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(14.0f).
    TEST_CASE("batch5947 translated OBB along positive Z reports expected local entry") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 5.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(14.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(ray.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch5947 identity camera center screen ray is normalized positive Z") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto ray = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(50.0f, 50.0f), Salix::Vector2(0.0f, 0.0f),
            Salix::Vector2(100.0f, 100.0f));
        check_vec3_approx(ray.origin, glm::vec3(0.0f));
        check_vec3_approx(ray.direction, glm::vec3(0.0f, 0.0f, 1.0f));
        CHECK(glm::length(ray.direction) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch5947 Vector2 and ImVec2 screen ray overloads agree off center") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(25.0f, 75.0f), Salix::Vector2(5.0f, 10.0f),
            Salix::Vector2(100.0f, 100.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(25.0f, 75.0f), ImVec2(5.0f, 10.0f),
            ImVec2(100.0f, 100.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch6047") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6047 positive Y axis ray hits AABB at expected entry parameter") {
        const Salix::Ray ray{{0.0f, -5.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6047 negative Y axis ray hits AABB at expected entry parameter") {
        const Salix::Ray ray{{0.0f, 5.0f, 0.0f}, {0.0f, -1.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6047 positive Z axis ray hits AABB at expected entry parameter") {
        const Salix::Ray ray{{0.0f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6047 negative Z axis ray hits AABB at expected entry parameter") {
        const Salix::Ray ray{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, -1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(6.0f).
    TEST_CASE("batch6047 nonuniform AABB reports entry through nearest Z face") {
        const Salix::Ray ray{{0.0f, 0.0f, -10.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-2.0f, -3.0f, -4.0f), glm::vec3(2.0f, 3.0f, 4.0f), distance));
        CHECK(distance == doctest::Approx(6.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6047 translated AABB on X reports world entry parameter") {
        const Salix::Ray ray{{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(4.0f, -1.0f, -1.0f), glm::vec3(6.0f, 1.0f, 1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): vector_distance == 60.47f.
    TEST_CASE("batch6047 Vector3 and GLM miss overloads both preserve distance sentinels") {
        const Salix::Ray ray{{0.0f, 4.0f, -5.0f}, {0.0f, 0.0f, 1.0f}};
        float vector_distance = 60.47f;
        float glm_distance = 47.06f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(
            ray, Salix::Vector3(-1.0f), Salix::Vector3(1.0f), vector_distance));
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-1.0f), glm::vec3(1.0f), glm_distance));
        CHECK(vector_distance == 60.47f);
        CHECK(glm_distance == 47.06f);
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.0f).
    TEST_CASE("batch6047 identity OBB hit on X matches its half extent") {
        const Salix::Ray ray{{-10.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(
            ray, glm::mat4(1.0f), glm::vec3(2.0f, 3.0f, 4.0f), distance));
        CHECK(distance == doctest::Approx(8.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(14.0f).
    TEST_CASE("batch6047 translated OBB on X reports transformed entry parameter") {
        const Salix::Ray ray{{-10.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, 0.0f, 0.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(14.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch6047 Vector2 and ImVec2 wrappers agree with viewport offset") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(160.0f, 95.0f), Salix::Vector2(100.0f, 50.0f),
            Salix::Vector2(120.0f, 90.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(160.0f, 95.0f), ImVec2(100.0f, 50.0f),
            ImVec2(120.0f, 90.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
    }
}

TEST_SUITE("Salix::math::RayCastingBatch6147") {
    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch6147 nonunit positive X direction reports ray parameter not Euclidean distance") {
        const Salix::Ray ray{{-5.0f, 0.0f, 0.0f}, {2.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(2.0f).
    TEST_CASE("batch6147 nonunit negative X direction reports matching ray parameter") {
        const Salix::Ray ray{{5.0f, 0.0f, 0.0f}, {-2.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(2.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6147 inside nonuniform AABB exits through positive Z face") {
        const Salix::Ray ray{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(
            ray, glm::vec3(-2.0f, -3.0f, -4.0f), glm::vec3(2.0f, 3.0f, 4.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6147 parallel components inside slabs still allow forward Z hit") {
        const Salix::Ray ray{{0.5f, -0.5f, -5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. An inside origin selects forward exit.
    // Observable (CHECK): distance == doctest::Approx(4.0f).
    TEST_CASE("batch6147 ray just inside X slab boundary still intersects") {
        const Salix::Ray ray{{0.999f, 0.0f, -5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsAABB(ray, glm::vec3(-1.0f), glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(4.0f));
    }

    // QA-006 teaching: AABB intersects the near/far intervals of the three coordinate slabs. Miss leaves caller's distance untouched.
    // Observable (CHECK): distance == 61.47f.
    TEST_CASE("batch6147 Vector3 overload pointing away preserves caller sentinel") {
        const Salix::Ray ray{{0.0f, 0.0f, 5.0f}, {0.0f, 0.0f, 1.0f}};
        float distance = 61.47f;
        CHECK_FALSE(Salix::Raycast::IntersectsAABB(
            ray, Salix::Vector3(-1.0f), Salix::Vector3(1.0f), distance));
        CHECK(distance == 61.47f);
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(8.0f).
    TEST_CASE("batch6147 identity OBB hit from positive X reports expected entry") {
        const Salix::Ray ray{{10.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(
            ray, glm::mat4(1.0f), glm::vec3(2.0f, 3.0f, 4.0f), distance));
        CHECK(distance == doctest::Approx(8.0f));
    }

    // QA-006 teaching: OBB maps ray into inverse model space and normalizes local direction before slab intersection; scaled-model parameter is local. A hit records the positive near parameter or forward exit.
    // Observable (CHECK): distance == doctest::Approx(14.0f).
    TEST_CASE("batch6147 translated OBB on negative X reports local entry parameter") {
        const Salix::Ray ray{{10.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}};
        const auto model = glm::translate(glm::mat4(1.0f), glm::vec3(-5.0f, 0.0f, 0.0f));
        float distance = -1.0f;
        REQUIRE(Salix::Raycast::IntersectsOBB(ray, model, glm::vec3(1.0f), distance));
        CHECK(distance == doctest::Approx(14.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(ray.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch6147 identity camera viewport offset center remains normalized positive Z") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto ray = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(160.0f, 95.0f), Salix::Vector2(100.0f, 50.0f),
            Salix::Vector2(120.0f, 90.0f));
        check_vec3_approx(ray.origin, glm::vec3(0.0f));
        check_vec3_approx(ray.direction, glm::vec3(0.0f, 0.0f, 1.0f));
        CHECK(glm::length(ray.direction) == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Screen picking subtracts viewport origin, inverts Y into NDC, unprojects using inverse projection*view and normalizes direction; camera origin comes from inverse view. ImVec2 overload forwards values.
    // Observable (CHECK): glm::length(a.direction) == doctest::Approx(1.0f).
    TEST_CASE("batch6147 Vector2 and ImVec2 wrappers agree at offset viewport corner") {
        MockICamera camera;
        auto& view = const_cast<glm::mat4&>(camera.get_view_matrix());
        auto& projection = const_cast<glm::mat4&>(camera.get_projection_matrix());
        view = glm::mat4(1.0f);
        projection = glm::mat4(1.0f);
        const auto a = Salix::Raycast::CreateRayFromScreen(
            &camera, Salix::Vector2(220.0f, 140.0f), Salix::Vector2(100.0f, 50.0f),
            Salix::Vector2(120.0f, 90.0f));
        const auto b = Salix::Raycast::CreateRayFromScreen(
            &camera, ImVec2(220.0f, 140.0f), ImVec2(100.0f, 50.0f),
            ImVec2(120.0f, 90.0f));
        check_vec3_approx(a.origin, b.origin);
        check_vec3_approx(a.direction, b.direction);
        CHECK(glm::length(a.direction) == doctest::Approx(1.0f));
    }
}
