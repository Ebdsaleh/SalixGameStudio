// QA-006 teaching: MockIIconManager records IconInfo descriptors without loading GPU textures or opening image files.
// QA-006 teaching: Its AssetManager* is borrowed, and returned registry references remain valid only while their entries and manager survive.
#include <doctest.h>
#include <Salix/gui/IIconManager.h>
#include <Salix/gui/IconInfo.h>
#include <Tests/SalixEngine/mocking/gui/MockIIconManager.h>
#include <memory>
#include <cstdint>

TEST_SUITE("Salix::gui::IIconManagerBatch1447") {
    // QA-006 teaching: Initialization must store precisely the supplied borrowed AssetManager pointer; the fake never dereferences the sentinel or takes ownership.
    TEST_CASE("icon manager initialization stores exact asset manager pointer") {
        MockIIconManager manager;
        Salix::AssetManager* fake = reinterpret_cast<Salix::AssetManager*>(static_cast<uintptr_t>(0x1234));
        Salix::IIconManager* interface_ptr = &manager;
        interface_ptr->initialize(fake);
        CHECK(manager.get_mock_asset_manager() == fake);
        CHECK(manager.initialize_calls == 1);
    }

    // QA-006 teaching: Null asset service is intentionally accepted in mock-only tests; real image loading is not exercised here.
    TEST_CASE("icon manager initialization accepts null asset manager for isolated testing") {
        MockIIconManager manager;
        manager.initialize(nullptr);
        CHECK(manager.get_mock_asset_manager() == nullptr);
        CHECK(manager.initialize_calls == 1);
    }

    // QA-006 teaching: Registering defaults must establish an in-memory fallback path for types without a specific icon.
    TEST_CASE("icon manager default registration creates fallback descriptor") {
        MockIIconManager manager;
        manager.register_default_icons();
        CHECK(manager.register_default_calls == 1);
        CHECK(manager.get_icon_registry().count("Default") == 1);
        CHECK(manager.get_icon_by_name("Default").path == "mock/default.png");
    }

    // QA-006 teaching: Repeated default registration increments the call count but must not duplicate the Default registry entry.
    TEST_CASE("icon manager repeated default registration remains idempotent in registry size") {
        MockIIconManager manager;
        manager.register_default_icons();
        manager.register_default_icons();
        CHECK(manager.register_default_calls == 2);
        CHECK(manager.get_icon_registry().size() == 1);
    }

    // QA-006 teaching: An update inserts a type-to-path mapping and records exactly which icon name/path was requested.
    TEST_CASE("icon manager update creates named icon path in registry") {
        MockIIconManager manager;
        manager.update_icon("Camera", "icons/camera.png");
        CHECK(manager.update_calls == 1);
        CHECK(manager.last_update_name == "Camera");
        CHECK(manager.last_update_path == "icons/camera.png");
        CHECK(manager.get_icon_by_name("Camera").path == "icons/camera.png");
    }

    // QA-006 teaching: Updating an existing key must replace its descriptor rather than creating duplicate entries.
    TEST_CASE("icon manager update replaces path without adding duplicate registry key") {
        MockIIconManager manager;
        manager.update_icon("Camera", "first.png");
        manager.update_icon("Camera", "second.png");
        CHECK(manager.get_icon_registry().size() == 1);
        CHECK(manager.get_icon_by_name("Camera").path == "second.png");
    }

    // QA-006 teaching: Unknown icon lookups must use the registered Default descriptor when available, not return an invalid borrowed reference.
    TEST_CASE("icon manager missing name falls back to registered default") {
        MockIIconManager manager;
        manager.register_default_icons();
        const auto& missing = manager.get_icon_by_name("Missing");
        const auto& fallback = manager.get_icon_by_name("Default");
        CHECK(missing.path == fallback.path);
        CHECK(missing.texture_id == fallback.texture_id);
    }

    // QA-006 teaching: Entity lookup is resolved against the named Entity entry even with a null entity pointer in this fake.
    TEST_CASE("icon manager entity lookup uses entity entry when registered") {
        MockIIconManager manager;
        manager.register_default_icons();
        manager.update_icon("Entity", "icons/entity.png");
        const auto& icon = manager.get_icon_for_entity(nullptr);
        CHECK(manager.entity_lookup_calls == 1);
        CHECK(icon.path == "icons/entity.png");
    }

    // QA-006 teaching: Element lookup without a dedicated entry should return the fallback icon and record the lookup.
    TEST_CASE("icon manager element lookup falls back safely when no element icon exists") {
        MockIIconManager manager;
        manager.register_default_icons();
        const auto& icon = manager.get_icon_for_element(nullptr);
        CHECK(manager.element_lookup_calls == 1);
        CHECK(icon.path == "mock/default.png");
    }

    // QA-006 teaching: The registry getter returns the manager's live map; consumers must not use it after the manager is destroyed.
    TEST_CASE("icon manager registry reference exposes current managed descriptors") {
        MockIIconManager manager;
        manager.register_default_icons();
        manager.update_icon("Sprite2D", "icons/sprite.png");
        const auto& registry = manager.get_icon_registry();
        REQUIRE(registry.size() == 2);
        CHECK(registry.at("Sprite2D").path == "icons/sprite.png");
        CHECK(registry.at("Default").path == "mock/default.png");
    }
}

TEST_SUITE("Salix::gui::IIconManagerBatch6647") {
    // QA-006 teaching: Before defaults or updates, a new fake's registry has no implicit assets.
    TEST_CASE("batch6647 fresh registry is empty before default registration") {
        MockIIconManager manager;
        CHECK(manager.get_icon_registry().empty());
    }

    // QA-006 teaching: With no named icon and no Default entry, a stable empty IconInfo is returned instead of throwing.
    TEST_CASE("batch6647 missing icon without default returns empty descriptor") {
        MockIIconManager manager;
        const auto& icon = manager.get_icon_by_name("Missing6647");
        CHECK(icon.path.empty());
        CHECK(icon.texture_id == static_cast<ImTextureID>(0));
        CHECK(icon.size.x == doctest::Approx(16.0f));
    }

    // QA-006 teaching: An empty key remains representable in the fake; production type-name validation belongs outside this layer.
    TEST_CASE("batch6647 update with empty type name creates empty key entry") {
        MockIIconManager manager;
        manager.update_icon("", "empty-key6647.png");
        CHECK(manager.get_icon_registry().count("") == 1);
        CHECK(manager.get_icon_by_name("").path == "empty-key6647.png");
    }

    // QA-006 teaching: An empty icon path is stored literally rather than interpreted as a valid image resource.
    TEST_CASE("batch6647 update with empty path preserves named registry entry") {
        MockIIconManager manager;
        manager.update_icon("EmptyPath6647", "");
        CHECK(manager.get_icon_registry().count("EmptyPath6647") == 1);
        CHECK(manager.get_icon_by_name("EmptyPath6647").path.empty());
    }

    // QA-006 teaching: Entity lookup must still fall back when only Default is registered.
    TEST_CASE("batch6647 entity lookup uses fallback default when entity icon absent") {
        MockIIconManager manager;
        manager.register_default_icons();
        const auto& icon = manager.get_icon_for_entity(nullptr);
        CHECK(manager.entity_lookup_calls == 1);
        CHECK(icon.path == "mock/default.png");
    }

    // QA-006 teaching: An Element-specific descriptor takes precedence over Default when explicitly installed.
    TEST_CASE("batch6647 element lookup uses registered element descriptor when present") {
        MockIIconManager manager;
        manager.register_default_icons();
        manager.update_icon("Element", "element6647.png");
        const auto& icon = manager.get_icon_for_element(nullptr);
        CHECK(manager.element_lookup_calls == 1);
        CHECK(icon.path == "element6647.png");
    }

    // QA-006 teaching: Default registration must not overwrite a deliberately customized Default path.
    TEST_CASE("batch6647 default registration does not overwrite explicitly updated default") {
        MockIIconManager manager;
        manager.update_icon("Default", "custom-default6647.png");
        manager.register_default_icons();
        CHECK(manager.get_icon_by_name("Default").path == "custom-default6647.png");
    }

    // QA-006 teaching: Previously borrowed registry reference observes future updates because the map belongs to the manager.
    TEST_CASE("batch6647 registry reference observes later icon updates") {
        MockIIconManager manager;
        const auto& registry = manager.get_icon_registry();
        REQUIRE(registry.empty());
        manager.update_icon("Later6647", "later6647.png");
        CHECK(registry.size() == 1);
        CHECK(registry.at("Later6647").path == "later6647.png");
    }

    // QA-006 teaching: Repeated initialization replaces the borrowed asset service pointer and records each request.
    TEST_CASE("batch6647 repeated initialization keeps latest asset manager pointer") {
        MockIIconManager manager;
        auto* first = reinterpret_cast<Salix::AssetManager*>(static_cast<uintptr_t>(0x6647));
        auto* second = reinterpret_cast<Salix::AssetManager*>(static_cast<uintptr_t>(0x7466));
        manager.initialize(first);
        manager.initialize(second);
        CHECK(manager.initialize_calls == 2);
        CHECK(manager.get_mock_asset_manager() == second);
    }

    // QA-006 teaching: Updating an unrelated icon must not alter the existing Default descriptor.
    TEST_CASE("batch6647 unrelated icon update leaves default descriptor unchanged") {
        MockIIconManager manager;
        manager.register_default_icons();
        const std::string before = manager.get_icon_by_name("Default").path;
        manager.update_icon("Camera6647", "camera6647.png");
        CHECK(manager.get_icon_by_name("Default").path == before);
        CHECK(manager.get_icon_by_name("Camera6647").path == "camera6647.png");
    }
}
