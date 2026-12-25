// QA-006 suite contract: Entity owns unique_ptr<Element> components (initial mandatory Transform and BoxCollider), caches borrowed component pointers, and maintains non-owning parent/child links. Reparenting delegates to Transform and rejects cycles. Purge flags an entity; Realm maintenance destroys it. Render checks entity/component visibility; update and render skip purged objects. Snapshots are non-owning. Cereal restores persistent identity and component ownership; hierarchy/visibility extensions are Realm responsibilities.
// =================================================================================
// Filename:    src/Tests/SalixEngine/ecs/Entity.test.cpp
// Description: Contains unit tests for the Entity class.
// ================================================================================= 

#include <doctest.h>
#include <Salix/core/InitContext.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/BoxCollider.h>
#include <Salix/core/SimpleGuid.h>
#include <Salix/ecs/Sprite2D.h>
#include <cereal/archives/json.hpp>
#include <Salix/rendering/IRenderer.h>
#include <Salix/assets/AssetManager.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <sstream>
#include <memory>


class MockRenderableElement : public Salix::RenderableElement {
public:
    int render_call_count = 0;
    void render(Salix::IRenderer* renderer) override { (void)renderer; render_call_count++; }
    void on_load(const Salix::InitContext& context) override { (void)context; }
    const char* get_class_name() const override { return "MockRenderableElement"; }
};

TEST_SUITE("Salix::ecs::Entity") {
    
    // QA-006 teaching: Construction establishes valid generated GUID, visibility and mandatory owned Transform/BoxCollider; their cached pointers refer to those owned objects.
    // Observable (CHECK): entity->is_visible() == true.
    TEST_CASE("default constructor creates a valid entity with default components") {
        // ARRANGE: Reset the GUID counter for a predictable ID.
        Salix::SimpleGuid::reset_counter_for_testing();
        std::unique_ptr<Salix::Entity> entity;
        
        // ACT: Create a new, default entity.
        entity = std::make_unique<Salix::Entity>();

        // ASSERT: Check that the entity is in the correct initial state.
        CHECK(entity->get_name().empty()); // Default name should be empty 
        CHECK(entity->is_visible() == true); // Should be visible by default 
        CHECK(entity->is_purged() == false); // Should not be purged initially 
        CHECK(entity->get_id().is_valid()); // Should have a valid ID 

        // ASSERT: Check for the existence of mandatory components.
        // The constructor automatically adds a Transform and a BoxCollider. 
        CHECK(entity->get_transform() != nullptr);
        CHECK(entity->has_element<Salix::Transform>() == true);
        CHECK(entity->has_element<Salix::BoxCollider>() == true);
        
        // ASSERT: Check that the component count is correct.
        CHECK(entity->get_all_elements().size() == 2);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): transform != nullptr.
    TEST_CASE("adding and retrieving elements") {
        Salix::Entity entity;

        // The constructor adds Transform and BoxCollider, let's retrieve them
        Salix::Transform* transform = entity.get_element<Salix::Transform>();
        Salix::BoxCollider* collider = entity.get_element<Salix::BoxCollider>();

        // ASSERT: Check that we can retrieve existing components
        CHECK(transform != nullptr);
        CHECK(collider != nullptr);

        // ASSERT: Check that getting a non-existent component returns nullptr
        // This covers the failure path of get_element()
        Salix::Sprite2D* sprite = entity.get_element<Salix::Sprite2D>();
        CHECK(sprite == nullptr);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): parent_entity.is_root() == true.
    TEST_CASE("parent-child relationships") {
        Salix::Entity parent_entity;
        Salix::Entity child_entity;

        SUBCASE("an entity is a root by default") {
            CHECK(parent_entity.is_root() == true);
            CHECK(parent_entity.get_parent() == nullptr);
        }

        SUBCASE("setting and getting parent") {
            // ACT
            child_entity.set_parent(&parent_entity);

            // ASSERT
            CHECK(child_entity.get_parent() == &parent_entity);
            CHECK(child_entity.is_root() == false);
            CHECK(parent_entity.get_children().size() == 1);
            CHECK(parent_entity.get_children()[0] == &child_entity);
            CHECK(child_entity.is_child_of(&parent_entity) == true);
        }

        SUBCASE("releasing from parent") {
            // ARRANGE
            child_entity.set_parent(&parent_entity);
            // Pre-condition check
            REQUIRE(child_entity.get_parent() == &parent_entity);

            // ACT
            child_entity.release_from_parent();

            // ASSERT
            CHECK(child_entity.get_parent() == nullptr);
            CHECK(child_entity.is_root() == true);
            CHECK(parent_entity.get_children().empty() == true);
        }
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): child_entity.get_parent() == nullptr.
    TEST_CASE("destructor correctly orphans children") {
        Salix::Entity child_entity;
        
        // This block creates a new scope.
        {
            // The parent entity is owned by a unique_ptr.
            auto parent_entity = std::make_unique<Salix::Entity>();
            child_entity.set_parent(parent_entity.get());

            // Pre-condition check: ensure the relationship is set up.
            REQUIRE(child_entity.get_parent() == parent_entity.get());
        
        } // <-- parent_entity's destructor is called here as it goes out of scope.

        // ASSERT: The child should now be an orphan with no parent.
        // This covers the child-orphaning logic in the Entity destructor.
        CHECK(child_entity.get_parent() == nullptr);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.is_purged() == true.
    TEST_CASE("purge correctly marks an entity for removal") {
        // ARRANGE
        Salix::Entity entity;

        // ACT
        entity.purge();

        // ASSERT
        CHECK(entity.is_purged() == true);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_name("MyCollider") == collider.
    TEST_CASE("retrieving elements by name, type, and ID") {
        // ARRANGE
        Salix::Entity entity;
        Salix::Transform* transform = entity.get_element<Salix::Transform>();
        Salix::BoxCollider* collider = entity.get_element<Salix::BoxCollider>();
        
        // Give one of the elements a unique name
        collider->set_name("MyCollider");

        // ACT & ASSERT
        // by name
        CHECK(entity.get_element_by_name("MyCollider") == collider);
        CHECK(entity.get_element_by_name("NonExistentName") == nullptr);

        // by type name (string)
        CHECK(entity.get_element_by_type_name("Transform") == transform);
        CHECK(entity.get_element_by_type_name("Sprite2D") == nullptr);

        // by ID
        CHECK(entity.get_element_by_id(transform->get_id()) == transform);
        CHECK(entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): entity.has_element<Salix::Sprite2D>() == true.
    TEST_CASE("advanced element management and lifecycle") {
        Salix::Entity entity;

        SUBCASE("adding a renderable element") {
            // This test covers the `if (renderable)` branch inside add_element_internal
            // and the get_elements_by_type_name method.
            
            // ACT
            entity.add_element<Salix::Sprite2D>();

            // ASSERT
            CHECK(entity.has_element<Salix::Sprite2D>() == true);
            
            // get_elements_by_type_name should now find one Sprite2D
            std::vector<Salix::Element*> sprites = entity.get_elements_by_type_name("Sprite2D");
            CHECK(sprites.size() == 1);

            // Check for a type that doesn't exist to cover the empty return path
            std::vector<Salix::Element*> cameras = entity.get_elements_by_type_name("Camera");
            CHECK(cameras.empty() == true);
        }

         SUBCASE("purging a parent orphans its immediate children") {
            // ARRANGE
            Salix::Entity parent;
            Salix::Entity child;
            child.set_parent(&parent);
            REQUIRE(child.get_parent() == &parent);

            // ACT
            parent.purge();

            // ASSERT
            CHECK(parent.is_purged() == true);
            
            // The child should now be a root object with no parent.
            CHECK(child.get_parent() == nullptr);
            
            // Crucially, the child itself should NOT be flagged for purging.
            CHECK(child.is_purged() == false);
        }

        SUBCASE("adding an element via raw pointer") {
            // This test covers the add_element(Element*) overload.
            
            // ACT
            // Note: Using 'new' here is okay because the Entity takes ownership.
            entity.add_element(new Salix::Sprite2D());

            // ASSERT
            CHECK(entity.has_element<Salix::Sprite2D>() == true);
        }
        
        SUBCASE("setting name and visibility") {
            // This covers the simple setters and getters.

            // ACT
            entity.set_name("Player");
            entity.set_visible(false);

            // ASSERT
            CHECK(entity.get_name() == "Player");
            CHECK(entity.is_visible() == false);
        }
    }

     // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
     // Observable (CHECK): parent.is_purged() == true.
     TEST_CASE("simple_purge only flags the entity itself for removal") {
        // ARRANGE
        Salix::Entity parent;
        Salix::Entity child;
        child.set_parent(&parent);
        REQUIRE(child.get_parent() == &parent);

        // ACT
        parent.simple_purge();

        // ASSERT
        // The parent should be flagged for purging.
        CHECK(parent.is_purged() == true);

        // The child should NOT be flagged for purging.
        CHECK(child.is_purged() == false);
        
        // Crucially, the child should still be attached to its parent.
        // The relationship is only broken later when the Scene's maintain() method
        // destroys the parent and the parent's destructor runs.
        CHECK(child.get_parent() == &parent);
    }
    
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): entity.get_parent() == nullptr.
    TEST_CASE("hierarchy safety checks and edge cases") {
        SUBCASE("cannot set an entity as its own parent") {
            Salix::Entity entity;
            entity.set_parent(&entity);
            CHECK(entity.get_parent() == nullptr);
        }

        SUBCASE("cannot create a circular dependency") {
            Salix::Entity grandparent;
            Salix::Entity parent;
            Salix::Entity child;

            parent.set_parent(&grandparent);
            child.set_parent(&parent);

            // ACT: Try to set the grandparent's parent to the child
            grandparent.set_parent(&child);

            // ASSERT: The operation should have failed.
            CHECK(grandparent.get_parent() == nullptr);
        }

        SUBCASE("is_child_of works for grandchildren") {
            Salix::Entity grandparent;
            Salix::Entity parent;
            Salix::Entity child;
            parent.set_parent(&grandparent);
            child.set_parent(&parent);

            CHECK(child.is_child_of(&grandparent) == true);
        }

        SUBCASE("const get_element returns nullptr for non-existent types") {
            // This test is specifically to cover the return path on the CONST overload
            const Salix::Entity entity; // Create a const entity
            // Calling get_element on a const object will call the const overload
            const Salix::Sprite2D* sprite = entity.get_element<Salix::Sprite2D>();
            CHECK(sprite == nullptr);
        }
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): entity.has_element<Salix::Sprite2D>() == true.
    TEST_CASE("lifecycle methods and overloads") {
        Salix::Entity entity;

        // ACT: Call the lifecycle methods. Since they are simple loops,
        // we just need to call them to get coverage.
        entity.update(0.016f);
        entity.render(nullptr); // Pass nullptr as we don't need a real renderer

        // ACT: Test the unique_ptr overload for add_element
        auto sprite_ptr = std::make_unique<Salix::Sprite2D>();
        // Get the raw pointer before we move ownership away
        Salix::Sprite2D* raw_sprite_ptr = sprite_ptr.get(); 
        
        entity.add_element(std::move(sprite_ptr));

        // ASSERT
        CHECK(entity.has_element<Salix::Sprite2D>() == true);
        CHECK(entity.get_element<Salix::Sprite2D>() == raw_sprite_ptr);
        CHECK(sprite_ptr == nullptr); // Check that ownership was correctly moved
    }

    // QA-006 teaching: Construction establishes valid generated GUID, visibility and mandatory owned Transform/BoxCollider; their cached pointers refer to those owned objects.
    // Observable (CHECK): renderable->render_call_count == 1.
    TEST_CASE("final edge cases and helper methods") {
    
        SUBCASE("render calls render on renderable elements") {
            // ARRANGE
            Salix::Entity entity;
            MockRenderableElement* renderable = entity.add_element<MockRenderableElement>();
            
            // ACT
            entity.render(nullptr); // Pass a nullptr, the mock doesn't use it.

            // ASSERT
            CHECK(renderable->render_call_count == 1);
        }

        SUBCASE("get_element_by_id returns nullptr for non-existent ID") {
            Salix::Entity entity;
            Salix::SimpleGuid non_existent_id = Salix::SimpleGuid::generate();

            CHECK(entity.get_element_by_id(non_existent_id) == nullptr);
        }

        SUBCASE("add_element handles nullptr gracefully") {
            Salix::Entity entity;
            size_t initial_count = entity.get_all_elements().size();

            // Test the raw pointer overload
            entity.add_element(static_cast<Salix::Element*>(nullptr));
            CHECK(entity.get_all_elements().size() == initial_count);

            // Test the unique_ptr overload
            entity.add_element(std::unique_ptr<Salix::Sprite2D>(nullptr));
            CHECK(entity.get_all_elements().size() == initial_count);
        }

        SUBCASE("report_ids runs without crashing") {
            // This test's main purpose is to get coverage and ensure no crashes.
            Salix::Entity parent;
            Salix::Entity child;
            child.set_parent(&parent);
            
            // ACT: Just call the function. A passing test means it didn't crash.
            parent.report_ids();
            child.report_ids();
        }

        SUBCASE("set_id updates the entity's ID") {
            Salix::Entity entity;
            Salix::SimpleGuid original_id = entity.get_id();
            Salix::SimpleGuid new_id = Salix::SimpleGuid::generate();

            // ACT
            entity.set_id(new_id);

            // ASSERT
            CHECK(entity.get_id() == new_id);
            CHECK(entity.get_id() != original_id);
        }
    }

    // QA-006 teaching: Cereal reconstructs Entity persistent name/ID and owned Element values; on_load prepares cached component pointers/owners. Runtime graph pointers are not copied directly from the archive.
    // Observable (CHECK): loaded_entity->get_name() == original_entity->get_name().
    TEST_CASE("can be serialized and deserialized with Cereal") {
        // ARRANGE 1: Create a valid InitContext with a working AssetManager.
        Salix::InitContext mock_context;
        MockIRenderer mock_renderer;
        Salix::AssetManager asset_manager;
        asset_manager.initialize(&mock_renderer);
        mock_context.asset_manager = &asset_manager; // Put the valid manager into the context

        // ARRANGE 2: Create the original entity to be serialized.
        auto original_entity = std::make_unique<Salix::Entity>();
        original_entity->set_name("Player");
        original_entity->get_transform()->set_position(10.f, 20.f, 30.f);
        
        auto* original_sprite = original_entity->add_element<Salix::Sprite2D>();
        // Use a real path that exists for the mock to "load"
        original_sprite->set_texture_path("assets/textures/test.png"); 

        std::stringstream ss;

        // ACT 1: Serialize the entity.
        {
            cereal::JSONOutputArchive output_archive(ss);
            output_archive(original_entity);
        }

        // ACT 2: Deserialize into a new entity.
        std::unique_ptr<Salix::Entity> loaded_entity;
        {
            cereal::JSONInputArchive input_archive(ss);
            input_archive(loaded_entity);
        }

        // ACT 3: Call on_load with the fully initialized context.
        loaded_entity->on_load(mock_context);

        // ASSERT: Check that the loaded entity matches the original.
        CHECK(loaded_entity->get_name() == original_entity->get_name());
        
        Salix::Transform* loaded_transform = loaded_entity->get_transform();
        CHECK(loaded_transform->get_position().x == doctest::Approx(10.0f));

        Salix::Sprite2D* loaded_sprite = loaded_entity->get_element<Salix::Sprite2D>();
        CHECK(loaded_sprite != nullptr);
        CHECK(loaded_sprite->get_texture_path() == "assets/textures/test.png");
        
        // This is the most important check: on_load should have successfully loaded the texture.
        CHECK(loaded_sprite->get_texture() != nullptr);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): found_transform != nullptr.
    TEST_CASE("private helper get_element_internal finds elements by typeid") {
        // ARRANGE
        Salix::Entity entity;
        const Salix::Entity& const_entity = entity; // Create a const reference

        // ACT & ASSERT for non-const version
        Salix::Element* found_transform = entity.get_element_internal(typeid(Salix::Transform));
        Salix::Element* not_found_sprite = entity.get_element_internal(typeid(Salix::Sprite2D));

        CHECK(found_transform != nullptr);
        CHECK(not_found_sprite == nullptr);

        // ACT & ASSERT for const version
        const Salix::Element* const_found_transform = const_entity.get_element_internal(typeid(Salix::Transform));
        const Salix::Element* const_not_found_sprite = const_entity.get_element_internal(typeid(Salix::Sprite2D));

        CHECK(const_found_transform != nullptr);
        CHECK(const_not_found_sprite == nullptr);
    }
}

// Additional cases preserved from the separate regression suite.
// Entity ownership, dynamic component lookup and hierarchy integrity.
#include <doctest.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/BoxCollider.h>
#include <Salix/core/SimpleGuid.h>
#include <algorithm>
#include <memory>

TEST_SUITE("Salix::ecs::EntityRegression") {
    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK_FALSE): entity.is_purged().
    TEST_CASE("entity fresh entity owns mandatory transform and collider and is visible") {
        Salix::Entity entity;
        CHECK(entity.is_visible());
        CHECK_FALSE(entity.is_purged());
        REQUIRE(entity.get_transform() != nullptr);
        CHECK(entity.get_element<Salix::BoxCollider>() != nullptr);
        CHECK(entity.get_parent() == nullptr);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): std::find(elements.begin(), elements.end(), entity.get_transform()) != elements.end().
    TEST_CASE("entity entity component enumeration contains distinct owned components") {
        Salix::Entity entity;
        const auto elements = entity.get_all_elements();
        REQUIRE(elements.size() >= 2);
        REQUIRE(entity.get_transform() != nullptr);
        CHECK(std::find(elements.begin(), elements.end(), entity.get_transform()) != elements.end());
        CHECK(std::find(elements.begin(), elements.end(), entity.get_element<Salix::BoxCollider>()) != elements.end());
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size() == before.
    TEST_CASE("entity adding a null raw element does not alter component ownership") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        entity.add_element(static_cast<Salix::Element*>(nullptr));
        CHECK(entity.get_all_elements().size() == before);
        CHECK(entity.get_transform() != nullptr);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): collider->get_owner() == &entity.
    TEST_CASE("entity raw element adoption sets owner and allows typed and name lookup") {
        Salix::Entity entity;
        auto* collider = new Salix::BoxCollider();
        collider->set_name("ColliderExtra");
        entity.add_element(collider);
        CHECK(collider->get_owner() == &entity);
        CHECK(entity.get_element_by_name("ColliderExtra") == collider);
        CHECK(entity.get_element_by_id(collider->get_id()) == collider);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): raw->get_owner() == &entity.
    TEST_CASE("entity unique pointer element addition preserves entity owner relationship") {
        Salix::Entity entity;
        auto added = std::make_unique<Salix::BoxCollider>();
        Salix::BoxCollider* raw = added.get();
        entity.add_element(std::move(added));
        CHECK(raw->get_owner() == &entity);
        CHECK(entity.get_element_by_id(raw->get_id()) == raw);
        CHECK(entity.get_elements_by_type_name("BoxCollider").size() == 2);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_element_by_name("") == nullptr.
    TEST_CASE("entity component queries reject empty unknown and invalid identifiers") {
        Salix::Entity entity;
        CHECK(entity.get_element_by_name("") == nullptr);
        CHECK(entity.get_element_by_name("NoSuchElement") == nullptr);
        CHECK(entity.get_element_by_type_name("") == nullptr);
        CHECK(entity.get_element_by_type_name("Unregistered") == nullptr);
        CHECK(entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr);
        CHECK(entity.get_elements_by_type_name("Missing").empty());
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): const_elements[i] == mutable_elements[i].
    TEST_CASE("entity const enumeration exposes the same components without granting ownership") {
        Salix::Entity entity;
        const Salix::Entity& read_only = entity;
        const auto mutable_elements = entity.get_all_elements();
        const auto const_elements = read_only.get_all_elements();
        REQUIRE(const_elements.size() == mutable_elements.size());
        for (std::size_t i = 0; i < const_elements.size(); ++i) {
            CHECK(const_elements[i] == mutable_elements[i]);
        }
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): child.get_parent() == &parent.
    TEST_CASE("entity reparenting updates both entity and transform hierarchy") {
        Salix::Entity parent;
        Salix::Entity child;
        child.set_parent(&parent);
        CHECK(child.get_parent() == &parent);
        CHECK(child.is_child_of(&parent));
        CHECK(parent.get_children().size() == 1);
        CHECK(parent.get_children().front() == &child);
        CHECK(child.get_transform()->get_parent() == parent.get_transform());
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): old_parent.get_children().empty().
    TEST_CASE("entity switching parents drops former list membership and keeps one new edge") {
        Salix::Entity old_parent;
        Salix::Entity new_parent;
        Salix::Entity child;
        child.set_parent(&old_parent);
        child.set_parent(&new_parent);
        CHECK(old_parent.get_children().empty());
        REQUIRE(new_parent.get_children().size() == 1);
        CHECK(new_parent.get_children().front() == &child);
        CHECK(child.get_parent() == &new_parent);
        CHECK(child.get_transform()->get_parent() == new_parent.get_transform());
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): root.is_child_of(&grandchild).
    TEST_CASE("entity self cycle and ancestor cycle are rejected without hierarchy mutation") {
        Salix::Entity root;
        Salix::Entity child;
        Salix::Entity grandchild;
        child.set_parent(&root);
        grandchild.set_parent(&child);
        root.set_parent(&root);
        root.set_parent(&grandchild);
        CHECK(root.get_parent() == nullptr);
        CHECK(child.get_parent() == &root);
        CHECK(grandchild.get_parent() == &child);
        CHECK(grandchild.is_child_of(&root));
        CHECK_FALSE(root.is_child_of(&grandchild));
    }
}

// More entity identity, hierarchy, component type, and reload invariants.
#include <Salix/core/InitContext.h>
namespace {
    class AdditionalEntityProbe final : public Salix::Element {
    public:
        int initialized = 0;
        int loads = 0;
        int updates = 0;
        float last_delta = 0.f;
        const char* get_class_name() const override { return "AdditionalEntityProbe"; }
        void initialize() override { ++initialized; }
        void on_load(const Salix::InitContext&) override { ++loads; }
        void update(float delta) override { ++updates; last_delta = delta; }
    };
}
TEST_SUITE("Salix::ecs::EntityAdditional") {
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_name() == "Player / Localized Name".
    TEST_CASE("entity additional renaming an entity does not regenerate its persistent GUID") {
        Salix::Entity entity;
        const auto id = entity.get_id();
        entity.set_name("Player / Localized Name");
        CHECK(entity.get_name() == "Player / Localized Name");
        CHECK(entity.get_id() == id);
        CHECK(entity.get_transform() != nullptr);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_id().get_value() == 44332211ULL.
    TEST_CASE("entity additional reassigning entity ID does not modify owned component GUIDs") {
        Salix::Entity entity;
        REQUIRE(entity.get_transform() != nullptr);
        const auto transform_id = entity.get_transform()->get_id();
        const auto collider_id = entity.get_element<Salix::BoxCollider>()->get_id();
        entity.set_id(Salix::SimpleGuid::from_value(44332211));
        CHECK(entity.get_id().get_value() == 44332211ULL);
        CHECK(entity.get_transform()->get_id() == transform_id);
        CHECK(entity.get_element<Salix::BoxCollider>()->get_id() == collider_id);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): child.is_visible().
    TEST_CASE("entity additional entity visibility toggling preserves ownership and parent relationships") {
        Salix::Entity parent, child;
        child.set_parent(&parent);
        const auto count = child.get_all_elements().size();
        child.set_visible(false);
        CHECK_FALSE(child.is_visible());
        CHECK(child.get_parent() == &parent);
        CHECK(child.get_all_elements().size() == count);
        child.set_visible(true);
        CHECK(child.is_visible());
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): colliders[0] == existing[0].
    TEST_CASE("entity additional type query lists both colliders in insertion order after adding a second") {
        Salix::Entity entity;
        const auto existing = entity.get_elements_by_type_name("BoxCollider");
        REQUIRE(existing.size() == 1);
        auto* second = entity.add_element<Salix::BoxCollider>();
        REQUIRE(second != nullptr);
        const auto colliders = entity.get_elements_by_type_name("BoxCollider");
        REQUIRE(colliders.size() == 2);
        CHECK(colliders[0] == existing[0]);
        CHECK(colliders[1] == second);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_element_by_name("RootNodeTransform") == transform.
    TEST_CASE("entity additional renaming a component changes name lookup but preserves type lookup") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        transform->set_name("RootNodeTransform");
        CHECK(entity.get_element_by_name("RootNodeTransform") == transform);
        CHECK(entity.get_element_by_type_name("Transform") == transform);
        CHECK(entity.get_element_by_name("Transform") == nullptr);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_element_by_id(assigned) == collider.
    TEST_CASE("entity additional element ID lookup follows explicitly restored component identity") {
        Salix::Entity entity;
        auto* collider = entity.get_element<Salix::BoxCollider>();
        REQUIRE(collider != nullptr);
        const auto old = collider->get_id();
        const auto assigned = Salix::SimpleGuid::from_value(77112233ULL);
        collider->set_id(assigned);
        CHECK(entity.get_element_by_id(assigned) == collider);
        CHECK(entity.get_element_by_id(old) == nullptr);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.is_purged().
    TEST_CASE("entity additional simple purge hides element lookups without immediately destroying ownership") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        const auto id = transform->get_id();
        const auto count = entity.get_all_elements().size();
        entity.simple_purge();
        CHECK(entity.is_purged());
        CHECK(entity.get_element_by_id(id) == nullptr);
        CHECK(entity.get_element_by_type_name("Transform") == nullptr);
        CHECK(entity.get_elements_by_type_name("BoxCollider").empty());
        CHECK(entity.get_all_elements().size() == count);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): child.is_purged().
    TEST_CASE("entity additional purging parent orphans children without flagging descendants") {
        Salix::Entity root, child, sibling;
        child.set_parent(&root);
        sibling.set_parent(&root);
        root.purge();
        CHECK(root.is_purged());
        CHECK(root.get_children().empty());
        CHECK(child.get_parent() == nullptr);
        CHECK(sibling.get_parent() == nullptr);
        CHECK_FALSE(child.is_purged());
        CHECK_FALSE(sibling.is_purged());
        CHECK(child.get_transform()->get_parent() == nullptr);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): root.is_purged().
    TEST_CASE("entity additional purging only a leaf never flags its still-alive parent") {
        Salix::Entity root, leaf;
        leaf.set_parent(&root);
        leaf.purge();
        CHECK(leaf.is_purged());
        CHECK_FALSE(root.is_purged());
        CHECK(root.get_children().size() == 1);
        CHECK(root.get_children()[0] == &leaf);
    }

    // QA-006 teaching: Cereal reconstructs Entity persistent name/ID and owned Element values; on_load prepares cached component pointers/owners. Runtime graph pointers are not copied directly from the archive.
    // Observable (CHECK): observer->initialized == 1.
    TEST_CASE("entity additional deserialization load restores element owners and reinitializes live components") {
        Salix::Entity entity;
        auto* observer = entity.add_element<AdditionalEntityProbe>();
        REQUIRE(observer != nullptr);
        REQUIRE(entity.get_transform() != nullptr);
        CHECK(observer->initialized == 1);
        Salix::InitContext context{};
        entity.on_load(context);
        CHECK(observer->initialized == 2);
        CHECK(observer->loads == 1);
        CHECK(observer->get_owner() == &entity);
        CHECK(entity.get_transform()->get_owner() == &entity);
        entity.update(0.25f);
        CHECK(observer->updates == 1);
        CHECK(observer->last_delta == doctest::Approx(0.25f));
    }
}


// Runtime-facing isolated contracts for the 847+ coverage batch.
TEST_SUITE("Salix::ecs::EntityBatch847") {
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): e.get_name().empty().
    TEST_CASE("entity empty name assignment preserves persistent identity and mandatory components") {
        Salix::Entity e; const auto id=e.get_id(); e.set_name(""); CHECK(e.get_name().empty()); CHECK(e.get_id()==id); CHECK(e.get_transform()!=nullptr); CHECK(e.get_element<Salix::BoxCollider>()!=nullptr);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): e.get_parent()==nullptr.
    TEST_CASE("entity release from parent is idempotent for a root entity") {
        Salix::Entity e; REQUIRE(e.get_parent()==nullptr); CHECK_NOTHROW(e.release_from_parent()); CHECK_NOTHROW(e.release_from_parent()); CHECK(e.get_parent()==nullptr); CHECK(e.is_root());
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): e.get_parent()==nullptr.
    TEST_CASE("entity self parenting is rejected without mutating root state") {
        Salix::Entity e; e.set_parent(&e); CHECK(e.get_parent()==nullptr); CHECK(e.get_children().empty()); CHECK(e.get_transform()->get_parent()==nullptr);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): child.is_child_of(&sibling).
    TEST_CASE("entity grandchild recognizes every ancestor but not an unrelated sibling") {
        Salix::Entity root,parent,child,sibling; parent.set_parent(&root); child.set_parent(&parent); sibling.set_parent(&root); CHECK(child.is_child_of(&parent)); CHECK(child.is_child_of(&root)); CHECK_FALSE(child.is_child_of(&sibling)); CHECK_FALSE(root.is_child_of(&child));
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): parent.get_children().front()==&child.
    TEST_CASE("entity assigning the same parent twice keeps one child edge") {
        Salix::Entity parent,child; child.set_parent(&parent); child.set_parent(&parent); REQUIRE(parent.get_children().size()==1); CHECK(parent.get_children().front()==&child); CHECK(child.get_parent()==&parent);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): children[0]==&a.
    TEST_CASE("entity parent child insertion order is stable for multiple children") {
        Salix::Entity parent,a,b,c; a.set_parent(&parent); b.set_parent(&parent); c.set_parent(&parent); const auto& children=parent.get_children(); REQUIRE(children.size()==3); CHECK(children[0]==&a); CHECK(children[1]==&b); CHECK(children[2]==&c);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): e.get_element_by_id(Salix::SimpleGuid::invalid())==nullptr.
    TEST_CASE("entity invalid element identifier lookup always returns null") {
        Salix::Entity e; CHECK(e.get_element_by_id(Salix::SimpleGuid::invalid())==nullptr);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): e.get_element_by_name("")==nullptr.
    TEST_CASE("entity empty element name and type queries never match mandatory components") {
        Salix::Entity e; CHECK(e.get_element_by_name("")==nullptr); CHECK(e.get_element_by_type_name("")==nullptr); CHECK(e.get_elements_by_type_name("").empty());
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): mutable_elements[i]==const_elements[i].
    TEST_CASE("entity const element enumeration mirrors mutable enumeration order") {
        Salix::Entity e; const auto mutable_elements=e.get_all_elements(); const Salix::Entity& ce=e; const auto const_elements=ce.get_all_elements(); REQUIRE(mutable_elements.size()==const_elements.size()); REQUIRE(mutable_elements.size()>=2); for(std::size_t i=0;i<mutable_elements.size();++i) CHECK(mutable_elements[i]==const_elements[i]);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): child.is_purged().
    TEST_CASE("entity simple purge preserves hierarchy links until maintenance or explicit detach") {
        Salix::Entity parent,child; child.set_parent(&parent); child.simple_purge(); CHECK(child.is_purged()); CHECK(child.get_parent()==&parent); REQUIRE(parent.get_children().size()==1); CHECK(parent.get_children().front()==&child); CHECK(child.get_element_by_type_name("Transform")==nullptr);
    }
}

namespace {
class Batch2347EntityProbe final : public Salix::Element {
public:
    int updates=0;
    int loads=0;
    float last_delta=0.f;
    const char* get_class_name() const override { return "Batch2347EntityProbe"; }
    void initialize() override {}
    void on_load(const Salix::InitContext&) override { ++loads; }
    void update(float delta) override { ++updates; last_delta=delta; }
};
}

TEST_SUITE("Salix::ecs::EntityBatch2347") {
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): a.get_children().empty().
    TEST_CASE("batch2347 reparenting removes stale old-parent child link") {
        Salix::Entity a,b,child; child.set_parent(&a); REQUIRE(a.get_children().size()==1); child.set_parent(&b);
        CHECK(a.get_children().empty()); REQUIRE(b.get_children().size()==1); CHECK(b.get_children()[0]==&child); CHECK(child.get_parent()==&b);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): root.get_parent()==nullptr.
    TEST_CASE("batch2347 circular hierarchy assignment is rejected") {
        Salix::Entity root,child,grandchild; child.set_parent(&root); grandchild.set_parent(&child); root.set_parent(&grandchild);
        CHECK(root.get_parent()==nullptr); CHECK(child.get_parent()==&root); CHECK(grandchild.get_parent()==&child);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): parent.get_children().empty().
    TEST_CASE("batch2347 destroying child removes it from surviving parent list") {
        Salix::Entity parent; { auto child=std::make_unique<Salix::Entity>(); child->set_parent(&parent); REQUIRE(parent.get_children().size()==1); }
        CHECK(parent.get_children().empty());
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): child.get_parent()==nullptr.
    TEST_CASE("batch2347 destroying parent orphans surviving child") {
        Salix::Entity child; { auto parent=std::make_unique<Salix::Entity>(); child.set_parent(parent.get()); REQUIRE(child.get_parent()==parent.get()); }
        CHECK(child.get_parent()==nullptr); CHECK(child.is_root());
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size()==before.
    TEST_CASE("batch2347 null unique_ptr element insertion is ignored") {
        Salix::Entity entity; const auto before=entity.get_all_elements().size(); std::unique_ptr<Salix::Sprite2D> empty;
        entity.add_element(std::move(empty)); CHECK(entity.get_all_elements().size()==before); CHECK_FALSE(entity.has_element<Salix::Sprite2D>());
    }
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): sprites[0]==first.
    TEST_CASE("batch2347 duplicate concrete element types remain individually retrievable by type list") {
        Salix::Entity entity; auto* first=entity.add_element<Salix::Sprite2D>(); auto* second=entity.add_element<Salix::Sprite2D>();
        REQUIRE(first!=nullptr); REQUIRE(second!=nullptr); const auto sprites=entity.get_elements_by_type_name("Sprite2D"); REQUIRE(sprites.size()==2); CHECK(sprites[0]==first); CHECK(sprites[1]==second);
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): probe->updates==1.
    TEST_CASE("batch2347 simple purge suppresses element updates") {
        Salix::Entity entity; auto* probe=entity.add_element<Batch2347EntityProbe>(); REQUIRE(probe!=nullptr); entity.update(0.25f); CHECK(probe->updates==1);
        entity.simple_purge(); entity.update(1.0f); CHECK(probe->updates==1); CHECK(entity.is_purged());
    }
    // QA-006 teaching: Entity dispatches lifecycle to owned components and skips flagged updates; probe observations demonstrate dispatch rather than an actual renderer/physics world.
    // Observable (CHECK): probe->get_owner()==&entity.
    TEST_CASE("batch2347 on_load rebinds probe owner and invokes load callback") {
        Salix::Entity entity; auto* probe=entity.add_element<Batch2347EntityProbe>(); REQUIRE(probe!=nullptr); Salix::InitContext context{};
        entity.on_load(context); CHECK(probe->get_owner()==&entity); CHECK(probe->loads==1);
    }
    // QA-006 teaching: Construction establishes valid generated GUID, visibility and mandatory owned Transform/BoxCollider; their cached pointers refer to those owned objects.
    // Observable (CHECK_FALSE): entity.get_id().is_valid().
    TEST_CASE("batch2347 explicit invalid entity ID is retained exactly") {
        Salix::Entity entity; entity.set_id(Salix::SimpleGuid::invalid()); CHECK_FALSE(entity.get_id().is_valid()); CHECK(entity.get_id()==Salix::SimpleGuid::invalid());
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK_FALSE): child.is_visible().
    TEST_CASE("batch2347 visibility toggles do not affect purge or hierarchy state") {
        Salix::Entity parent,child; child.set_parent(&parent); child.set_visible(false); CHECK_FALSE(child.is_visible()); CHECK_FALSE(child.is_purged()); CHECK(child.get_parent()==&parent);
        child.set_visible(true); CHECK(child.is_visible()); CHECK(child.get_parent()==&parent);
    }
}

TEST_SUITE("Salix::ecs::EntityBatch2647") {
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size()==before.
    TEST_CASE("batch2647 adding null raw element leaves mandatory element collection unchanged") {
        Salix::Entity entity;
        const auto before=entity.get_all_elements().size();
        entity.add_element(static_cast<Salix::Element*>(nullptr));
        CHECK(entity.get_all_elements().size()==before);
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size()==before.
    TEST_CASE("batch2647 adding null unique element leaves mandatory element collection unchanged") {
        Salix::Entity entity;
        const auto before=entity.get_all_elements().size();
        std::unique_ptr<Salix::Sprite2D> empty;
        entity.add_element(std::move(empty));
        CHECK(entity.get_all_elements().size()==before);
    }
    // QA-006 teaching: Entity dispatches lifecycle to owned components and skips flagged updates; probe observations demonstrate dispatch rather than an actual renderer/physics world.
    // Observable (CHECK): entity.get_id()==replacement.
    TEST_CASE("batch2647 explicit identifier replacement updates lookup identity without changing components") {
        Salix::Entity entity;
        const auto count=entity.get_all_elements().size();
        const auto replacement=Salix::SimpleGuid::from_value(26470001ULL);
        entity.set_id(replacement);
        CHECK(entity.get_id()==replacement);
        CHECK(entity.get_all_elements().size()==count);
        CHECK(entity.get_transform()!=nullptr);
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.get_element_by_name("Transform")==nullptr.
    TEST_CASE("batch2647 simple purge blocks public name type and id queries while preserving owned storage") {
        Salix::Entity entity;
        auto* transform=entity.get_transform();
        REQUIRE(transform!=nullptr);
        const auto id=transform->get_id();
        const auto count=entity.get_all_elements().size();
        entity.simple_purge();
        CHECK(entity.get_element_by_name("Transform")==nullptr);
        CHECK(entity.get_element_by_type_name("Transform")==nullptr);
        CHECK(entity.get_element_by_id(id)==nullptr);
        CHECK(entity.get_all_elements().size()==count);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): parent.get_children().empty().
    TEST_CASE("batch2647 child destruction removes stale pointer from surviving parent") {
        Salix::Entity parent;
        { auto child=std::make_unique<Salix::Entity>(); child->set_parent(&parent); REQUIRE(parent.get_children().size()==1); }
        CHECK(parent.get_children().empty());
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): child.get_parent()==nullptr.
    TEST_CASE("batch2647 parent destruction orphans child and transform hierarchy together") {
        Salix::Entity child;
        { auto parent=std::make_unique<Salix::Entity>(); child.set_parent(parent.get()); REQUIRE(child.get_parent()==parent.get()); REQUIRE(child.get_transform()->get_parent()!=nullptr); }
        CHECK(child.get_parent()==nullptr);
        CHECK(child.get_transform()->get_parent()==nullptr);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): root.get_parent()==nullptr.
    TEST_CASE("batch2647 circular grandparent assignment is rejected without disturbing hierarchy") {
        Salix::Entity root,parent,child;
        parent.set_parent(&root); child.set_parent(&parent); root.set_parent(&child);
        CHECK(root.get_parent()==nullptr);
        CHECK(parent.get_parent()==&root);
        CHECK(child.get_parent()==&parent);
        CHECK(child.is_child_of(&root));
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): child.get_parent()==nullptr.
    TEST_CASE("batch2647 releasing child twice remains idempotent and leaves former parent empty") {
        Salix::Entity parent,child;
        child.set_parent(&parent); REQUIRE(parent.get_children().size()==1);
        child.release_from_parent(); child.release_from_parent();
        CHECK(child.get_parent()==nullptr); CHECK(parent.get_children().empty());
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK_FALSE): entity.is_visible().
    TEST_CASE("batch2647 visibility toggles remain independent from purge state") {
        Salix::Entity entity;
        entity.set_visible(false); CHECK_FALSE(entity.is_visible()); CHECK_FALSE(entity.is_purged());
        entity.simple_purge(); CHECK(entity.is_purged()); CHECK_FALSE(entity.is_visible());
        entity.set_visible(true); CHECK(entity.is_visible()); CHECK(entity.is_purged());
    }
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): mutable_transform==const_transform.
    TEST_CASE("batch2647 const and mutable internal exact type lookup agree for mandatory transform") {
        Salix::Entity entity;
        auto* mutable_transform=entity.get_element_internal(typeid(Salix::Transform));
        const Salix::Entity& const_entity=entity;
        const auto* const_transform=const_entity.get_element_internal(typeid(Salix::Transform));
        REQUIRE(mutable_transform!=nullptr); CHECK(mutable_transform==const_transform); CHECK(mutable_transform==entity.get_transform());
    }
}

TEST_SUITE("Salix::ecs::EntityBatch2747") {
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_all_elements().size()>=2.
    TEST_CASE("batch2747 fresh entity exposes mandatory transform and box collider by type name") {
        Salix::Entity entity; REQUIRE(entity.get_element_by_type_name("Transform")!=nullptr); REQUIRE(entity.get_element_by_type_name("BoxCollider")!=nullptr);
        CHECK(entity.get_all_elements().size()>=2);
    }
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_name("")==nullptr.
    TEST_CASE("batch2747 empty element name lookup returns null") {
        Salix::Entity entity; CHECK(entity.get_element_by_name("")==nullptr);
    }
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_id(Salix::SimpleGuid::invalid())==nullptr.
    TEST_CASE("batch2747 invalid element identifier lookup returns null") {
        Salix::Entity entity; CHECK(entity.get_element_by_id(Salix::SimpleGuid::invalid())==nullptr);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): entity.get_children().empty().
    TEST_CASE("batch2747 null child insertion is ignored") {
        Salix::Entity entity; entity.add_child(nullptr); CHECK(entity.get_children().empty());
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): parent.get_children()[0]==&child.
    TEST_CASE("batch2747 duplicate child insertion stores one pointer") {
        Salix::Entity parent,child; parent.add_child(&child); parent.add_child(&child); REQUIRE(parent.get_children().size()==1); CHECK(parent.get_children()[0]==&child); parent.remove_child(&child);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): parent.get_children()[0]==&a.
    TEST_CASE("batch2747 removing absent child leaves existing children unchanged") {
        Salix::Entity parent,a,b; parent.add_child(&a); parent.remove_child(&b); REQUIRE(parent.get_children().size()==1); CHECK(parent.get_children()[0]==&a); parent.remove_child(&a);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): child.get_parent()==&parent.
    TEST_CASE("batch2747 repeated same parent assignment never duplicates hierarchy links") {
        Salix::Entity parent,child; child.set_parent(&parent); child.set_parent(&parent); REQUIRE(parent.get_children().size()==1); CHECK(child.get_parent()==&parent);
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK_FALSE): child.is_purged().
    TEST_CASE("batch2747 purge orphans children while marking only parent purged") {
        Salix::Entity parent,child; child.set_parent(&parent); parent.purge(); CHECK(parent.is_purged()); CHECK(child.get_parent()==nullptr); CHECK_FALSE(child.is_purged()); CHECK(parent.get_children().empty());
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): parent.is_purged().
    TEST_CASE("batch2747 simple purge keeps hierarchy links intact") {
        Salix::Entity parent,child; child.set_parent(&parent); parent.simple_purge(); CHECK(parent.is_purged()); CHECK(child.get_parent()==&parent); REQUIRE(parent.get_children().size()==1);
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): mutable_elements[0]==const_elements[0].
    TEST_CASE("batch2747 const and mutable element snapshots expose same owned addresses") {
        Salix::Entity entity; const auto mutable_elements=entity.get_all_elements(); const Salix::Entity& c=entity; const auto const_elements=c.get_all_elements();
        REQUIRE(mutable_elements.size()==const_elements.size()); REQUIRE(!mutable_elements.empty()); CHECK(mutable_elements[0]==const_elements[0]);
    }
}

TEST_SUITE("Salix::ecs::EntityBatch2947") {
    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_name()==" Player #1 / Boss ".
    TEST_CASE("batch2947 entity name setter preserves whitespace and punctuation exactly") {
        Salix::Entity entity; entity.set_name("  Player #1 / Boss  "); CHECK(entity.get_name()=="  Player #1 / Boss  ");
    }
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): matches.front()==entity.get_transform().
    TEST_CASE("batch2947 mandatory element type-name query returns exactly one transform") {
        Salix::Entity entity; const auto matches=entity.get_elements_by_type_name("Transform");
        REQUIRE(matches.size()==1); CHECK(matches.front()==entity.get_transform());
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_element_by_type_name("Sprite2D")==sprite.
    TEST_CASE("batch2947 adding Sprite2D makes it discoverable by type name and identifier") {
        Salix::Entity entity; auto* sprite=entity.add_element<Salix::Sprite2D>(); REQUIRE(sprite!=nullptr);
        CHECK(entity.get_element_by_type_name("Sprite2D")==sprite); CHECK(entity.get_element_by_id(sprite->get_id())==sprite);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): a.get_children().empty().
    TEST_CASE("batch2947 reparenting removes child from old parent and inserts into new parent") {
        Salix::Entity a,b,child; child.set_parent(&a); REQUIRE(a.get_children().size()==1);
        child.set_parent(&b); CHECK(a.get_children().empty()); REQUIRE(b.get_children().size()==1); CHECK(b.get_children().front()==&child); CHECK(child.get_parent()==&b);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): entity.get_parent()==nullptr.
    TEST_CASE("batch2947 self parent assignment is rejected without hierarchy mutation") {
        Salix::Entity entity; entity.set_parent(&entity); CHECK(entity.get_parent()==nullptr); CHECK(entity.get_children().empty());
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.is_purged().
    TEST_CASE("batch2947 purge is idempotent and keeps entity marked purged") {
        Salix::Entity entity; entity.purge(); entity.purge(); CHECK(entity.is_purged());
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): parent.is_purged().
    TEST_CASE("batch2947 full purge after simple purge still orphans children") {
        Salix::Entity parent,child; child.set_parent(&parent); parent.simple_purge(); REQUIRE(child.get_parent()==&parent);
        parent.purge(); CHECK(parent.is_purged()); CHECK(child.get_parent()==nullptr); CHECK(parent.get_children().empty());
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): probe->updates==1.
    TEST_CASE("batch2947 invisible entity still updates non-purged elements") {
        Salix::Entity entity; auto* probe=entity.add_element<Batch2347EntityProbe>(); REQUIRE(probe!=nullptr); entity.set_visible(false);
        entity.update(0.75f); CHECK(probe->updates==1); CHECK(probe->last_delta==doctest::Approx(0.75f));
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): renderable->render_call_count==0.
    TEST_CASE("batch2947 purged entity suppresses render callbacks") {
        Salix::Entity entity; auto* renderable=entity.add_element<MockRenderableElement>(); REQUIRE(renderable!=nullptr);
        entity.simple_purge(); entity.render(nullptr); CHECK(renderable->render_call_count==0);
    }
    // QA-006 teaching: Entity dispatches lifecycle to owned components and skips flagged updates; probe observations demonstrate dispatch rather than an actual renderer/physics world.
    // Observable (CHECK): entity.get_transform()==entity.get_element<Salix::Transform>().
    TEST_CASE("batch2947 on_load keeps mandatory transform pointer synchronized with exact type lookup") {
        Salix::Entity entity; Salix::InitContext context{}; entity.on_load(context);
        REQUIRE(entity.get_transform()!=nullptr); CHECK(entity.get_transform()==entity.get_element<Salix::Transform>()); CHECK(entity.get_transform()==entity.get_element_internal(typeid(Salix::Transform)));
    }
}

TEST_SUITE("Salix::ecs::EntityBatch3347") {
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): transform->get_owner()==&entity.
    TEST_CASE("batch3347 mandatory components are owned by their constructing entity") {
        Salix::Entity entity;
        auto* transform=entity.get_element<Salix::Transform>(); auto* collider=entity.get_element<Salix::BoxCollider>();
        REQUIRE(transform!=nullptr); REQUIRE(collider!=nullptr); CHECK(transform->get_owner()==&entity); CHECK(collider->get_owner()==&entity);
    }
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_id().get_value()==3347001ULL.
    TEST_CASE("batch3347 entity identity replacement never changes mandatory component identities") {
        Salix::Entity entity; auto* transform=entity.get_transform(); auto* collider=entity.get_element<Salix::BoxCollider>(); REQUIRE(transform); REQUIRE(collider);
        const auto transform_id=transform->get_id(); const auto collider_id=collider->get_id(); entity.set_id(Salix::SimpleGuid::from_value(3347001ULL));
        CHECK(entity.get_id().get_value()==3347001ULL); CHECK(transform->get_id()==transform_id); CHECK(collider->get_id()==collider_id);
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): sprite->get_owner()==&entity.
    TEST_CASE("batch3347 raw element adoption establishes owner and type lookup") {
        Salix::Entity entity; auto* sprite=new Salix::Sprite2D(); const auto id=sprite->get_id(); entity.add_element(sprite);
        CHECK(sprite->get_owner()==&entity); CHECK(entity.get_element_by_type_name("Sprite2D")==sprite); CHECK(entity.get_element_by_id(id)==sprite);
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): raw->get_owner()==&entity.
    TEST_CASE("batch3347 unique element adoption establishes owner and increments snapshot") {
        Salix::Entity entity; const auto before=entity.get_all_elements().size(); auto sprite=std::make_unique<Salix::Sprite2D>(); auto* raw=sprite.get();
        entity.add_element(std::move(sprite)); CHECK(raw->get_owner()==&entity); CHECK(entity.get_all_elements().size()==before+1); CHECK(entity.get_element<Salix::Sprite2D>()==raw);
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): matches[0]==first.
    TEST_CASE("batch3347 repeated concrete type additions preserve insertion order in type query") {
        Salix::Entity entity; auto* first=entity.add_element<Salix::Sprite2D>(); auto* second=entity.add_element<Salix::Sprite2D>(); const auto matches=entity.get_elements_by_type_name("Sprite2D");
        REQUIRE(matches.size()==2); CHECK(matches[0]==first); CHECK(matches[1]==second);
    }
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_name("Transform 3347")==transform.
    TEST_CASE("batch3347 renamed element is discoverable by display name without changing class lookup") {
        Salix::Entity entity; auto* transform=entity.get_transform(); REQUIRE(transform); transform->set_name("Transform 3347");
        CHECK(entity.get_element_by_name("Transform 3347")==transform); CHECK(entity.get_element_by_type_name("Transform")==transform);
    }
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size()==before.
    TEST_CASE("batch3347 unknown type query returns an empty collection without changing ownership") {
        Salix::Entity entity; const auto before=entity.get_all_elements().size(); const auto matches=entity.get_elements_by_type_name("Missing3347");
        CHECK(matches.empty()); CHECK(entity.get_all_elements().size()==before);
    }
    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.get_element_by_id(id)==nullptr.
    TEST_CASE("batch3347 purge blocks public element lookup while owned snapshot remains inspectable") {
        Salix::Entity entity; auto* transform=entity.get_transform(); REQUIRE(transform); const auto id=transform->get_id(); entity.simple_purge();
        CHECK(entity.get_element_by_id(id)==nullptr); CHECK(entity.get_element_by_type_name("Transform")==nullptr); CHECK(entity.get_elements_by_type_name("Transform").empty()); CHECK(entity.get_all_elements().size()==2);
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): root.is_child_of(&child).
    TEST_CASE("batch3347 three level hierarchy reports every transitive ancestor") {
        Salix::Entity root,parent,child; parent.set_parent(&root); child.set_parent(&parent);
        CHECK(child.is_child_of(&parent)); CHECK(child.is_child_of(&root)); CHECK(parent.is_child_of(&root)); CHECK_FALSE(root.is_child_of(&child));
    }
    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): child.is_visible().
    TEST_CASE("batch3347 visibility changes never disturb established hierarchy") {
        Salix::Entity parent,child; child.set_parent(&parent); child.set_visible(false); parent.set_visible(false);
        CHECK(child.get_parent()==&parent); REQUIRE(parent.get_children().size()==1); CHECK(parent.get_children()[0]==&child); CHECK_FALSE(child.is_visible()); CHECK_FALSE(parent.is_visible());
    }
}
TEST_SUITE("Salix::ecs::EntityBatch3647") {
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size() == before.
    TEST_CASE("batch3647 raw null element adoption is ignored without changing ownership snapshot") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        entity.add_element(static_cast<Salix::Element*>(nullptr));
        CHECK(entity.get_all_elements().size() == before);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size() == before.
    TEST_CASE("batch3647 null unique element adoption is ignored without changing ownership snapshot") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        std::unique_ptr<Salix::Sprite2D> empty;
        entity.add_element(std::move(empty));
        CHECK(entity.get_all_elements().size() == before);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK_FALSE): entity.has_element<Salix::Sprite2D>().
    TEST_CASE("batch3647 fresh entity reports mandatory element presence through template API") {
        const Salix::Entity entity;
        CHECK(entity.has_element<Salix::Transform>());
        CHECK(entity.has_element<Salix::BoxCollider>());
        CHECK_FALSE(entity.has_element<Salix::Sprite2D>());
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (REQUIRE): sprite != nullptr.
    TEST_CASE("batch3647 adding sprite changes template presence without disturbing mandatory elements") {
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        CHECK(entity.has_element<Salix::Sprite2D>());
        CHECK(entity.has_element<Salix::Transform>());
        CHECK(entity.has_element<Salix::BoxCollider>());
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK_FALSE): entity.get_id().is_valid().
    TEST_CASE("batch3647 invalid entity identifier assignment leaves mandatory component identifiers untouched") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        REQUIRE(transform != nullptr); REQUIRE(collider != nullptr);
        const auto transform_id = transform->get_id();
        const auto collider_id = collider->get_id();
        entity.set_id(Salix::SimpleGuid::invalid());
        CHECK_FALSE(entity.get_id().is_valid());
        CHECK(transform->get_id() == transform_id);
        CHECK(collider->get_id() == collider_id);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_id() == id.
    TEST_CASE("batch3647 repeated same entity identifier assignment is idempotent") {
        Salix::Entity entity;
        const auto id = Salix::SimpleGuid::from_value(36473647ULL);
        entity.set_id(id);
        entity.set_id(id);
        CHECK(entity.get_id() == id);
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK_FALSE): child.is_root().
    TEST_CASE("batch3647 root status follows parenting and release transitions") {
        Salix::Entity parent, child;
        CHECK(parent.is_root());
        CHECK(child.is_root());
        child.set_parent(&parent);
        CHECK_FALSE(child.is_root());
        CHECK(parent.is_root());
        child.release_from_parent();
        CHECK(child.is_root());
        CHECK(parent.get_children().empty());
    }

    // QA-006 teaching: Entity parent/child references are non-owning; reparent removes the previous edge, prevents self/ancestor cycles, adds one new edge and delegates matching Transform hierarchy. Destroying the parent must not leave dangling child links.
    // Observable (CHECK): child.get_parent() == nullptr.
    TEST_CASE("batch3647 explicit null parent assignment releases both entity and transform hierarchy") {
        Salix::Entity parent, child;
        child.set_parent(&parent);
        REQUIRE(child.get_parent() == &parent);
        REQUIRE(child.get_transform()->get_parent() == parent.get_transform());
        child.set_parent(nullptr);
        CHECK(child.get_parent() == nullptr);
        CHECK(child.get_transform()->get_parent() == nullptr);
        CHECK(parent.get_children().empty());
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK_FALSE): first.is_purged().
    TEST_CASE("batch3647 purge orphans multiple children without purging them") {
        Salix::Entity parent, first, second;
        first.set_parent(&parent);
        second.set_parent(&parent);
        REQUIRE(parent.get_children().size() == 2);
        parent.purge();
        CHECK(parent.is_purged());
        CHECK(first.get_parent() == nullptr);
        CHECK(second.get_parent() == nullptr);
        CHECK_FALSE(first.is_purged());
        CHECK_FALSE(second.is_purged());
        CHECK(parent.get_children().empty());
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): mutable_transform == const_transform.
    TEST_CASE("batch3647 const and mutable template lookup return same mandatory object") {
        Salix::Entity entity;
        auto* mutable_transform = entity.get_element<Salix::Transform>();
        const Salix::Entity& view = entity;
        const auto* const_transform = view.get_element<Salix::Transform>();
        REQUIRE(mutable_transform != nullptr);
        CHECK(mutable_transform == const_transform);
        CHECK(mutable_transform == entity.get_transform());
    }
}

TEST_SUITE("Salix::ecs::EntityBatch4047") {
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): transform->get_owner() == &entity.
    TEST_CASE("batch4047 mandatory components both point back to fresh owner entity") {
        Salix::Entity entity;
        auto* transform = entity.get_element<Salix::Transform>();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        REQUIRE(transform != nullptr);
        REQUIRE(collider != nullptr);
        CHECK(transform->get_owner() == &entity);
        CHECK(collider->get_owner() == &entity);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_element_by_name("") == nullptr.
    TEST_CASE("batch4047 empty element name and type queries are safe misses") {
        Salix::Entity entity;
        CHECK(entity.get_element_by_name("") == nullptr);
        CHECK(entity.get_element_by_type_name("") == nullptr);
        CHECK(entity.get_elements_by_type_name("").empty());
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_name("Transform") == transform.
    TEST_CASE("batch4047 mandatory transform can be found by display and class names") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        CHECK(entity.get_element_by_name("Transform") == transform);
        CHECK(entity.get_element_by_type_name("Transform") == transform);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_id(collider->get_id()) == collider.
    TEST_CASE("batch4047 mandatory collider lookup by identifier returns exact component") {
        Salix::Entity entity;
        auto* collider = entity.get_element<Salix::BoxCollider>();
        REQUIRE(collider != nullptr);
        CHECK(entity.get_element_by_id(collider->get_id()) == collider);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr.
    TEST_CASE("batch4047 invalid element identifier lookup is always a miss") {
        Salix::Entity entity;
        CHECK(entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): sprites[0] == first.
    TEST_CASE("batch4047 adding two sprites exposes both through type name collection") {
        Salix::Entity entity;
        auto* first = entity.add_element<Salix::Sprite2D>();
        auto* second = entity.add_element<Salix::Sprite2D>();
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        const auto sprites = entity.get_elements_by_type_name("Sprite2D");
        REQUIRE(sprites.size() == 2);
        CHECK(sprites[0] == first);
        CHECK(sprites[1] == second);
    }

    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK_FALSE): entity.is_visible().
    TEST_CASE("batch4047 visibility and name mutations preserve mandatory component identities") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        entity.set_name("Entity4047");
        entity.set_visible(false);
        CHECK(entity.get_name() == "Entity4047");
        CHECK_FALSE(entity.is_visible());
        CHECK(entity.get_transform() == transform);
        CHECK(entity.get_element<Salix::BoxCollider>() == collider);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): sprite->get_owner() == &entity.
    TEST_CASE("batch4047 raw sprite adoption transfers ownership and grows element list once") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        auto* sprite = new Salix::Sprite2D();
        entity.add_element(sprite);
        CHECK(sprite->get_owner() == &entity);
        CHECK(entity.get_all_elements().size() == before + 1);
        CHECK(entity.get_element<Salix::Sprite2D>() == sprite);
    }

    // QA-006 teaching: Entity dispatches lifecycle to owned components and skips flagged updates; probe observations demonstrate dispatch rather than an actual renderer/physics world.
    // Observable (CHECK): transform->get_owner() == &entity.
    TEST_CASE("batch4047 on load restores mandatory component owner links") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        REQUIRE(transform != nullptr); REQUIRE(collider != nullptr);
        transform->set_owner(nullptr);
        collider->set_owner(nullptr);
        Salix::InitContext context{};
        entity.on_load(context);
        CHECK(transform->get_owner() == &entity);
        CHECK(collider->get_owner() == &entity);
        CHECK(entity.get_transform() == transform);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.is_purged().
    TEST_CASE("batch4047 simple purge blocks named id and type lookups without deleting owned elements") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        const auto owned_count = entity.get_all_elements().size();
        entity.simple_purge();
        CHECK(entity.is_purged());
        CHECK(entity.get_element_by_name("Transform") == nullptr);
        CHECK(entity.get_element_by_type_name("Transform") == nullptr);
        CHECK(entity.get_element_by_id(transform->get_id()) == nullptr);
        CHECK(entity.get_elements_by_type_name("Transform").empty());
        CHECK(entity.get_all_elements().size() == owned_count);
    }
}

TEST_SUITE("Salix::ecs::EntityBatch4347") {
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): std::string(mutable_elements[0]->get_class_name()) == "Transform".
    TEST_CASE("batch4347 fresh mutable and const element snapshots preserve mandatory insertion order") {
        Salix::Entity entity;
        const auto mutable_elements = entity.get_all_elements();
        const Salix::Entity& view = entity;
        const auto const_elements = view.get_all_elements();
        REQUIRE(mutable_elements.size() == 2);
        REQUIRE(const_elements.size() == 2);
        CHECK(std::string(mutable_elements[0]->get_class_name()) == "Transform");
        CHECK(std::string(mutable_elements[1]->get_class_name()) == "BoxCollider");
        CHECK(mutable_elements[0] == const_elements[0]);
        CHECK(mutable_elements[1] == const_elements[1]);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_name("PrimaryTransform4347") == transform.
    TEST_CASE("batch4347 renaming transform changes display lookup but not type lookup") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        transform->set_name("PrimaryTransform4347");
        CHECK(entity.get_element_by_name("PrimaryTransform4347") == transform);
        CHECK(entity.get_element_by_name("Transform") == nullptr);
        CHECK(entity.get_element_by_type_name("Transform") == transform);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): sprites[0] == first.
    TEST_CASE("batch4347 two sprites remain discoverable by exact runtime type after independent renames") {
        Salix::Entity entity;
        auto* first = entity.add_element<Salix::Sprite2D>();
        auto* second = entity.add_element<Salix::Sprite2D>();
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        first->set_name("FirstSprite4347");
        second->set_name("SecondSprite4347");
        const auto sprites = entity.get_elements_by_type_name("Sprite2D");
        REQUIRE(sprites.size() == 2);
        CHECK(sprites[0] == first);
        CHECK(sprites[1] == second);
    }

    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK): entity.get_element_by_id(collider_id) == collider.
    TEST_CASE("batch4347 element identifier lookup survives entity name and visibility changes") {
        Salix::Entity entity;
        auto* collider = entity.get_element<Salix::BoxCollider>();
        REQUIRE(collider != nullptr);
        const auto collider_id = collider->get_id();
        entity.set_name("Entity4347");
        entity.set_visible(false);
        CHECK(entity.get_element_by_id(collider_id) == collider);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_id().get_value() == 43474347ULL.
    TEST_CASE("batch4347 entity identifier replacement preserves mandatory element count and pointers") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        const auto count = entity.get_all_elements().size();
        entity.set_id(Salix::SimpleGuid::from_value(43474347ULL));
        CHECK(entity.get_id().get_value() == 43474347ULL);
        CHECK(entity.get_all_elements().size() == count);
        CHECK(entity.get_transform() == transform);
        CHECK(entity.get_element<Salix::BoxCollider>() == collider);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): raw->get_owner() == &entity.
    TEST_CASE("batch4347 unique sprite adoption transfers ownership exactly once") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        auto sprite = std::make_unique<Salix::Sprite2D>();
        auto* raw = sprite.get();
        entity.add_element(std::move(sprite));
        CHECK(raw->get_owner() == &entity);
        CHECK(entity.get_all_elements().size() == before + 1);
        CHECK(entity.get_element<Salix::Sprite2D>() == raw);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.is_purged().
    TEST_CASE("batch4347 simple purge keeps owned snapshot intact while blocking typed access") {
        Salix::Entity entity;
        auto* collider = entity.get_element<Salix::BoxCollider>();
        REQUIRE(collider != nullptr);
        const auto count = entity.get_all_elements().size();
        entity.simple_purge();
        CHECK(entity.is_purged());
        CHECK(entity.get_element<Salix::BoxCollider>() == collider);
        CHECK(entity.get_element_by_type_name("BoxCollider") == nullptr);
        CHECK(entity.get_all_elements().size() == count);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): probe->render_call_count == 0.
    TEST_CASE("batch4347 simple purge prevents renderable dispatch without deleting renderable element") {
        Salix::Entity entity;
        auto* probe = entity.add_element<MockRenderableElement>();
        REQUIRE(probe != nullptr);
        entity.simple_purge();
        entity.render(nullptr);
        CHECK(probe->render_call_count == 0);
        CHECK(entity.get_all_elements().size() == 3);
    }

    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK_FALSE): entity.is_visible().
    TEST_CASE("batch4347 visibility toggles preserve entity identifier and owned components") {
        Salix::Entity entity;
        const auto id = entity.get_id();
        auto* transform = entity.get_transform();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        entity.set_visible(false);
        entity.set_visible(true);
        entity.set_visible(false);
        CHECK_FALSE(entity.is_visible());
        CHECK(entity.get_id() == id);
        CHECK(entity.get_transform() == transform);
        CHECK(entity.get_element<Salix::BoxCollider>() == collider);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_id(Salix::SimpleGuid::from_value(9999994347ULL)) == nullptr.
    TEST_CASE("batch4347 missing element id lookup does not mutate owned snapshot") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements();
        CHECK(entity.get_element_by_id(Salix::SimpleGuid::from_value(9999994347ULL)) == nullptr);
        const auto after = entity.get_all_elements();
        REQUIRE(after.size() == before.size());
        CHECK(after[0] == before[0]);
        CHECK(after[1] == before[1]);
    }
}

TEST_SUITE("Salix::ecs::EntityBatch4847") {
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size() == 2.
    TEST_CASE("batch4847 mutating returned element snapshot never changes entity ownership list") {
        Salix::Entity entity;
        auto snapshot = entity.get_all_elements();
        REQUIRE(snapshot.size() == 2);
        snapshot.clear();
        CHECK(snapshot.empty());
        CHECK(entity.get_all_elements().size() == 2);
        CHECK(entity.get_transform() != nullptr);
        CHECK(entity.get_element<Salix::BoxCollider>() != nullptr);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): snapshot.size() == 1.
    TEST_CASE("batch4847 const element snapshot is independently mutable as a container copy") {
        Salix::Entity entity;
        const Salix::Entity& view = entity;
        auto snapshot = view.get_all_elements();
        REQUIRE(snapshot.size() == 2);
        snapshot.pop_back();
        CHECK(snapshot.size() == 1);
        CHECK(view.get_all_elements().size() == 2);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_name("Missing4847") == nullptr.
    TEST_CASE("batch4847 missing display name lookup leaves owned element order unchanged") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements();
        CHECK(entity.get_element_by_name("Missing4847") == nullptr);
        const auto after = entity.get_all_elements();
        REQUIRE(after.size() == before.size());
        CHECK(after[0] == before[0]);
        CHECK(after[1] == before[1]);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_type_name("MissingType4847") == nullptr.
    TEST_CASE("batch4847 missing type name lookup returns empty without changing owned element count") {
        Salix::Entity entity;
        const auto count = entity.get_all_elements().size();
        CHECK(entity.get_element_by_type_name("MissingType4847") == nullptr);
        CHECK(entity.get_elements_by_type_name("MissingType4847").empty());
        CHECK(entity.get_all_elements().size() == count);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr.
    TEST_CASE("batch4847 invalid element identifier lookup leaves mandatory components discoverable") {
        Salix::Entity entity;
        CHECK(entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr);
        CHECK(entity.get_transform() != nullptr);
        CHECK(entity.get_element<Salix::BoxCollider>() != nullptr);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_name() == value.
    TEST_CASE("batch4847 entity name preserves embedded null bytes without changing components") {
        Salix::Entity entity;
        const std::string value("Entity\0Batch4847", 16);
        auto* transform = entity.get_transform();
        entity.set_name(value);
        CHECK(entity.get_name() == value);
        CHECK(entity.get_name().size() == value.size());
        CHECK(entity.get_transform() == transform);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK_FALSE): entity.get_id().is_valid().
    TEST_CASE("batch4847 invalid entity identifier assignment preserves mandatory component identities") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        entity.set_id(Salix::SimpleGuid::invalid());
        CHECK_FALSE(entity.get_id().is_valid());
        CHECK(entity.get_transform() == transform);
        CHECK(entity.get_element<Salix::BoxCollider>() == collider);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_element_by_name("RenamedSprite4847") == sprite.
    TEST_CASE("batch4847 renamed sprite remains discoverable by type and new display name") {
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->set_name("RenamedSprite4847");
        CHECK(entity.get_element_by_name("RenamedSprite4847") == sprite);
        CHECK(entity.get_element_by_type_name("Sprite2D") == sprite);
        CHECK(entity.get_element<Salix::Sprite2D>() == sprite);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_internal(typeid(std::string)) == nullptr.
    TEST_CASE("batch4847 test-only internal type lookup returns null for unrelated RTTI without mutation") {
        Salix::Entity entity;
        const auto count = entity.get_all_elements().size();
        CHECK(entity.get_element_internal(typeid(std::string)) == nullptr);
        const Salix::Entity& view = entity;
        CHECK(view.get_element_internal(typeid(std::string)) == nullptr);
        CHECK(entity.get_all_elements().size() == count);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): after[0] == before[0].
    TEST_CASE("batch4847 simple purge preserves snapshot pointer identities while public named lookups stay blocked") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements();
        REQUIRE(before.size() == 2);
        entity.simple_purge();
        const auto after = entity.get_all_elements();
        REQUIRE(after.size() == before.size());
        CHECK(after[0] == before[0]);
        CHECK(after[1] == before[1]);
        CHECK(entity.get_element_by_name(before[0]->get_name()) == nullptr);
        CHECK(entity.get_element_by_name(before[1]->get_name()) == nullptr);
    }
}

TEST_SUITE("Salix::ecs::EntityBatch5347") {
    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK_FALSE): entity.is_purged().
    TEST_CASE("batch5347 fresh entity combines visible live root state with mandatory elements") {
        Salix::Entity entity;
        CHECK(entity.is_visible());
        CHECK_FALSE(entity.is_purged());
        CHECK(entity.get_parent() == nullptr);
        CHECK(entity.get_transform() != nullptr);
        CHECK(entity.get_element<Salix::BoxCollider>() != nullptr);
        CHECK(entity.get_all_elements().size() == 2);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_name() == "Entity5347".
    TEST_CASE("batch5347 name may be replaced and explicitly cleared without altering identity") {
        Salix::Entity entity;
        const auto id = entity.get_id();
        entity.set_name("Entity5347");
        CHECK(entity.get_name() == "Entity5347");
        entity.set_name("");
        CHECK(entity.get_name().empty());
        CHECK(entity.get_id() == id);
    }

    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (REQUIRE_FALSE): entity.is_visible().
    TEST_CASE("batch5347 visibility toggles preserve identifier and component ownership") {
        Salix::Entity entity;
        const auto id = entity.get_id();
        auto* transform = entity.get_transform();
        entity.set_visible(false);
        REQUIRE_FALSE(entity.is_visible());
        entity.set_visible(true);
        CHECK(entity.is_visible());
        CHECK(entity.get_id() == id);
        CHECK(entity.get_transform() == transform);
    }

    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK_FALSE): entity.is_visible().
    TEST_CASE("batch5347 explicit identifier replacement preserves name and visibility") {
        Salix::Entity entity;
        entity.set_name("Stable5347");
        entity.set_visible(false);
        entity.set_id(Salix::SimpleGuid::from_value(5347001ULL));
        CHECK(entity.get_id().get_value() == 5347001ULL);
        CHECK(entity.get_name() == "Stable5347");
        CHECK_FALSE(entity.is_visible());
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): snapshot.size() == 1.
    TEST_CASE("batch5347 mutable element snapshot is a container copy only") {
        Salix::Entity entity;
        auto snapshot = entity.get_all_elements();
        REQUIRE(snapshot.size() == 2);
        snapshot.erase(snapshot.begin());
        CHECK(snapshot.size() == 1);
        CHECK(entity.get_all_elements().size() == 2);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): view.get_all_elements().size() == 2.
    TEST_CASE("batch5347 const element snapshot is a container copy only") {
        Salix::Entity entity;
        const Salix::Entity& view = entity;
        auto snapshot = view.get_all_elements();
        REQUIRE(snapshot.size() == 2);
        snapshot.clear();
        CHECK(snapshot.empty());
        CHECK(view.get_all_elements().size() == 2);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK_NOTHROW): entity.add_element(static_cast<Salix::Element*>(nullptr)).
    TEST_CASE("batch5347 adding null raw element is ignored") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        CHECK_NOTHROW(entity.add_element(static_cast<Salix::Element*>(nullptr)));
        CHECK(entity.get_all_elements().size() == before);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): sprite->get_owner() == &entity.
    TEST_CASE("batch5347 added Sprite2D is owned and discoverable by concrete and type name lookup") {
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        CHECK(sprite->get_owner() == &entity);
        CHECK(entity.get_element<Salix::Sprite2D>() == sprite);
        CHECK(entity.get_element_by_type_name("Sprite2D") == sprite);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.get_element_by_type_name("Transform") == nullptr.
    TEST_CASE("batch5347 purge suppresses public element lookup without deleting owned snapshot immediately") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        entity.purge();
        REQUIRE(entity.is_purged());
        CHECK(entity.get_element_by_type_name("Transform") == nullptr);
        CHECK(entity.get_element_by_id(entity.get_transform()->get_id()) == nullptr);
        CHECK(entity.get_all_elements().size() == before);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK_FALSE): first.is_visible().
    TEST_CASE("batch5347 separate entities retain independent scalar state") {
        Salix::Entity first, second;
        first.set_name("First5347");
        first.set_visible(false);
        second.set_name("Second5347");
        CHECK(first.get_name() == "First5347");
        CHECK_FALSE(first.is_visible());
        CHECK(second.get_name() == "Second5347");
        CHECK(second.is_visible());
        CHECK(first.get_id() != second.get_id());
    }
}

TEST_SUITE("Salix::ecs::EntityBatch5747") {
    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK_FALSE): entity.is_purged().
    TEST_CASE("batch5747 fresh entity owns mandatory transform and collider") {
        Salix::Entity entity;
        CHECK(entity.is_visible());
        CHECK_FALSE(entity.is_purged());
        CHECK(entity.get_transform() != nullptr);
        CHECK(entity.get_element<Salix::BoxCollider>() != nullptr);
        CHECK(entity.get_all_elements().size() == 2);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK): entity.get_name() == name.
    TEST_CASE("batch5747 whitespace rich name preserves entity identifier") {
        Salix::Entity entity;
        const auto id = entity.get_id();
        const std::string name = "  Entity 5747\t ";
        entity.set_name(name);
        CHECK(entity.get_name() == name);
        CHECK(entity.get_id() == id);
    }

    // QA-006 teaching: Entity name, persistent GUID and runtime visibility are independent of component identity and hierarchy; assigning one field cannot rewrite a peer or its components.
    // Observable (CHECK_FALSE): entity.is_visible().
    TEST_CASE("batch5747 explicit identifier replacement preserves scalar metadata") {
        Salix::Entity entity;
        entity.set_name("Stable5747");
        entity.set_visible(false);
        entity.set_id(Salix::SimpleGuid::from_value(5747001ULL));
        CHECK(entity.get_id().get_value() == 5747001ULL);
        CHECK(entity.get_name() == "Stable5747");
        CHECK_FALSE(entity.is_visible());
    }

    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK_FALSE): entity.is_visible().
    TEST_CASE("batch5747 visibility toggles preserve mandatory component identities") {
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        auto* collider = entity.get_element<Salix::BoxCollider>();
        entity.set_visible(false);
        entity.set_visible(true);
        entity.set_visible(false);
        CHECK_FALSE(entity.is_visible());
        CHECK(entity.get_transform() == transform);
        CHECK(entity.get_element<Salix::BoxCollider>() == collider);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_all_elements().size() == 2.
    TEST_CASE("batch5747 mutable element snapshot remains container independent") {
        Salix::Entity entity;
        auto snapshot = entity.get_all_elements();
        REQUIRE(snapshot.size() == 2);
        snapshot.clear();
        CHECK(snapshot.empty());
        CHECK(entity.get_all_elements().size() == 2);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_name("Missing5747") == nullptr.
    TEST_CASE("batch5747 missing element lookups preserve owned component count") {
        Salix::Entity entity;
        const auto count = entity.get_all_elements().size();
        CHECK(entity.get_element_by_name("Missing5747") == nullptr);
        CHECK(entity.get_element_by_type_name("MissingType5747") == nullptr);
        CHECK(entity.get_elements_by_type_name("MissingType5747").empty());
        CHECK(entity.get_all_elements().size() == count);
    }

    // QA-006 teaching: Lookup uses name/type/GUID over owned elements, and enumeration returns a borrowed-pointer snapshot, not a mutable ownership container. Missing/invalid keys must not change component count.
    // Observable (CHECK): entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr.
    TEST_CASE("batch5747 invalid element identifier lookup preserves mandatory components") {
        Salix::Entity entity;
        CHECK(entity.get_element_by_id(Salix::SimpleGuid::invalid()) == nullptr);
        CHECK(entity.get_transform() != nullptr);
        CHECK(entity.get_element<Salix::BoxCollider>() != nullptr);
    }

    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): sprite->get_owner() == &entity.
    TEST_CASE("batch5747 added Sprite2D is discoverable through concrete and string lookup") {
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->set_name("Sprite5747");
        CHECK(sprite->get_owner() == &entity);
        CHECK(entity.get_element<Salix::Sprite2D>() == sprite);
        CHECK(entity.get_element_by_type_name("Sprite2D") == sprite);
        CHECK(entity.get_element_by_name("Sprite5747") == sprite);
    }

    // QA-006 teaching: Purge marks the Entity rather than immediately freeing its owned components; ordinary purge orphans children, simple_purge only flags. Flagged public lookup/update/render is suppressed until Realm maintenance.
    // Observable (CHECK): entity.get_all_elements().size() == before.size().
    TEST_CASE("batch5747 simple purge suppresses named lookup while retaining ownership snapshot") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements();
        REQUIRE(before.size() == 2);
        entity.simple_purge();
        REQUIRE(entity.is_purged());
        CHECK(entity.get_all_elements().size() == before.size());
        CHECK(entity.get_element_by_name(before[0]->get_name()) == nullptr);
        CHECK(entity.get_element_by_name(before[1]->get_name()) == nullptr);
    }

    // QA-006 teaching: Entity's visibility and purge flags gate rendering, independently of per-Element visibility. Runtime visibility does not transfer component ownership or change persistent identity.
    // Observable (CHECK_FALSE): first.is_visible().
    TEST_CASE("batch5747 separate entities retain independent names visibility and identifiers") {
        Salix::Entity first, second;
        first.set_name("First5747");
        first.set_visible(false);
        second.set_name("Second5747");
        CHECK(first.get_name() == "First5747");
        CHECK_FALSE(first.is_visible());
        CHECK(second.get_name() == "Second5747");
        CHECK(second.is_visible());
        CHECK(first.get_id() != second.get_id());
    }
}


TEST_SUITE("Salix::ecs::EntityBatch8678") {
    // QA-006 teaching: Adding a valid raw/unique Element transfers ownership to Entity and sets its borrowed owner; null insertion is ignored. A lookup result is not a second owning pointer.
    // Observable (CHECK): entity.get_all_elements().size() == before.
    TEST_CASE("batch8678 DLL side null unique element insertion preserves ownership") {
        Salix::Entity entity;
        const auto before = entity.get_all_elements().size();
        CHECK_NOTHROW(entity.add_null_unique_element_for_testing());
        CHECK(entity.get_all_elements().size() == before);
    }
}
