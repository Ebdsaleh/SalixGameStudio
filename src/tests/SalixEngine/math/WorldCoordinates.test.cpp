// QA-006 contract: WorldCoordinateConvention maps public SalixStandard +Z-forward data to legacy internal -Z-forward without modifying the existing Transform implementation.
// Basis conversion applies to already-formed affine matrices: position and rotation can reflect differently from naïvely negating input Euler angles.
// The tests check homogeneous point equivalence, parent-child composition, determinant and roundtrip using GLM; no renderer or ECS scene conversion is performed.
#include <doctest.h>
#include <Salix/math/WorldCoordinates.h>
#include <Salix/ecs/Transform.h>
#include <glm/gtc/matrix_transform.hpp>

namespace {
    using Convention = Salix::WorldCoordinateConvention;
    constexpr auto legacy = Convention::Legacy;
    constexpr auto standard = Convention::SalixStandard;

    void check_vector(const glm::vec3& actual, const glm::vec3& expected) {
        for (int i = 0; i < 3; ++i) {
            CHECK(actual[i] == doctest::Approx(expected[i]).epsilon(1.0e-5));
        }
    }

    void check_matrix(const glm::mat4& actual, const glm::mat4& expected) {
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                CHECK(actual[col][row] == doctest::Approx(expected[col][row]).epsilon(1.0e-5));
            }
        }
    }
}

TEST_SUITE("CRI073a") {
    // QA-006 teaching: Converting Legacy-to-Legacy or Standard-to-Standard must be identity for vectors and complete signed affine matrices.
    TEST_CASE("same convention preserves vectors and affine transforms") {
        const glm::vec3 p(-3.0f, 8.0f, 5.0f);
        const glm::mat4 model = glm::translate(glm::mat4(1.0f), p)
            * glm::rotate(glm::mat4(1.0f), glm::radians(37.0f), glm::vec3(1,0,0))
            * glm::scale(glm::mat4(1.0f), glm::vec3(2,3,-4));
        check_vector(Salix::convert_world_vector(p, legacy, legacy), p);
        check_vector(Salix::convert_world_vector(p, standard, standard), p);
        check_matrix(Salix::convert_world_transform(model, legacy, legacy), model);
        check_matrix(Salix::convert_world_transform(model, standard, standard), model);
    }

    // QA-006 teaching: Standard and Legacy retain X/Y but reflect Z; reversing the conversion preserves vector length and original coordinates.
    TEST_CASE("Salix Standard directions map to existing internal directions") {
        check_vector(Salix::convert_world_vector(glm::vec3(1,0,0), standard, legacy), glm::vec3(1,0,0));
        check_vector(Salix::convert_world_vector(glm::vec3(0,1,0), standard, legacy), glm::vec3(0,1,0));
        check_vector(Salix::convert_world_vector(glm::vec3(0,0,1), standard, legacy), glm::vec3(0,0,-1));
        check_vector(Salix::convert_world_vector(glm::vec3(0,0,-1), legacy, standard), glm::vec3(0,0,1));
        const glm::vec3 p(-7.0f, 3.0f, 100.0f);
        const auto internal = Salix::convert_world_vector(p, standard, legacy);
        check_vector(internal, glm::vec3(-7,3,-100));
        check_vector(Salix::convert_world_vector(internal, legacy, standard), p);
        CHECK(glm::length(internal) == doctest::Approx(glm::length(p)));
    }

    // QA-006 teaching: Converting affine translation flips Z exactly while preserving X/Y and allows the inverse mapping back.
    TEST_CASE("affine translation converts Z without changing X or Y") {
        const auto public_model = glm::translate(glm::mat4(1.0f), glm::vec3(5,7,100));
        const auto expected = glm::translate(glm::mat4(1.0f), glm::vec3(5,7,-100));
        check_matrix(Salix::convert_world_transform(public_model, standard, legacy), expected);
        check_matrix(Salix::convert_world_transform(expected, legacy, standard), public_model);
    }

    // QA-006 teaching: Under a basis reflection, X/Y rotation matrices reverse sign whereas Z rotations do not; this does not define future public Euler composition order.
    TEST_CASE("basis reflection preserves supplied rotations rather than negating all angles") {
        const auto x = glm::vec3(1,0,0);
        const auto y = glm::vec3(0,1,0);
        const auto z = glm::vec3(0,0,1);
        const float angle = glm::radians(35.0f);
        // These are already-constructed mathematical rotation matrices, not
        // a definition of the future public Euler-angle API or Unity order.
        check_matrix(Salix::convert_world_transform(glm::rotate(glm::mat4(1), angle, x), standard, legacy),
                     glm::rotate(glm::mat4(1), -angle, x));
        check_matrix(Salix::convert_world_transform(glm::rotate(glm::mat4(1), angle, y), standard, legacy),
                     glm::rotate(glm::mat4(1), -angle, y));
        check_matrix(Salix::convert_world_transform(glm::rotate(glm::mat4(1), angle, z), standard, legacy),
                     glm::rotate(glm::mat4(1), angle, z));
    }

    // QA-006 teaching: Converting an affine with translation, arbitrary-axis rotation and signed scale must roundtrip and commute with applying it to a point.
    TEST_CASE("affine conversion round trips and preserves transformed point equivalence") {
        const glm::mat4 model = glm::translate(glm::mat4(1), glm::vec3(-3,2,9))
            * glm::rotate(glm::mat4(1), glm::radians(47.0f), glm::normalize(glm::vec3(1,2,3)))
            * glm::scale(glm::mat4(1), glm::vec3(-2,3,0.5f));
        const auto converted = Salix::convert_world_transform(model, standard, legacy);
        check_matrix(Salix::convert_world_transform(converted, legacy, standard), model);
        const glm::vec3 p(4,-2,7);
        const auto expected = Salix::convert_world_vector(glm::vec3(model * glm::vec4(p,1)), standard, legacy);
        const auto mapped = Salix::convert_world_vector(p, standard, legacy);
        check_vector(glm::vec3(converted * glm::vec4(mapped,1)), expected);
        CHECK(glm::determinant(converted) == doctest::Approx(glm::determinant(model)));
    }

    // QA-006 teaching: Basis conversion of a composed parent-child transform must equal separately converting both matrices and then multiplying in order.
    TEST_CASE("basis conversion commutes with parent child composition") {
        const auto parent = glm::translate(glm::mat4(1), glm::vec3(2,3,4))
            * glm::rotate(glm::mat4(1), glm::radians(50.0f), glm::vec3(0,1,0))
            * glm::scale(glm::mat4(1), glm::vec3(2,1,3));
        const auto child = glm::translate(glm::mat4(1), glm::vec3(-5,2,6))
            * glm::rotate(glm::mat4(1), glm::radians(25.0f), glm::vec3(1,0,0))
            * glm::scale(glm::mat4(1), glm::vec3(1,-2,0.5f));
        const auto world = Salix::convert_world_transform(parent * child, standard, legacy);
        const auto converted_parent = Salix::convert_world_transform(parent, standard, legacy);
        const auto converted_child = Salix::convert_world_transform(child, standard, legacy);
        check_matrix(world, converted_parent * converted_child);
    }

    // QA-006 teaching: Existing Transform forward/up/right and TRS model matrix stay in their legacy convention; public conversion is an explicit boundary, not a mutation.
    TEST_CASE("existing Transform directions and matrix convention stay unchanged") {
        Salix::Transform transform;
        check_vector(transform.get_forward(), glm::vec3(0,0,-1));
        check_vector(transform.get_up(), glm::vec3(0,1,0));
        check_vector(transform.get_right(), glm::vec3(1,0,0));
        transform.set_position(2.0f, 3.0f, -4.0f);
        transform.set_rotation(0.0f, 0.0f, 90.0f);
        transform.set_scale(2.0f, 3.0f, 1.0f);
        const auto expected = glm::translate(glm::mat4(1), glm::vec3(2,3,-4))
            * glm::rotate(glm::mat4(1), glm::radians(90.0f), glm::vec3(0,0,1))
            * glm::scale(glm::mat4(1), glm::vec3(2,3,1));
        const auto internal = transform.get_model_matrix();
        check_matrix(internal, expected);
        const auto public_model = Salix::convert_world_transform(internal, legacy, standard);
        check_vector(glm::vec3(public_model[3]), glm::vec3(2,3,4));
        check_matrix(transform.get_model_matrix(), expected);
        check_matrix(Salix::convert_world_transform(public_model, standard, legacy), internal);
    }
}
