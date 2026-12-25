// QA-006 suite contract: Transform owns local position/Euler-degree rotation/scale and non-owning hierarchy pointers. Model matrices compose local TRS with ancestors; world getters decompose the model matrix. Reparent/orphan captures previous world matrix, updates both link lists, and derives local TRS via inverse parent model. Destruction detaches safely; valid nondegenerate test cases do not establish arbitrary shear/singular-matrix support. Cereal persists local values rather than parent pointers.
// =================================================================================
// Filename:    src/Tests/SalixEngine/assets/Transform.test.cpp
// Description: Contains unit tests for the Transform class functions.
// =================================================================================
#pragma once
#include <doctest.h>
#include <Salix/ecs/Transform.h>
#include <Salix/math/Vector3.h>
#include <Salix/core/SimpleGuid.h>
#include <glm/gtx/matrix_operation.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <algorithm>
#include <cmath>
#include <memory>
#include <cereal/archives/json.hpp> // For the JSON archive
#include <sstream>                  // For std::stringstream




TEST_SUITE("Salix::ecs::Transform") {
    // A helper for comparing Vector3 with tolerance
    // This is needed because floating point math can have tiny precision errors.
    inline void check_vector3_approximate(const Salix::Vector3& vec, float x, float y, float z) {
        CHECK(vec.x == doctest::Approx(x)); 
        CHECK(vec.y == doctest::Approx(y)); 
        CHECK(vec.z == doctest::Approx(z));
    }

    // This helper function is overloaded to compare two Vector3 objects equality directly.
    // To make assertions much cleaner.
    inline void check_vector3_approximate(const Salix::Vector3& result, const Salix::Vector3& expected) {
        CHECK(result.x == doctest::Approx(expected.x));
        CHECK(result.y == doctest::Approx(expected.y));
        CHECK(result.z == doctest::Approx(expected.z));
    }
    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK_FALSE): default_transform.get() == nullptr.
    TEST_CASE("initialization and default values") {
        // ARRANGE
        Salix::SimpleGuid::reset_counter_for_testing();       
        std::unique_ptr<Salix::Transform> default_transform;
        default_transform = std::make_unique<Salix::Transform>();
        std::string class_name = "Transform";        //ASSERT: Check all default values.
        CHECK_FALSE(default_transform.get() == nullptr);
        CHECK(default_transform->get_class_name() == class_name);
        CHECK(default_transform->get_name() == "Transform");
        CHECK(default_transform->get_owner() == nullptr);
        CHECK(default_transform->get_id().get_value() == 1);
        CHECK(default_transform->get_parent() == nullptr);
        CHECK(default_transform->get_children().size() == 0);
        CHECK_FALSE(default_transform->get_id_as_ptr() == nullptr);
        CHECK(default_transform->get_model_matrix() == glm::mat4({1.0f}));
        // Check default transform local-space values.
        check_vector3_approximate(default_transform->get_position(), 0.0f, 0.0f, 0.0f);
        check_vector3_approximate(default_transform->get_rotation(), 0.0f, 0.0f, 0.0f);
        check_vector3_approximate(default_transform->get_scale(), 1.0f, 1.0f, 1.0f);
        // Check default transform world-space value.
        check_vector3_approximate(default_transform->get_world_position(), 0.0f, 0.0f, 0.0f);
        check_vector3_approximate(default_transform->get_world_rotation(), 0.0f, 0.0f, 0.0f);
        check_vector3_approximate(default_transform->get_world_scale(), 1.0f, 1.0f, 1.0f);
    }
    // QA-006 teaching: Transform update currently ignores delta_time; no simulation step modifies stored local TRS.
    // Observable (CHECK): delta_time == 1.0f.
    TEST_CASE("update method does not alter 'delta_time' value") {
        // ARRANGE
        auto transform = std::make_unique<Salix::Transform>();

        // ACT
        float delta_time = 1.0f;
        transform->update(delta_time);
        // ASSERT: update method will return void and will not change delta_time value
        CHECK( delta_time == 1.0f);

    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (check_vector3_approximate): Salix::Vector3(actual_result.x, actual_result.y, actual_result.z), Salix::Vector3(expected_result.x, expected_result.y, expected_result.z).
    TEST_CASE("a root transform's local and world rotations are equivalent") {
        // ARRANGE
        Salix::Transform root;
        REQUIRE(root.get_parent() == nullptr);

        Salix::Vector3 new_rotation(45.f, 90.f, 180.f);

        // ACT
        root.set_rotation(new_rotation);

        // ASSERT: We can't compare the raw angles. Instead, we check that
        // both sets of angles produce the same final orientation. We do this
        // by rotating a base direction vector and checking if the results match.
        glm::vec3 test_vector(0.0f, 1.0f, 0.0f); // A simple 'up' vector

        // 1. Rotate the vector using the ORIGINAL local rotation angles
        glm::quat original_quat = glm::quat(glm::radians(root.get_rotation().to_glm()));
        glm::vec3 expected_result = original_quat * test_vector;

        // 2. Rotate the vector using the RESULTING world rotation angles
        glm::quat world_quat = glm::quat(glm::radians(root.get_world_rotation().to_glm()));
        glm::vec3 actual_result = world_quat * test_vector;

        // 3. The final rotated vectors should be nearly identical.
        check_vector3_approximate(
            Salix::Vector3(actual_result.x, actual_result.y, actual_result.z),
            Salix::Vector3(expected_result.x, expected_result.y, expected_result.z)
        );
    }

    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (check_vector3_approximate): child.get_world_position(), 15.0f, 5.0f, 0.0f.
    TEST_CASE("set_world transform correctly modifies a child transform") {
        // ARRANGE: Create a parent with an offset transform and a child.
        Salix::Transform parent;
        parent.set_position(10.0f, 0.0f, 0.0f);
        parent.set_rotation(0.0f, 90.0f, 0.0f); // Rotated to face along the world +X axis
        parent.set_scale(2.0f, 2.0f, 2.0f);

        Salix::Transform child;
        child.set_parent(&parent);

        SUBCASE("for position") {
            // ACT: Set the child's desired WORLD position.
            Salix::Vector3 desired_world_pos(15.0f, 5.0f, 0.0f);
            child.set_world_position(desired_world_pos);

            // ASSERT: The child's world position should now be exactly what we set it to.
            // We don't need to check the local position, as that's an implementation detail.
            check_vector3_approximate(child.get_world_position(), 15.0f, 5.0f, 0.0f);
        }

        SUBCASE("for rotation") {
            // ACT: Set the child's desired WORLD rotation.
            Salix::Vector3 desired_world_rot(0.0f, 135.0f, 0.0f);
            child.set_world_rotation(desired_world_rot);

            // ASSERT: We test for EQUIVALENCE, not equality of the raw Euler angles.
            glm::vec3 test_vector(0.0f, 1.0f, 0.0f); // A simple 'up' vector

            // 1. Rotate the vector using the DESIRED world rotation
            glm::quat desired_quat = glm::quat(glm::radians(desired_world_rot.to_glm()));
            glm::vec3 expected_result = desired_quat * test_vector;

            // 2. Rotate the vector using the ACTUAL resulting world rotation
            glm::quat actual_quat = glm::quat(glm::radians(child.get_world_rotation().to_glm()));
            glm::vec3 actual_result = actual_quat * test_vector;

            // 3. The final rotated vectors should be nearly identical.
            check_vector3_approximate(
                Salix::Vector3(actual_result.x, actual_result.y, actual_result.z),
                Salix::Vector3(expected_result.x, expected_result.y, expected_result.z)
            );
        }

        SUBCASE("for scale") {
            // ACT: Set the child's desired WORLD scale.
            Salix::Vector3 desired_world_scale(3.0f, 3.0f, 3.0f);
            child.set_world_scale(desired_world_scale);

            // ASSERT: The child's world scale should be what we set it to.
            check_vector3_approximate(child.get_world_scale(), 3.0f, 3.0f, 3.0f);

            // ASSERT: The child's LOCAL scale should be 1.5.
            // Parent is scaled by 2. To get a final world scale of 3,
            // the local scale must be 1.5 (because 2 * 1.5 = 3).
            check_vector3_approximate(child.get_scale(), 1.5f, 1.5f, 1.5f);
        }
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_position() == Salix::Vector3(2.0f, 0.0f, 0.0f).
    TEST_CASE("preserves world transform (position, rotation, scale) when reparenting") {
        // ARRANGE
        Salix::Transform root;
        root.set_position(10.0f, 0.0f, 0.0f);
        root.set_rotation(0.0f, 90.0f, 0.0f); // Add root rotation

        Salix::Transform parent;
        parent.set_parent(&root);
        parent.set_position(5.0f, 0.0f, 0.0f);
        parent.set_scale(2.0f, 2.0f, 2.0f); // Add parent scale

        Salix::Transform child;
        child.set_parent(&parent);
        child.set_position(2.0f, 0.0f, 0.0f);
        child.set_rotation(0.0f, 0.0f, 45.0f); // Add child rotation
        child.set_scale(1.0f, 1.0f, 1.0f);

        // Confirm the child's local transform values
        CHECK(child.get_position() == Salix::Vector3(2.0f, 0.0f, 0.0f));
        CHECK(child.get_rotation() == Salix::Vector3(0.0f, 0.0f, 45.0f));
        CHECK(child.get_scale() == Salix::Vector3(1.0f, 1.0f, 1.0f));

        // Store the child's initial world state
        Salix::Vector3 initial_world_pos = child.get_world_position();
        Salix::Vector3 initial_world_rot = child.get_world_rotation();
        Salix::Vector3 initial_world_scale = child.get_world_scale();

        // ACT: Reparent the child to the root
        child.set_parent(&root);

        // ASSERT: The child's world state should NOT have changed.
        check_vector3_approximate(child.get_world_position(), initial_world_pos.x, initial_world_pos.y, initial_world_pos.z);
        check_vector3_approximate(child.get_world_rotation(), initial_world_rot.x, initial_world_rot.y, initial_world_rot.z);
        check_vector3_approximate(child.get_world_scale(), initial_world_scale.x, initial_world_scale.y, initial_world_scale.z);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_parent() == nullptr.
    TEST_CASE("preserves world transform when released from parent") {
        // ARRANGE: Create a simple hierarchy: root -> parent -> child
        Salix::Transform root;
        root.set_position(10.0f, 0.0f, 0.0f);

        Salix::Transform parent;
        parent.set_parent(&root);
        parent.set_position(5.0f, 0.0f, 0.0f);

        Salix::Transform child;
        child.set_parent(&parent);
        child.set_position(2.0f, 0.0f, 0.0f);

        // The child's initial world position is 17
        Salix::Vector3 initial_world_pos = child.get_world_position();
        check_vector3_approximate(initial_world_pos, 17.0f, 0.0f, 0.0f);

        // ACT: Release the child, making it a root object.
        child.release_from_parent();

        // ASSERT: The child's world position should still be 17.
        Salix::Vector3 final_world_pos = child.get_world_position();
        check_vector3_approximate(final_world_pos, 17.0f, 0.0f, 0.0f);

        // ASSERT: Its local position should now BE its world position.
        Salix::Vector3 final_local_pos = child.get_position();
        check_vector3_approximate(final_local_pos, 17.0f, 0.0f, 0.0f);

        // ASSERT: Its parent should be null.
        CHECK(child.get_parent() == nullptr);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): transform.get_parent() == nullptr.
    TEST_CASE("cannot set self as parent") {
        // ARRANGE
        Salix::Transform transform;

        //ACT
        transform.set_parent(&transform);

        // ASSERT
        CHECK(transform.get_parent() == nullptr);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.is_child_of(&parent).
    TEST_CASE("'set_parent()' adds child to parent's children list") {
        // ARRANGE
        Salix::Transform parent;
        Salix::Transform child;

        // ACT
        child.set_parent(&parent);

        // ASSERT
        // Check that the parent's internal list now contains the child.
        CHECK(child.is_child_of(&parent));
        CHECK(parent.get_children().size() == 1);
        CHECK(parent.get_children()[0] == &child);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent.get_children().empty() == true.
    TEST_CASE("set_parent to nullptr removes child from old parent's list") {
        // ARRANGE
        Salix::Transform parent;
        Salix::Transform child;
        child.set_parent(&parent);

        // Pre-condition check to make sure the setup is correct
        REQUIRE(parent.get_children().size() == 1);

        // ACT
        child.set_parent(nullptr);

        // ASSERT
        // Check that the parent's internal list is now empty.
        CHECK(parent.get_children().empty() == true);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child->get_parent() == parent.get().
    TEST_CASE("release child from parent when parent is destroyed") {
        // Arrange
        std::unique_ptr<Salix::Transform> parent;
        parent = std::make_unique<Salix::Transform>();
        std::unique_ptr<Salix::Transform> child;
        child = std::make_unique<Salix::Transform>();

        // Add child to parent and confirm.
        child->set_parent(parent.get());
        CHECK(child->get_parent() == parent.get());

        // Purge the parent and confirm the child no longer has a reference to the parent.
        parent.reset();
        CHECK(child->get_parent() == nullptr);

    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent->get_children().empty() == true.
    TEST_CASE("removes self from parent's children list when destroyed") {
        // ARRANGE
        auto parent = std::make_unique<Salix::Transform>();
        auto child = std::make_unique<Salix::Transform>();

        // Add child to parent and confirm the parent's list has one entry.
        child->set_parent(parent.get());
        REQUIRE(parent->get_children().size() == 1);

        // ACT: Destroy the CHILD object.
        child.reset();

        // ASSERT: The parent's list of children should now be empty.
        CHECK(parent->get_children().empty() == true);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK_FALSE): parent->is_child_of(child.get()) == true.
    TEST_CASE("child cannot be a parent of its parent") {
        // ARRANGE
        auto parent = std::make_unique<Salix::Transform>();
        auto child = std::make_unique<Salix::Transform>();

        // Add child to parent and confirm the parent's list has one entry.
        child->set_parent(parent.get());
        REQUIRE(parent->get_children().size() == 1);

        // Confirm the child is a child of the parent Transform.
        CHECK(child->is_child_of(parent.get()));

        // ASSERT: parent cannot become the child of its child.
        parent->set_parent(child.get());
        CHECK(parent->get_parent() == nullptr);
        CHECK_FALSE(parent->is_child_of(child.get()) == true);

        // Check that child is still a child parent.
        CHECK(child->is_child_of(parent.get()) == true);

    }
    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (check_vector3_approximate): root_0_initial_position, 0.0f, 0.0f, 0.0f.
    TEST_CASE("translate correctly modifies a root transform's position") {
        // ARRANGE
        Salix::Transform root_0, root_1, root_2;
        Salix::Vector3 root_0_initial_position = root_0.get_position();
        Salix::Vector3 root_1_initial_position = root_1.get_position();
        Salix::Vector3 root_2_initial_position = root_2.get_position();

        check_vector3_approximate(root_0_initial_position, 0.0f, 0.0f, 0.0f);
        check_vector3_approximate(root_1_initial_position, 0.0f, 0.0f, 0.0f);
        check_vector3_approximate(root_2_initial_position, 0.0f, 0.0f, 0.0f);

        Salix::Vector3 translation(10.0f, 0.0f, 5.0f);
        float translate_x = 15.0f;
        float translate_y = 2.0f;
        float translate_z = 10.0f;
        glm::vec3 delta_position = glm::vec3(23.5f, 5.1f, 1.3f);

        SUBCASE("with 'Salix::Vector3'") {
            // ACT
            root_0.translate(translation);
        
            // ASSERT
            Salix::Vector3 final_position_0 = root_0.get_position();
            check_vector3_approximate(final_position_0, 10.0f, 0.0f, 5.0f);
        }
        SUBCASE("with floats") {
            // ACT
            root_1.translate(translate_x, translate_y, translate_z);
        
            // ASSERT
            Salix::Vector3 final_position_1 = root_1.get_position();
            check_vector3_approximate(final_position_1, 15.0f, 2.0f, 10.0f);
        }
        SUBCASE("with 'glm::vec3'") {
            // ACT
            root_2.translate(delta_position);
        
            // ASSERT
            Salix::Vector3 final_position_2 = root_2.get_position();
            check_vector3_approximate(final_position_2, 23.5f, 5.1f, 1.3f);
        }
    }
    // Space left here for testing child transforms updating with parents.
        
    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): transform_0->get_position() == Salix::Vector3::Zero.
    TEST_CASE("correctly set the position of transform") {
        // ARRANGE
        auto transform_0 = std::make_unique<Salix::Transform>();
        auto transform_1 = std::make_unique<Salix::Transform>();
        CHECK(transform_0->get_position() == Salix::Vector3::Zero);
        CHECK(transform_1->get_position() == Salix::Vector3::Zero);


        SUBCASE("for 'Vector3") {
            // ACT
           Salix::Vector3 new_position = Salix::Vector3(55.0f, 1.0f, 3.0f);
            //ASSERT
            transform_0->set_position(new_position);
            check_vector3_approximate(transform_0->get_position(), Salix::Vector3(55.0f, 1.0f, 3.0f));
        }
        SUBCASE("for floats") {
            // ACT
            float new_position_x = 32.0f;
            float new_position_y = -10.0f;
            float new_position_z = -5.0f;
            transform_1->set_position(new_position_x, new_position_y, new_position_z);                  
            // ASSERT
            check_vector3_approximate(transform_1->get_position(), new_position_x, new_position_y, new_position_z);
        }
        transform_0.reset();
        transform_1.reset();
    }

    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): transform_0->get_rotation() == Salix::Vector3::Zero.
    TEST_CASE("correctly set the rotation of transform") {
        // ARRANGE
        auto transform_0 = std::make_unique<Salix::Transform>();
        auto transform_1 = std::make_unique<Salix::Transform>();
        CHECK(transform_0->get_rotation() == Salix::Vector3::Zero);
        CHECK(transform_1->get_rotation() == Salix::Vector3::Zero);


        SUBCASE("for 'Vector3") {
            // ACT
           Salix::Vector3 new_rotation = Salix::Vector3(0.0f, 90.0f, 0.0f);
            //ASSERT
            transform_0->set_rotation(new_rotation);
            check_vector3_approximate(transform_0->get_rotation(), Salix::Vector3(0.0f, 90.0f, 0.0f));
        }
        SUBCASE("for floats") {
            // ACT
            float new_rotation_x = 0.0f;
            float new_rotation_y = 0.0f;
            float new_rotation_z = -45.0f;
            transform_1->set_rotation(new_rotation_x, new_rotation_y, new_rotation_z);                  
            // ASSERT
            check_vector3_approximate(transform_1->get_rotation(), new_rotation_x, new_rotation_y, new_rotation_z);
        }
        transform_0.reset();
        transform_1.reset();
    }
    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): transform_0->get_scale() == Salix::Vector3(1.0f, 1.0f, 1.0f).
    TEST_CASE("correctly set the scale of transform") {
        // ARRANGE
        auto transform_0 = std::make_unique<Salix::Transform>();
        auto transform_1 = std::make_unique<Salix::Transform>();
        CHECK(transform_0->get_scale() == Salix::Vector3(1.0f, 1.0f, 1.0f));
        CHECK(transform_1->get_scale() == Salix::Vector3(1.0f, 1.0f, 1.0f));


        SUBCASE("for 'Vector3") {
            // ACT
           Salix::Vector3 new_scale = Salix::Vector3(4.0f, 4.0f, 2.0f);
            //ASSERT
            transform_0->set_scale(new_scale);
            check_vector3_approximate(transform_0->get_scale(), Salix::Vector3(4.0f, 4.0f, 2.0f));
        }
        SUBCASE("for floats") {
            // ACT
            float new_scale_x = 10.0f;
            float new_scale_y = 4.0f;
            float new_scale_z = 20.0f;
            transform_1->set_scale(new_scale_x, new_scale_y, new_scale_z);   

            // ASSERT
            check_vector3_approximate(transform_1->get_scale(), new_scale_x, new_scale_y, new_scale_z);
        }
        transform_0.reset();
        transform_1.reset();
    }
    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): transform_0->get_rotation() == Salix::Vector3::Zero.
    TEST_CASE("correctly rotate the transform") {
        // ARRANGE
        auto transform_0 = std::make_unique<Salix::Transform>();
        auto transform_1 = std::make_unique<Salix::Transform>();
        auto transform_2 = std::make_unique<Salix::Transform>();
        CHECK(transform_0->get_rotation() == Salix::Vector3::Zero);
        CHECK(transform_1->get_rotation() == Salix::Vector3::Zero);
        CHECK(transform_2->get_rotation() == Salix::Vector3::Zero);

        SUBCASE("for 'Vector3'") {
            // ACT
            Salix::Vector3 new_delta = Salix::Vector3(0.0f, 36.0f, 1.0f);
            transform_0->rotate(new_delta);
            // ASSERT
            check_vector3_approximate(transform_0->get_rotation(), new_delta);

        }
        SUBCASE("for floats") {
            // ACT
            float delta_x = 135.0f;
            float delta_y = 0.0f;
            float delta_z = 0.0f;
            transform_1->rotate(delta_x, delta_y, delta_z);
            // ASSERT
            check_vector3_approximate(transform_1->get_rotation(), delta_x, delta_y, delta_z);

        }
        SUBCASE("for 'glm::vec3'") {
            // ACT
            glm::vec3 new_rotation_delta =glm::vec3(0.0f, 36.0f, 1.0f);
            transform_2->rotate(new_rotation_delta);
            // ASSERT
            check_vector3_approximate(transform_2->get_rotation(), Salix::Vector3::from_glm(new_rotation_delta));

        }
        transform_0.reset();
        transform_1.reset();
        transform_2.reset();
    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): parent_root->get_position() == Salix::Vector3::Zero.
    TEST_CASE("correctly convert world position to a local position") {
        // ARRANGE
        auto parent_root = std::make_unique<Salix::Transform>();
        auto child_0 = std::make_unique<Salix::Transform>();
        auto child_1 = std::make_unique<Salix::Transform>();

        CHECK(parent_root->get_position() == Salix::Vector3::Zero);
        CHECK(child_0->get_position() == Salix::Vector3::Zero);
        CHECK(child_1->get_position() == Salix::Vector3::Zero);

        parent_root->set_position( { 0.0f, 2.0f, 0.0f } );  // Parent moves up by 2.
        child_0->set_position( { 10.0f, 0.0f, 0.0f } );  // Child 0 moves right by 10.
        child_1->set_position( { -10.0f, 0.0f, 0.0f } ); // Child 1 moves left by 10.
        
        child_0->set_parent(parent_root.get());
        child_1->set_parent(parent_root.get());

        SUBCASE("the root-level parent will not be affected") {
            // ACT
            Salix::Vector3 parent_position = parent_root->world_to_local_position(
                parent_root->get_world_position());

            // ASSERT
            check_vector3_approximate(parent_position,  0.0f, 2.0f, 0.0f);
        }
        SUBCASE("child_0's new position will be {10.0f, -2.0f, 0.0f}") {
            // ACT
            Salix::Vector3 child_0_position = child_0->world_to_local_position(
                child_0->get_world_position());

            // ASSERT
            check_vector3_approximate(child_0_position, 10.0f, -2.0f, 0.0f);
        }
        SUBCASE("child_1's new position will be {-10.0f, -2.0f, 0.0f}") {
            // ACT
            Salix::Vector3 child_1_position = child_1->world_to_local_position(
                child_1->get_world_position());

            // ASSERT
            check_vector3_approximate(child_1_position, -10.0f, -2.0f, 0.0f);
        }
        SUBCASE("child_1's new position will be {-20.0f, 0.0f, 0.0f}") {
            // ACT: Make child_1 a child of child_0.
            child_1->release_from_parent();
            child_1->set_parent(child_0.get());

            Salix::Vector3 child_1_position = child_1->world_to_local_position(
                child_1->get_world_position());

            // ASSERT
            check_vector3_approximate(child_1_position, -20.0f, 0.0f, 0.0f);
        }


        parent_root.reset();
        child_0.reset();
        child_1.reset();
    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): parent_root->get_position() == Salix::Vector3::Zero.
    TEST_CASE("correctly convert a local position to world position") {
        // ARRANGE
        auto parent_root = std::make_unique<Salix::Transform>();
        auto child_0 = std::make_unique<Salix::Transform>();
        auto child_1 = std::make_unique<Salix::Transform>();

        CHECK(parent_root->get_position() == Salix::Vector3::Zero);
        CHECK(child_0->get_position() == Salix::Vector3::Zero);
        CHECK(child_1->get_position() == Salix::Vector3::Zero);
        // Move to new positions while all are at the root-level of the hierarchy.
        parent_root->set_position( { 0.0f, 2.0f, 0.0f } );  // Parent moves up by 2.
        child_0->set_position( { 10.0f, 0.0f, 0.0f } );  // Child 0 moves right by 10.
        child_1->set_position( { -10.0f, 0.0f, 0.0f } ); // Child 1 moves left by 10.
        
        child_0->set_parent(parent_root.get());
        child_1->set_parent(parent_root.get());

        SUBCASE("the root-level parent world position will be unaffected") {
            // ACT
            Salix::Vector3 parent_world_position = parent_root->local_to_world_position(
                parent_root->get_position());

            // ASSERT: parent world position will be {0.0f, 2.0f, 0.0f}.
            check_vector3_approximate(parent_world_position,  0.0f, 2.0f, 0.0f);
        }
        SUBCASE("child_0's world position will be {10.0f, 0.0f, 0.0f}") {
            // ACT
            Salix::Vector3 child_0_world_position = child_0->local_to_world_position(
                child_0->get_position());

            // ASSERT
            check_vector3_approximate(child_0_world_position, 10.0f, 0.0f, 0.0f);
        }
        SUBCASE("child_1's world position will be {-10.0f, 0.0f, 0.0f}") {
            // ACT
            Salix::Vector3 child_1_world_position = child_1->local_to_world_position(
                child_1->get_position());

            // ASSERT
            check_vector3_approximate(child_1_world_position, -10.0f, 0.0f, 0.0f);
        }
        SUBCASE("child_1's world position will be {-10.0f, 0.0f, 0.0f}") {
            // ACT: Make child_1 a child of child_0.
            child_1->release_from_parent();
            child_1->set_parent(child_0.get());

            Salix::Vector3 child_1_world_position = child_1->local_to_world_position(
                child_1->get_position());

            // ASSERT
            check_vector3_approximate(child_1_world_position, -10.0f, 0.0f, 0.0f);
        }
        parent_root.reset();
        child_0.reset();
        child_1.reset();
    }

    // QA-006 teaching: Direction vectors derive from Euler rotation/quaternion orientation, not position; preserve expected axis order/signs and orthogonality for tested rotations.
    // Observable (check_vector3_approximate): Salix::Vector3::from_glm(forward), -1.0f, 0.0f, 0.0f.
    TEST_CASE("correctly calculates direction vectors after rotation") {
        // ARRANGE
        Salix::Transform transform;

        SUBCASE("when rotated 90 degrees on the Y-axis") {
            transform.set_rotation(0.0f, 90.0f, 0.0f);

            // ACT
            glm::vec3 forward = transform.get_forward();
            glm::vec3 up = transform.get_up();
            glm::vec3 right = transform.get_right();
            

            // ASSERT
            // The default forward is (0,0,-1). Rotated 90 deg on Y, it becomes (-1,0,0).
            check_vector3_approximate(Salix::Vector3::from_glm(forward), -1.0f, 0.0f, 0.0f);
            
            // The up vector should be unchanged by a Y-axis rotation.
            check_vector3_approximate(Salix::Vector3::from_glm(up), 0.0f, 1.0f, 0.0f);

            // The default right is (1,0,0). Rotated 90 deg on Y, it becomes (0,0,-1).
            check_vector3_approximate(Salix::Vector3::from_glm(right), 0.0f, 0.0f, -1.0f);
        }

        SUBCASE("when pitched 90 degrees on the X-axis") {
            transform.set_rotation(90.0f, 0.0f, 0.0f);

            // ACT
            glm::vec3 forward = transform.get_forward();
            glm::vec3 up = transform.get_up();

            // ASSERT
            // The default forward (0,0,-1) pitched up 90 deg becomes (0,1,0).
            check_vector3_approximate(Salix::Vector3::from_glm(forward), 0.0f, 1.0f, 0.0f);

            // The default up (0,1,0) pitched forward 90 deg becomes (0,0,1).
            check_vector3_approximate(Salix::Vector3::from_glm(up), 0.0f, 0.0f, 1.0f);
        }
        SUBCASE("when rolled 90 degrees on the Z-axis") {
            transform.set_rotation(0.0f, 0.0f, 90.0f);

            // ACT
            glm::vec3 forward = transform.get_forward();
            glm::vec3 up = transform.get_up();
            glm::vec3 right = transform.get_right();

            // ASSERT
            // A roll should not change the forward/backward direction.
            check_vector3_approximate(Salix::Vector3::from_glm(forward), 0.0f, 0.0f, -1.0f);
            
            // The up vector (0,1,0) rolled 90 deg on Z points left (-1,0,0).
            check_vector3_approximate(Salix::Vector3::from_glm(up), -1.0f, 0.0f, 0.0f);

            // The right vector (1,0,0) rolled 90 deg on Z points up (0,1,0).
            check_vector3_approximate(Salix::Vector3::from_glm(right), 0.0f, 1.0f, 0.0f);
        }
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (check_vector3_approximate): new_local_pos, 0.0f, 0.0f, -85.0f.
    TEST_CASE("calculate_local_pos_if_child_of simulates reparenting correctly") {
    
        SUBCASE("when reparenting to a new parent") {
            // ARRANGE: An object to move, its original parent, and a new parent.
            Salix::Transform original_parent;
            original_parent.set_position(10.f, 0.f, 0.f);

            Salix::Transform object_to_move;
            object_to_move.set_parent(&original_parent);
            object_to_move.set_position(5.f, 0.f, 0.f); // World position is now (15, 0, 0)
            
            Salix::Transform new_parent;
            new_parent.set_position(100.f, 0.f, 0.f);
            new_parent.set_rotation(0.f, 90.f, 0.f); // Rotated 90 degrees

            // ACT: Ask the object what its new local position would be if it
            // were a child of the new_parent.
            Salix::Vector3 new_local_pos = object_to_move.calculate_local_pos_if_child_of(&new_parent);

            // ASSERT: Check against the mathematically correct result.
            // The calculation is complex due to the parent's rotation, but the result
            // is the local position needed to keep the object at world pos (15,0,0).
            check_vector3_approximate(new_local_pos, 0.0f, 0.0f, -85.0f);
        }

        SUBCASE("when becoming a root object (parent is nullptr)") {
            // ARRANGE: A simple parent-child relationship.
            Salix::Transform parent;
            parent.set_position(10.f, 0.f, 0.f);

            Salix::Transform child;
            child.set_parent(&parent);
            child.set_position(5.f, 0.f, 0.f); // World position is (15, 0, 0)

            // ACT: Ask the child what its new local position would be if it had no parent.
            Salix::Vector3 new_local_pos = child.calculate_local_pos_if_child_of(nullptr);

            // ASSERT: To maintain its world position, its new local position
            // must be equal to its current world position.
            check_vector3_approximate(new_local_pos, 15.0f, 0.0f, 0.0f);
        }
    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (check_vector3_approximate): final_local_point, original_local_point.
    TEST_CASE("point conversion functions are perfect inverses") {
        // ARRANGE: Create a transform with a complex world position and rotation.
        Salix::Transform transform;
        transform.set_position(100.f, -50.f, 200.f);
        transform.set_rotation(45.f, 30.f, 60.f);

        Salix::Vector3 original_local_point(10.f, 5.f, -2.f);

        // ACT: Convert the local point to world space...
        Salix::Vector3 world_point = transform.get_world_position_of_local_point(original_local_point);
        
        // ...and then immediately convert it back to local space.
        Salix::Vector3 final_local_point = transform.get_local_position_of_world_point(world_point);

        // ASSERT: The final local point must be identical to the original local point.
        check_vector3_approximate(final_local_point, original_local_point);
    }
    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (REQUIRE): root_transform->get_parent() == nullptr.
    TEST_CASE("set_world transform correctly modifies a root transform") {
        // ARRANGE
        auto root_transform = std::make_unique<Salix::Transform>();
        REQUIRE(root_transform->get_parent() == nullptr);

        // ACT
        root_transform->set_world_position({10.f, 20.f, 30.f});
        root_transform->set_world_rotation({45.f, 0.f, 0.f});
        root_transform->set_world_scale({2.f, 3.f, 4.f});

        // ASSERT: For a root transform, the local values should now
        // be identical to the world values we just set.
        check_vector3_approximate(root_transform->get_position(), 10.f, 20.f, 30.f);
        check_vector3_approximate(root_transform->get_rotation(), 45.f, 0.f, 0.f);
        check_vector3_approximate(root_transform->get_scale(), 2.f, 3.f, 4.f);

        root_transform.reset();
    }
    // QA-006 teaching: Cereal persists local TRS and Element base state; hierarchy links are runtime pointers reconstructed by Realm, not serialized raw addresses.
    // Observable (check_vector3_approximate): loaded_transform->get_position(), original_transform->get_position().
    TEST_CASE("can be serialized and deserialized correctly") {
        // ARRANGE
        auto original_transform = std::make_unique<Salix::Transform>();
        original_transform->set_position(10.f, 20.f, 30.f);
        original_transform->set_rotation(45.f, 0.f, 0.f);
        original_transform->set_scale(2.f, 3.f, 4.f);

        std::stringstream ss;

        // ACT (Serialization)
        { 
            cereal::JSONOutputArchive output_archive(ss);
            output_archive(*original_transform);
        }

        // ACT (Deserialization)
        auto loaded_transform = std::make_unique<Salix::Transform>();
        {
            cereal::JSONInputArchive input_archive(ss);
            input_archive(*loaded_transform);
        }

        // ASSERT
        check_vector3_approximate(loaded_transform->get_position(), original_transform->get_position());
        check_vector3_approximate(loaded_transform->get_rotation(), original_transform->get_rotation());
        check_vector3_approximate(loaded_transform->get_scale(), original_transform->get_scale());
        
        // CLEAN UP
        loaded_transform.reset();
        original_transform.reset();
    }
    
}

// Hierarchy translation and transform-space conversion regression contracts.
#include <glm/glm.hpp>
TEST_SUITE("Salix::ecs::TransformAdditional") {
    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK): t.get_position() == Salix::Vector3(3.f, -5.f, 8.f).
    TEST_CASE("transform Vector3 translation composes relative movement in every axis") {
        Salix::Transform t;
        t.set_position(5.f, -8.f, 2.f);
        t.translate(Salix::Vector3(-2.f, 3.f, 6.f));
        CHECK(t.get_position() == Salix::Vector3(3.f, -5.f, 8.f));
    }

    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): t.get_position() == Salix::Vector3(2.5f, -4.f, 1.25f).
    TEST_CASE("transform GLM translation overload matches world position without a parent") {
        Salix::Transform t;
        t.translate(glm::vec3(2.5f, -4.f, 1.25f));
        CHECK(t.get_position() == Salix::Vector3(2.5f, -4.f, 1.25f));
        CHECK(t.get_world_position() == Salix::Vector3(2.5f, -4.f, 1.25f));
    }

    // QA-006 teaching: Transform update currently ignores delta_time; no simulation step modifies stored local TRS.
    // Observable (CHECK): t.get_rotation() == Salix::Vector3(4.f, 8.f, 12.f).
    TEST_CASE("transform all rotation overloads update the same local Euler storage") {
        Salix::Transform t;
        t.set_rotation(2.f, 4.f, 8.f);
        t.rotate(Salix::Vector3(1.f, 3.f, -2.f));
        t.rotate(4.f, -1.f, 1.f);
        t.rotate(glm::vec3(-3.f, 2.f, 5.f));
        CHECK(t.get_rotation() == Salix::Vector3(4.f, 8.f, 12.f));
    }

    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): t.get_position() == Salix::Vector3(7.f, -3.f, 11.f).
    TEST_CASE("transform unparented world setters roundtrip position scale and rotation") {
        Salix::Transform t;
        t.set_world_position(Salix::Vector3(7.f, -3.f, 11.f));
        t.set_world_scale(Salix::Vector3(2.f, 3.f, 4.f));
        t.set_world_rotation(Salix::Vector3(0.f, 0.f, 0.f));
        CHECK(t.get_position() == Salix::Vector3(7.f, -3.f, 11.f));
        CHECK(t.get_scale() == Salix::Vector3(2.f, 3.f, 4.f));
        CHECK(t.get_world_position() == Salix::Vector3(7.f, -3.f, 11.f));
    }

    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): world == Salix::Vector3(12.f, 14.f, 38.f).
    TEST_CASE("transform root transformed local point accounts for translation and nonuniform scaling") {
        Salix::Transform t;
        t.set_position(10.f, 20.f, 30.f);
        t.set_scale(2.f, 3.f, 4.f);
        const auto world = t.get_world_position_of_local_point(Salix::Vector3(1.f, -2.f, 2.f));
        CHECK(world == Salix::Vector3(12.f, 14.f, 38.f));
        const auto original = t.get_local_position_of_world_point(world);
        CHECK(original.x == doctest::Approx(1.f));
        CHECK(original.y == doctest::Approx(-2.f));
        CHECK(original.z == doctest::Approx(2.f));
    }

    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK): child.local_to_world_position(Salix::Vector3(2.f, -5.f, 1.f)) == Salix::Vector3(12.f, 15.f, 31.f).
    TEST_CASE("transform parent space world conversion includes parent translation") {
        Salix::Transform parent, child;
        parent.set_position(10.f, 20.f, 30.f);
        child.set_parent(&parent);
        CHECK(child.local_to_world_position(Salix::Vector3(2.f, -5.f, 1.f)) == Salix::Vector3(12.f, 15.f, 31.f));
        CHECK(child.world_to_local_position(Salix::Vector3(12.f, 15.f, 31.f)) == Salix::Vector3(2.f, -5.f, 1.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): child.get_position() == Salix::Vector3(8.f, 2.f, -4.f).
    TEST_CASE("transform world position setter derives correct local position with translated parent") {
        Salix::Transform parent, child;
        parent.set_position(100.f, -20.f, 7.f);
        child.set_parent(&parent);
        child.set_world_position(Salix::Vector3(108.f, -18.f, 3.f));
        CHECK(child.get_position() == Salix::Vector3(8.f, 2.f, -4.f));
        CHECK(child.get_world_position() == Salix::Vector3(108.f, -18.f, 3.f));
    }

    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): leaf.get_world_position() == Salix::Vector3(12.f, 15.f, 18.f).
    TEST_CASE("transform three level translation hierarchy composes world position") {
        Salix::Transform root, middle, leaf;
        root.set_position(1.f, 2.f, 3.f);
        middle.set_parent(&root);
        leaf.set_parent(&middle);
        middle.set_position(4.f, 5.f, 6.f);
        leaf.set_position(7.f, 8.f, 9.f);
        CHECK(leaf.get_world_position() == Salix::Vector3(12.f, 15.f, 18.f));
        CHECK(leaf.is_child_of(&root));
        CHECK(leaf.is_child_of(&middle));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after.x == doctest::Approx(before.x).
    TEST_CASE("transform reparenting between translations preserves absolute location") {
        Salix::Transform first, second, child;
        first.set_position(3.f, 5.f, 7.f);
        second.set_position(-10.f, 9.f, 1.f);
        child.set_position(20.f, 30.f, 40.f);
        child.set_parent(&first);
        const auto before = child.get_world_position();
        child.set_parent(&second);
        const auto after = child.get_world_position();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
        CHECK(first.get_children().empty());
        REQUIRE(second.get_children().size() == 1);
        CHECK(second.get_children().front() == &child);
    }

    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): child.get_parent() == nullptr.
    TEST_CASE("transform releasing from translated parent preserves world translation and removes link") {
        Salix::Transform parent, child;
        parent.set_position(5.f, 10.f, 15.f);
        child.set_position(7.f, 8.f, 9.f);
        child.set_parent(&parent);
        child.set_position(1.f, 2.f, 3.f);
        const auto old_world = child.get_world_position();
        child.release_from_parent();
        CHECK(child.get_parent() == nullptr);
        CHECK(parent.get_children().empty());
        CHECK(child.get_world_position().x == doctest::Approx(old_world.x));
        CHECK(child.get_world_position().y == doctest::Approx(old_world.y));
        CHECK(child.get_world_position().z == doctest::Approx(old_world.z));
    }
}

// Root/child transform invariants and stale parent-link protection.
TEST_SUITE("Salix::ecs::TransformAdditional20261019") {
    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): transform.get_scale() == Salix::Vector3(2.f,3.f,4.f).
    TEST_CASE("transform extended nonuniform local scale remains independent from position and rotation") {
        Salix::Transform transform;
        transform.set_position(5.f,-7.f,3.f);
        transform.set_rotation(0.f,0.f,0.f);
        transform.set_scale(2.f,3.f,4.f);
        CHECK(transform.get_scale() == Salix::Vector3(2.f,3.f,4.f));
        CHECK(transform.get_position() == Salix::Vector3(5.f,-7.f,3.f));
    }

    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK): transform.get_position() == Salix::Vector3(0.f,0.f,0.f).
    TEST_CASE("transform extended translation of a root transform accumulates signed displacements") {
        Salix::Transform transform;
        transform.set_position(7.f,2.f,-1.f);
        transform.translate(-9.f,3.f,5.f);
        transform.translate(2.f,-5.f,-4.f);
        CHECK(transform.get_position() == Salix::Vector3(0.f,0.f,0.f));
    }

    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): model[3].x == doctest::Approx(world.x).
    TEST_CASE("transform extended root model-matrix translation agrees with world-position getter") {
        Salix::Transform transform;
        transform.set_position(-7.f,8.f,9.f);
        const glm::mat4 model=transform.get_model_matrix();
        const auto world=transform.get_world_position();
        CHECK(model[3].x == doctest::Approx(world.x));
        CHECK(model[3].y == doctest::Approx(world.y));
        CHECK(model[3].z == doctest::Approx(world.z));
    }

    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): transform.get_position() == Salix::Vector3(5.f,6.f,7.f).
    TEST_CASE("transform extended rotation increments change no position or scale") {
        Salix::Transform transform;
        transform.set_position(5.f,6.f,7.f);
        transform.set_scale(2.f,4.f,8.f);
        transform.rotate(15.f,-25.f,90.f);
        CHECK(transform.get_position() == Salix::Vector3(5.f,6.f,7.f));
        CHECK(transform.get_scale() == Salix::Vector3(2.f,4.f,8.f));
        CHECK(transform.get_rotation() == Salix::Vector3(15.f,-25.f,90.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): transform.local_to_world_position(point) == point.
    TEST_CASE("transform extended identity transform converts local coordinates to identical world coordinates") {
        Salix::Transform transform;
        const Salix::Vector3 point(-3.f,2.f,8.f);
        CHECK(transform.local_to_world_position(point) == point);
        CHECK(transform.world_to_local_position(point) == point);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_position() == Salix::Vector3(2.f,3.f,4.f).
    TEST_CASE("transform extended translating a parent updates a child's world position but not its local position") {
        Salix::Transform parent,child;
        child.set_parent(&parent);
        child.set_position(2.f,3.f,4.f);
        parent.translate(10.f,-5.f,1.f);
        CHECK(child.get_position() == Salix::Vector3(2.f,3.f,4.f));
        CHECK(child.get_world_position() == Salix::Vector3(12.f,-2.f,5.f));
    }

    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK_FALSE): grandparent.is_child_of(&child).
    TEST_CASE("transform extended nested hierarchy preserves identity of every parent edge") {
        Salix::Transform grandparent,parent,child;
        parent.set_parent(&grandparent);
        child.set_parent(&parent);
        CHECK(child.get_parent()==&parent);
        CHECK(parent.get_parent()==&grandparent);
        CHECK(child.is_child_of(&grandparent));
        CHECK_FALSE(grandparent.is_child_of(&child));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent.get_children().front()==&child.
    TEST_CASE("transform extended setting the same parent twice creates no duplicate child links") {
        Salix::Transform parent,child;
        child.set_parent(&parent);
        child.set_parent(&parent);
        REQUIRE(parent.get_children().size()==1);
        CHECK(parent.get_children().front()==&child);
        CHECK(child.get_parent()==&parent);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): a.get_children().empty().
    TEST_CASE("transform extended reparenting a child between roots removes its stale original link") {
        Salix::Transform a,b,child;
        child.set_parent(&a);
        REQUIRE(a.get_children().size()==1);
        child.set_parent(&b);
        CHECK(a.get_children().empty());
        REQUIRE(b.get_children().size()==1);
        CHECK(b.get_children().front()==&child);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_parent()==nullptr.
    TEST_CASE("transform extended released child preserves previous world position after translated parent") {
        Salix::Transform parent,child;
        parent.set_position(15.f,-7.f,3.f);
        child.set_parent(&parent);
        child.set_position(2.f,4.f,-1.f);
        const auto world=child.get_world_position();
        child.release_from_parent();
        CHECK(child.get_parent()==nullptr);
        CHECK(child.get_world_position().x == doctest::Approx(world.x));
        CHECK(child.get_world_position().y == doctest::Approx(world.y));
        CHECK(child.get_world_position().z == doctest::Approx(world.z));
    }
}


// Runtime-facing isolated contracts for the 847+ coverage batch.
TEST_SUITE("Salix::ecs::TransformBatch847") {
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): t.get_position()==Salix::Vector3(-7.f,8.f,9.f).
    TEST_CASE("transform root set world position writes the same local coordinates") {
        Salix::Transform t; t.set_world_position(Salix::Vector3(-7.f,8.f,9.f)); CHECK(t.get_position()==Salix::Vector3(-7.f,8.f,9.f)); CHECK(t.get_world_position()==Salix::Vector3(-7.f,8.f,9.f));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_position()==Salix::Vector3(4.f,7.f,-4.f).
    TEST_CASE("transform child world position setter compensates for translated parent") {
        Salix::Transform parent,child; child.set_parent(&parent); parent.set_position(10.f,-5.f,3.f); child.set_world_position(Salix::Vector3(14.f,2.f,-1.f)); CHECK(child.get_position()==Salix::Vector3(4.f,7.f,-4.f)); CHECK(child.get_world_position()==Salix::Vector3(14.f,2.f,-1.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): t.get_rotation()==Salix::Vector3(15.f,-30.f,45.f).
    TEST_CASE("transform root world rotation setter matches local Euler angles") {
        Salix::Transform t; t.set_world_rotation(Salix::Vector3(15.f,-30.f,45.f)); CHECK(t.get_rotation()==Salix::Vector3(15.f,-30.f,45.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): t.get_scale()==Salix::Vector3(2.f,3.f,4.f).
    TEST_CASE("transform root world scale setter matches local scale exactly") {
        Salix::Transform t; t.set_world_scale(Salix::Vector3(2.f,3.f,4.f)); CHECK(t.get_scale()==Salix::Vector3(2.f,3.f,4.f)); CHECK(t.get_world_scale().x==doctest::Approx(2.f)); CHECK(t.get_world_scale().y==doctest::Approx(3.f)); CHECK(t.get_world_scale().z==doctest::Approx(4.f));
    }

    // QA-006 teaching: Direction vectors derive from Euler rotation/quaternion orientation, not position; preserve expected axis order/signs and orthogonality for tested rotations.
    // Observable (CHECK): f.x==doctest::Approx(0.f).
    TEST_CASE("transform default directional basis is forward negative Z up positive Y right positive X") {
        Salix::Transform t; const auto f=t.get_forward(),u=t.get_up(),r=t.get_right(); CHECK(f.x==doctest::Approx(0.f)); CHECK(f.y==doctest::Approx(0.f)); CHECK(f.z==doctest::Approx(-1.f)); CHECK(u.y==doctest::Approx(1.f)); CHECK(r.x==doctest::Approx(1.f));
    }

    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK): t.get_position()==Salix::Vector3(-3.f,7.f,-3.f).
    TEST_CASE("transform glm translation overload accumulates with vector translation overload") {
        Salix::Transform t; t.translate(glm::vec3(1.f,2.f,3.f)); t.translate(Salix::Vector3(-4.f,5.f,-6.f)); CHECK(t.get_position()==Salix::Vector3(-3.f,7.f,-3.f));
    }

    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): t.get_rotation()==Salix::Vector3(5.f,-15.f,20.f).
    TEST_CASE("transform glm rotation overload accumulates with scalar rotation overload") {
        Salix::Transform t; t.rotate(glm::vec3(10.f,-20.f,30.f)); t.rotate(-5.f,5.f,-10.f); CHECK(t.get_rotation()==Salix::Vector3(5.f,-15.f,20.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): restored.x==doctest::Approx(local.x).
    TEST_CASE("transform local point and world point conversions invert each other under translation") {
        Salix::Transform t; t.set_position(10.f,-4.f,7.f); const Salix::Vector3 local(2.f,3.f,-5.f); const auto world=t.get_world_position_of_local_point(local); const auto restored=t.get_local_position_of_world_point(world); CHECK(restored.x==doctest::Approx(local.x)); CHECK(restored.y==doctest::Approx(local.y)); CHECK(restored.z==doctest::Approx(local.z));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): restored.x==doctest::Approx(local.x).
    TEST_CASE("transform translated parent local world conversion helpers are mutual inverses") {
        Salix::Transform parent,child; parent.set_position(-20.f,5.f,11.f); child.set_parent(&parent); const Salix::Vector3 local(3.f,-2.f,4.f); const auto world=child.local_to_world_position(local); const auto restored=child.world_to_local_position(world); CHECK(restored.x==doctest::Approx(local.x)); CHECK(restored.y==doctest::Approx(local.y)); CHECK(restored.z==doctest::Approx(local.z));
    }

    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): glm::length(glm::vec3(m[0]))==doctest::Approx(2.f).
    TEST_CASE("transform model matrix preserves nonuniform root scale on its basis columns") {
        Salix::Transform t; t.set_scale(2.f,3.f,4.f); const auto m=t.get_model_matrix(); CHECK(glm::length(glm::vec3(m[0]))==doctest::Approx(2.f)); CHECK(glm::length(glm::vec3(m[1]))==doctest::Approx(3.f)); CHECK(glm::length(glm::vec3(m[2]))==doctest::Approx(4.f));
    }
}

TEST_SUITE("Salix::ecs::TransformBatch2247") {
    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK): t.get_parent()==nullptr.
    TEST_CASE("batch2247 assigning transform as its own parent is rejected without mutation") {
        Salix::Transform t; t.set_position(1.f,2.f,3.f); t.set_parent(&t);
        CHECK(t.get_parent()==nullptr); CHECK(t.get_children().empty()); CHECK(t.get_position()==Salix::Vector3(1.f,2.f,3.f));
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent.get_parent()==nullptr.
    TEST_CASE("batch2247 circular parent assignment is rejected while original hierarchy remains intact") {
        Salix::Transform parent,child; child.set_parent(&parent); parent.set_parent(&child);
        CHECK(parent.get_parent()==nullptr); CHECK(child.get_parent()==&parent);
        REQUIRE(parent.get_children().size()==1); CHECK(parent.get_children().front()==&child);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): t.get_parent()==nullptr.
    TEST_CASE("batch2247 release from parent on root transform is a no-op") {
        Salix::Transform t; t.set_position(-3.f,4.f,5.f); t.set_rotation(10.f,20.f,30.f); t.set_scale(2.f,3.f,4.f);
        t.release_from_parent();
        CHECK(t.get_parent()==nullptr); CHECK(t.get_position()==Salix::Vector3(-3.f,4.f,5.f)); CHECK(t.get_scale()==Salix::Vector3(2.f,3.f,4.f));
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent.get_children().empty().
    TEST_CASE("batch2247 destroying a child removes its pointer from the surviving parent") {
        Salix::Transform parent;
        { auto child=std::make_unique<Salix::Transform>(); child->set_parent(&parent); REQUIRE(parent.get_children().size()==1); }
        CHECK(parent.get_children().empty());
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_parent()==nullptr.
    TEST_CASE("batch2247 destroying a parent safely orphans a surviving child") {
        Salix::Transform child;
        { auto parent=std::make_unique<Salix::Transform>(); child.set_parent(parent.get()); REQUIRE(child.get_parent()==parent.get()); }
        CHECK(child.get_parent()==nullptr);
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after.x==doctest::Approx(before.x).
    TEST_CASE("batch2247 reparenting preserves world position across translated parents") {
        Salix::Transform a,b,child; a.set_position(10.f,0.f,0.f); b.set_position(-5.f,4.f,0.f);
        child.set_parent(&a); child.set_position(2.f,3.f,1.f); const auto before=child.get_world_position();
        child.set_parent(&b); const auto after=child.get_world_position();
        CHECK(after.x==doctest::Approx(before.x)); CHECK(after.y==doctest::Approx(before.y)); CHECK(after.z==doctest::Approx(before.z));
    }
    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): t.get_position()==Salix::Vector3(9.f,-8.f,7.f).
    TEST_CASE("batch2247 root world position setter leaves rotation and scale unchanged") {
        Salix::Transform t; t.set_rotation(10.f,20.f,30.f); t.set_scale(2.f,3.f,4.f);
        t.set_world_position(Salix::Vector3(9.f,-8.f,7.f));
        CHECK(t.get_position()==Salix::Vector3(9.f,-8.f,7.f)); CHECK(t.get_rotation()==Salix::Vector3(10.f,20.f,30.f)); CHECK(t.get_scale()==Salix::Vector3(2.f,3.f,4.f));
    }
    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): t.get_position()==Salix::Vector3(4.f,5.f,6.f).
    TEST_CASE("batch2247 root world scale setter leaves position unchanged") {
        Salix::Transform t; t.set_position(4.f,5.f,6.f); t.set_world_scale(Salix::Vector3(7.f,8.f,9.f));
        CHECK(t.get_position()==Salix::Vector3(4.f,5.f,6.f)); CHECK(t.get_scale()==Salix::Vector3(7.f,8.f,9.f));
    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): restored.x==doctest::Approx(world.x).
    TEST_CASE("batch2247 translated parent world-to-local and local-to-world are inverse operations") {
        Salix::Transform parent,child; parent.set_position(20.f,-10.f,5.f); child.set_parent(&parent);
        const Salix::Vector3 world(23.f,-4.f,12.f); const auto local=child.world_to_local_position(world); const auto restored=child.local_to_world_position(local);
        CHECK(restored.x==doctest::Approx(world.x)); CHECK(restored.y==doctest::Approx(world.y)); CHECK(restored.z==doctest::Approx(world.z));
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent.get_children()[0]==&child.
    TEST_CASE("batch2247 repeated same-parent assignment never duplicates child storage") {
        Salix::Transform parent,child; child.set_parent(&parent); child.set_parent(&parent); child.set_parent(&parent);
        REQUIRE(parent.get_children().size()==1); CHECK(parent.get_children()[0]==&child); CHECK(child.is_child_of(&parent));
    }
}

TEST_SUITE("Salix::ecs::TransformBatch2847") {
    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK_FALSE): t.is_child_of(nullptr).
    TEST_CASE("batch2847 child-of null is always false") {
        Salix::Transform t;
        CHECK_FALSE(t.is_child_of(nullptr));
    }
    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK_FALSE): root.is_child_of(&child).
    TEST_CASE("batch2847 grandchild recognizes every ancestor in its chain") {
        Salix::Transform root,parent,child;
        parent.set_parent(&root); child.set_parent(&parent);
        CHECK(child.is_child_of(&parent));
        CHECK(child.is_child_of(&root));
        CHECK_FALSE(root.is_child_of(&child));
    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): local.x==doctest::Approx(7.f).
    TEST_CASE("batch2847 calculate local position against null returns current world translation") {
        Salix::Transform t; t.set_position(7.f,-3.f,11.f);
        const auto local=t.calculate_local_pos_if_child_of(nullptr);
        CHECK(local.x==doctest::Approx(7.f)); CHECK(local.y==doctest::Approx(-3.f)); CHECK(local.z==doctest::Approx(11.f));
    }
    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): local.x==doctest::Approx(3.f).
    TEST_CASE("batch2847 prospective translated parent produces compensating local position") {
        Salix::Transform parent,child;
        parent.set_position(10.f,20.f,30.f); child.set_position(13.f,26.f,39.f);
        const auto local=child.calculate_local_pos_if_child_of(&parent);
        CHECK(local.x==doctest::Approx(3.f)); CHECK(local.y==doctest::Approx(6.f)); CHECK(local.z==doctest::Approx(9.f));
    }
    // QA-006 teaching: Direction vectors derive from Euler rotation/quaternion orientation, not position; preserve expected axis order/signs and orthogonality for tested rotations.
    // Observable (CHECK): glm::length(t.get_forward())==doctest::Approx(1.f).
    TEST_CASE("batch2847 rotated direction basis remains unit length") {
        Salix::Transform t; t.set_rotation(33.f,-47.f,81.f);
        CHECK(glm::length(t.get_forward())==doctest::Approx(1.f));
        CHECK(glm::length(t.get_up())==doctest::Approx(1.f));
        CHECK(glm::length(t.get_right())==doctest::Approx(1.f));
    }
    // QA-006 teaching: Direction vectors derive from Euler rotation/quaternion orientation, not position; preserve expected axis order/signs and orthogonality for tested rotations.
    // Observable (CHECK): glm::dot(f,u)==doctest::Approx(0.f).epsilon(0.001).
    TEST_CASE("batch2847 direction basis remains mutually orthogonal after rotation") {
        Salix::Transform t; t.set_rotation(17.f,29.f,-43.f);
        const auto f=t.get_forward(),u=t.get_up(),r=t.get_right();
        CHECK(glm::dot(f,u)==doctest::Approx(0.f).epsilon(0.001));
        CHECK(glm::dot(f,r)==doctest::Approx(0.f).epsilon(0.001));
        CHECK(glm::dot(u,r)==doctest::Approx(0.f).epsilon(0.001));
    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): restored.x==doctest::Approx(local.x).epsilon(0.001).
    TEST_CASE("batch2847 root point conversion roundtrip survives translation rotation and scale") {
        Salix::Transform t; t.set_position(4.f,-5.f,6.f); t.set_rotation(10.f,20.f,30.f); t.set_scale(2.f,3.f,4.f);
        const Salix::Vector3 local(1.5f,-2.f,0.25f);
        const auto world=t.get_world_position_of_local_point(local);
        const auto restored=t.get_local_position_of_world_point(world);
        CHECK(restored.x==doctest::Approx(local.x).epsilon(0.001));
        CHECK(restored.y==doctest::Approx(local.y).epsilon(0.001));
        CHECK(restored.z==doctest::Approx(local.z).epsilon(0.001));
    }
    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): child.get_position().x==doctest::Approx(10.f).
    TEST_CASE("batch2847 translated parent world-position setter computes expected local offset") {
        Salix::Transform parent,child; parent.set_position(100.f,-50.f,25.f); child.set_parent(&parent);
        child.set_world_position(Salix::Vector3(110.f,-30.f,5.f));
        CHECK(child.get_position().x==doctest::Approx(10.f));
        CHECK(child.get_position().y==doctest::Approx(20.f));
        CHECK(child.get_position().z==doctest::Approx(-20.f));
    }
    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): m[3].x==doctest::Approx(-9.f).
    TEST_CASE("batch2847 root model matrix translation column matches configured position") {
        Salix::Transform t; t.set_position(-9.f,8.f,7.f); t.set_rotation(25.f,35.f,45.f); t.set_scale(2.f,2.f,2.f);
        const auto m=t.get_model_matrix();
        CHECK(m[3].x==doctest::Approx(-9.f)); CHECK(m[3].y==doctest::Approx(8.f)); CHECK(m[3].z==doctest::Approx(7.f));
    }
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): world.x==doctest::Approx(11.f).
    TEST_CASE("batch2847 child local-world helper uses parent transform rather than child local state") {
        Salix::Transform parent,child; parent.set_position(10.f,0.f,0.f); child.set_parent(&parent); child.set_position(99.f,99.f,99.f);
        const auto world=child.local_to_world_position(Salix::Vector3(1.f,2.f,3.f));
        CHECK(world.x==doctest::Approx(11.f)); CHECK(world.y==doctest::Approx(2.f)); CHECK(world.z==doctest::Approx(3.f));
    }
}


TEST_SUITE("Salix::ecs::TransformBatch3047") {
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): t.get_parent() == nullptr.
    TEST_CASE("batch3047 self parenting is rejected without changing hierarchy or local state") {
        Salix::Transform t;
        t.set_position(3.f, 4.f, 5.f);
        t.set_parent(&t);
        CHECK(t.get_parent() == nullptr);
        CHECK(t.get_children().empty());
        CHECK(t.get_position() == Salix::Vector3(3.f, 4.f, 5.f));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): root.get_parent() == nullptr.
    TEST_CASE("batch3047 circular parenting through a descendant is rejected") {
        Salix::Transform root, child, grandchild;
        child.set_parent(&root);
        grandchild.set_parent(&child);
        root.set_parent(&grandchild);
        CHECK(root.get_parent() == nullptr);
        CHECK(child.get_parent() == &root);
        CHECK(grandchild.get_parent() == &child);
        CHECK(root.get_children().size() == 1);
    }

    // QA-006 teaching: Default local position and rotation are zero, scale is unit, and parent/children are empty borrowed links; values live in the component Pimpl.
    // Observable (CHECK): root.get_parent() == nullptr.
    TEST_CASE("batch3047 releasing a root transform from parent is a complete no op") {
        Salix::Transform root;
        root.set_position(7.f, -8.f, 9.f);
        root.set_rotation(10.f, 20.f, 30.f);
        root.set_scale(2.f, 3.f, 4.f);
        root.release_from_parent();
        CHECK(root.get_parent() == nullptr);
        CHECK(root.get_position() == Salix::Vector3(7.f, -8.f, 9.f));
        CHECK(root.get_rotation() == Salix::Vector3(10.f, 20.f, 30.f));
        CHECK(root.get_scale() == Salix::Vector3(2.f, 3.f, 4.f));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_parent() == nullptr.
    TEST_CASE("batch3047 release from translated parent preserves child world position") {
        Salix::Transform parent, child;
        parent.set_position(50.f, -20.f, 5.f);
        child.set_parent(&parent);
        child.set_position(3.f, 4.f, 5.f);
        const auto before = child.get_world_position();
        child.release_from_parent();
        const auto after = child.get_world_position();
        CHECK(child.get_parent() == nullptr);
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): first.get_children().empty().
    TEST_CASE("batch3047 reparenting updates both old and new parent child collections") {
        Salix::Transform first, second, child;
        child.set_parent(&first);
        REQUIRE(first.get_children().size() == 1);
        child.set_parent(&second);
        CHECK(first.get_children().empty());
        REQUIRE(second.get_children().size() == 1);
        CHECK(second.get_children()[0] == &child);
        CHECK(child.get_parent() == &second);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent.get_children()[0] == second.get().
    TEST_CASE("batch3047 destroying one child removes only that child from a multi child parent") {
        Salix::Transform parent;
        auto first = std::make_unique<Salix::Transform>();
        auto second = std::make_unique<Salix::Transform>();
        first->set_parent(&parent);
        second->set_parent(&parent);
        REQUIRE(parent.get_children().size() == 2);
        first.reset();
        REQUIRE(parent.get_children().size() == 1);
        CHECK(parent.get_children()[0] == second.get());
        CHECK(second->get_parent() == &parent);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): first.get_parent() == nullptr.
    TEST_CASE("batch3047 destroying a parent orphans every surviving child") {
        Salix::Transform first, second, third;
        {
            auto parent = std::make_unique<Salix::Transform>();
            first.set_parent(parent.get());
            second.set_parent(parent.get());
            third.set_parent(parent.get());
            REQUIRE(parent->get_children().size() == 3);
        }
        CHECK(first.get_parent() == nullptr);
        CHECK(second.get_parent() == nullptr);
        CHECK(third.get_parent() == nullptr);
    }

    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): t.get_position().x == doctest::Approx(3.f).
    TEST_CASE("batch3047 translate overloads accumulate into one local position") {
        Salix::Transform t;
        t.translate(Salix::Vector3(1.f, 2.f, 3.f));
        t.translate(4.f, 5.f, 6.f);
        t.translate(glm::vec3(-2.f, 1.f, -4.f));
        CHECK(t.get_position().x == doctest::Approx(3.f));
        CHECK(t.get_position().y == doctest::Approx(8.f));
        CHECK(t.get_position().z == doctest::Approx(5.f));
    }

    // QA-006 teaching: Local TRS uses independently stored Vector3 fields (Euler degrees for rotation). Absolute setters replace values; translate/rotate compose relative changes without altering other fields.
    // Observable (CHECK): t.get_rotation().x == doctest::Approx(3.f).
    TEST_CASE("batch3047 rotate overloads accumulate into one local rotation") {
        Salix::Transform t;
        t.rotate(Salix::Vector3(1.f, 2.f, 3.f));
        t.rotate(4.f, 5.f, 6.f);
        t.rotate(glm::vec3(-2.f, 1.f, -4.f));
        CHECK(t.get_rotation().x == doctest::Approx(3.f));
        CHECK(t.get_rotation().y == doctest::Approx(8.f));
        CHECK(t.get_rotation().z == doctest::Approx(5.f));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): world.x == doctest::Approx(10.f).
    TEST_CASE("batch3047 nonuniform parent scale contributes componentwise to child world scale") {
        Salix::Transform parent, child;
        parent.set_scale(2.f, 3.f, 4.f);
        child.set_parent(&parent);
        child.set_scale(5.f, 6.f, 7.f);
        const auto world = child.get_world_scale();
        CHECK(world.x == doctest::Approx(10.f));
        CHECK(world.y == doctest::Approx(18.f));
        CHECK(world.z == doctest::Approx(28.f));
    }
}
TEST_SUITE("Salix::ecs::TransformBatch3447") {
    // QA-006 teaching: World getters derive TRS from composed ancestor/local model; world setters solve corresponding parent-relative state. Root world/local values agree; arbitrary singular/sheared transforms are outside these cases.
    // Observable (CHECK): after.x == doctest::Approx(before.x).
    TEST_CASE("batch3447 parenting under a translated parent preserves existing world position") {
        Salix::Transform parent, child;
        parent.set_position(25.f, -10.f, 5.f);
        child.set_position(3.f, 4.f, 5.f);
        const Salix::Vector3 before = child.get_world_position();
        child.set_parent(&parent);
        const Salix::Vector3 after = child.get_world_position();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
        REQUIRE(parent.get_children().size() == 1);
        CHECK(parent.get_children()[0] == &child);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after.x == doctest::Approx(before.x).
    TEST_CASE("batch3447 reparenting between translated parents preserves child world position") {
        Salix::Transform first, second, child;
        first.set_position(10.f, 0.f, 0.f);
        second.set_position(-20.f, 5.f, 0.f);
        child.set_position(4.f, 6.f, 8.f);
        child.set_parent(&first);
        const Salix::Vector3 before = child.get_world_position();
        child.set_parent(&second);
        const Salix::Vector3 after = child.get_world_position();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
        CHECK(first.get_children().empty());
        REQUIRE(second.get_children().size() == 1);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): parent.get_children()[0] == &child.
    TEST_CASE("batch3447 assigning the same parent twice never duplicates child membership") {
        Salix::Transform parent, child;
        child.set_parent(&parent);
        child.set_parent(&parent);
        REQUIRE(parent.get_children().size() == 1);
        CHECK(parent.get_children()[0] == &child);
        CHECK(child.get_parent() == &parent);
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): root.get_position() == Salix::Vector3(-7.f, 11.f, 13.f).
    TEST_CASE("batch3447 root world position setter writes the identical local position") {
        Salix::Transform root;
        root.set_world_position(Salix::Vector3(-7.f, 11.f, 13.f));
        CHECK(root.get_position() == Salix::Vector3(-7.f, 11.f, 13.f));
        CHECK(root.get_world_position() == Salix::Vector3(-7.f, 11.f, 13.f));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_position().x == doctest::Approx(5.f).
    TEST_CASE("batch3447 child world position setter compensates for translated parent") {
        Salix::Transform parent, child;
        parent.set_position(10.f, 20.f, 30.f);
        child.set_parent(&parent);
        child.set_world_position(Salix::Vector3(15.f, 27.f, 39.f));
        CHECK(child.get_position().x == doctest::Approx(5.f));
        CHECK(child.get_position().y == doctest::Approx(7.f));
        CHECK(child.get_position().z == doctest::Approx(9.f));
        CHECK(child.get_world_position().x == doctest::Approx(15.f));
        CHECK(child.get_world_position().y == doctest::Approx(27.f));
        CHECK(child.get_world_position().z == doctest::Approx(39.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): root.get_rotation() == Salix::Vector3(12.f, -23.f, 34.f).
    TEST_CASE("batch3447 root world rotation setter mirrors local rotation storage") {
        Salix::Transform root;
        root.set_world_rotation(Salix::Vector3(12.f, -23.f, 34.f));
        CHECK(root.get_rotation() == Salix::Vector3(12.f, -23.f, 34.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): root.get_scale() == Salix::Vector3(2.f, 3.f, 4.f).
    TEST_CASE("batch3447 root world scale setter mirrors local nonuniform scale") {
        Salix::Transform root;
        root.set_world_scale(Salix::Vector3(2.f, 3.f, 4.f));
        CHECK(root.get_scale() == Salix::Vector3(2.f, 3.f, 4.f));
        const auto world = root.get_world_scale();
        CHECK(world.x == doctest::Approx(2.f));
        CHECK(world.y == doctest::Approx(3.f));
        CHECK(world.z == doctest::Approx(4.f));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): restored.x == doctest::Approx(local.x).
    TEST_CASE("batch3447 translated parent local world conversion roundtrips an arbitrary point") {
        Salix::Transform parent, child;
        parent.set_position(100.f, -50.f, 25.f);
        child.set_parent(&parent);
        const Salix::Vector3 local(-7.f, 3.f, 11.f);
        const Salix::Vector3 world = child.local_to_world_position(local);
        const Salix::Vector3 restored = child.world_to_local_position(world);
        CHECK(restored.x == doctest::Approx(local.x));
        CHECK(restored.y == doctest::Approx(local.y));
        CHECK(restored.z == doctest::Approx(local.z));
    }

    // QA-006 teaching: Point conversion multiplies by model matrix or inverse using homogeneous w=1. Parent-relative coordinates and world position differ, and valid invertible matrices should roundtrip points.
    // Observable (CHECK): root.local_to_world_position(point) == point.
    TEST_CASE("batch3447 root local and world position conversion helpers are identity transforms") {
        Salix::Transform root;
        const Salix::Vector3 point(8.f, -9.f, 10.f);
        CHECK(root.local_to_world_position(point) == point);
        CHECK(root.world_to_local_position(point) == point);
    }

    // QA-006 teaching: Transform update currently ignores delta_time; no simulation step modifies stored local TRS.
    // Observable (CHECK): transform.get_position() == Salix::Vector3(1.f, 2.f, 3.f).
    TEST_CASE("batch3447 update leaves configured transform state unchanged") {
        Salix::Transform transform;
        transform.set_position(1.f, 2.f, 3.f);
        transform.set_rotation(4.f, 5.f, 6.f);
        transform.set_scale(7.f, 8.f, 9.f);
        transform.update(123.456f);
        CHECK(transform.get_position() == Salix::Vector3(1.f, 2.f, 3.f));
        CHECK(transform.get_rotation() == Salix::Vector3(4.f, 5.f, 6.f));
        CHECK(transform.get_scale() == Salix::Vector3(7.f, 8.f, 9.f));
    }
}
TEST_SUITE("Salix::ecs::TransformBatch3847") {
    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after.x == doctest::Approx(before.x).
    TEST_CASE("batch3847 direct orphaning preserves translated world position") {
        Salix::Transform parent, child;
        parent.set_position(10.f, -20.f, 30.f);
        child.set_position(1.f, 2.f, 3.f);
        child.set_parent(&parent);
        const auto before = child.get_world_position();
        child.set_parent(nullptr);
        const auto after = child.get_world_position();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
        CHECK(child.get_parent() == nullptr);
        CHECK(parent.get_children().empty());
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after.x == doctest::Approx(before.x).
    TEST_CASE("batch3847 direct orphaning preserves nonuniform world scale") {
        Salix::Transform parent, child;
        parent.set_scale(2.f, 3.f, 4.f);
        child.set_scale(5.f, 6.f, 7.f);
        child.set_parent(&parent);
        const auto before = child.get_world_scale();
        child.set_parent(nullptr);
        const auto after = child.get_world_scale();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after_forward.x == doctest::Approx(before_forward.x).epsilon(0.0001).
    TEST_CASE("batch3847 direct orphaning preserves world orientation under rotated parent") {
        Salix::Transform parent, child;
        parent.set_rotation(0.f, 70.f, 0.f);
        child.set_rotation(15.f, 10.f, -20.f);
        child.set_parent(&parent);
        const glm::quat before_q = glm::quat(glm::radians(child.get_world_rotation().to_glm()));
        const glm::vec3 before_forward = before_q * glm::vec3(0.f, 0.f, -1.f);
        child.set_parent(nullptr);
        const glm::quat after_q = glm::quat(glm::radians(child.get_world_rotation().to_glm()));
        const glm::vec3 after_forward = after_q * glm::vec3(0.f, 0.f, -1.f);
        CHECK(after_forward.x == doctest::Approx(before_forward.x).epsilon(0.0001));
        CHECK(after_forward.y == doctest::Approx(before_forward.y).epsilon(0.0001));
        CHECK(after_forward.z == doctest::Approx(before_forward.z).epsilon(0.0001));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): position_after.x == doctest::Approx(position_before.x).epsilon(0.0001).
    TEST_CASE("batch3847 direct orphaning preserves combined position rotation and scale") {
        Salix::Transform parent, child;
        parent.set_position(17.f, -9.f, 4.f);
        parent.set_rotation(10.f, 25.f, -15.f);
        parent.set_scale(1.5f, 1.5f, 1.5f);
        child.set_position(-3.f, 5.f, 8.f);
        child.set_rotation(-12.f, 6.f, 30.f);
        child.set_scale(2.f, 2.f, 2.f);
        child.set_parent(&parent);
        const auto position_before = child.get_world_position();
        const auto scale_before = child.get_world_scale();
        const glm::quat rotation_before = glm::quat(glm::radians(child.get_world_rotation().to_glm()));
        const glm::vec3 up_before = rotation_before * glm::vec3(0.f, 1.f, 0.f);
        child.set_parent(nullptr);
        const auto position_after = child.get_world_position();
        const auto scale_after = child.get_world_scale();
        const glm::quat rotation_after = glm::quat(glm::radians(child.get_world_rotation().to_glm()));
        const glm::vec3 up_after = rotation_after * glm::vec3(0.f, 1.f, 0.f);
        CHECK(position_after.x == doctest::Approx(position_before.x).epsilon(0.0001));
        CHECK(position_after.y == doctest::Approx(position_before.y).epsilon(0.0001));
        CHECK(position_after.z == doctest::Approx(position_before.z).epsilon(0.0001));
        CHECK(scale_after.x == doctest::Approx(scale_before.x).epsilon(0.0001));
        CHECK(scale_after.y == doctest::Approx(scale_before.y).epsilon(0.0001));
        CHECK(scale_after.z == doctest::Approx(scale_before.z).epsilon(0.0001));
        CHECK(up_after.x == doctest::Approx(up_before.x).epsilon(0.0001));
        CHECK(up_after.y == doctest::Approx(up_before.y).epsilon(0.0001));
        CHECK(up_after.z == doctest::Approx(up_before.z).epsilon(0.0001));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): child.get_parent() == nullptr.
    TEST_CASE("batch3847 destroying translated parent preserves surviving child world position") {
        Salix::Transform child;
        Salix::Vector3 before;
        {
            auto parent = std::make_unique<Salix::Transform>();
            parent->set_position(40.f, 50.f, -60.f);
            child.set_position(2.f, 4.f, 6.f);
            child.set_parent(parent.get());
            before = child.get_world_position();
        }
        CHECK(child.get_parent() == nullptr);
        const auto after = child.get_world_position();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after.x == doctest::Approx(before.x).
    TEST_CASE("batch3847 destroying scaled parent preserves surviving child world scale") {
        Salix::Transform child;
        Salix::Vector3 before;
        {
            auto parent = std::make_unique<Salix::Transform>();
            parent->set_scale(3.f, 4.f, 5.f);
            child.set_scale(2.f, 2.f, 2.f);
            child.set_parent(parent.get());
            before = child.get_world_scale();
        }
        const auto after = child.get_world_scale();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after.x == doctest::Approx(before.x).
    TEST_CASE("batch3847 orphaning from a three level hierarchy preserves absolute position") {
        Salix::Transform grandparent, parent, child;
        grandparent.set_position(100.f, 0.f, 0.f);
        parent.set_position(0.f, 20.f, 0.f);
        child.set_position(0.f, 0.f, 3.f);
        parent.set_parent(&grandparent);
        child.set_parent(&parent);
        const auto before = child.get_world_position();
        child.set_parent(nullptr);
        const auto after = child.get_world_position();
        CHECK(after.x == doctest::Approx(before.x));
        CHECK(after.y == doctest::Approx(before.y));
        CHECK(after.z == doctest::Approx(before.z));
        CHECK(parent.get_children().empty());
        CHECK(grandparent.get_children().size() == 1);
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): root.get_position() == Salix::Vector3(-8.f, 9.f, 10.f).
    TEST_CASE("batch3847 orphaning an already root transform is idempotent") {
        Salix::Transform root;
        root.set_position(-8.f, 9.f, 10.f);
        root.set_rotation(11.f, 12.f, 13.f);
        root.set_scale(2.f, 3.f, 4.f);
        root.set_parent(nullptr);
        root.set_parent(nullptr);
        CHECK(root.get_position() == Salix::Vector3(-8.f, 9.f, 10.f));
        CHECK(root.get_rotation() == Salix::Vector3(11.f, 12.f, 13.f));
        CHECK(root.get_scale() == Salix::Vector3(2.f, 3.f, 4.f));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): after_reparent.x == doctest::Approx(before.x).
    TEST_CASE("batch3847 reparent then orphan preserves the same world position across both operations") {
        Salix::Transform first, second, child;
        first.set_position(25.f, 0.f, 0.f);
        second.set_position(-40.f, 10.f, 5.f);
        child.set_position(7.f, 8.f, 9.f);
        child.set_parent(&first);
        const auto before = child.get_world_position();
        child.set_parent(&second);
        const auto after_reparent = child.get_world_position();
        child.set_parent(nullptr);
        const auto after_orphan = child.get_world_position();
        CHECK(after_reparent.x == doctest::Approx(before.x));
        CHECK(after_reparent.y == doctest::Approx(before.y));
        CHECK(after_reparent.z == doctest::Approx(before.z));
        CHECK(after_orphan.x == doctest::Approx(before.x));
        CHECK(after_orphan.y == doctest::Approx(before.y));
        CHECK(after_orphan.z == doctest::Approx(before.z));
    }

    // QA-006 teaching: Reparent captures old world model, changes both non-owning hierarchy lists, rejects self/ancestor cycles, and derives new local TRS from inverse parent model. Detachment/destruction preserves world state for the valid tested transforms.
    // Observable (CHECK): direct_child.get_world_position().x == doctest::Approx(released_child.get_world_position().x).
    TEST_CASE("batch3847 release_from_parent and direct orphaning agree on translated hierarchy result") {
        Salix::Transform parent_a, parent_b, direct_child, released_child;
        parent_a.set_position(12.f, -4.f, 9.f);
        parent_b.set_position(12.f, -4.f, 9.f);
        direct_child.set_position(3.f, 2.f, 1.f);
        released_child.set_position(3.f, 2.f, 1.f);
        direct_child.set_parent(&parent_a);
        released_child.set_parent(&parent_b);
        direct_child.set_parent(nullptr);
        released_child.release_from_parent();
        CHECK(direct_child.get_world_position().x == doctest::Approx(released_child.get_world_position().x));
        CHECK(direct_child.get_world_position().y == doctest::Approx(released_child.get_world_position().y));
        CHECK(direct_child.get_world_position().z == doctest::Approx(released_child.get_world_position().z));
    }
}

