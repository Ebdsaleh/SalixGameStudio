// QA-006: ImGuiIconManager maintains per-instance registered IconInfo values, while borrowing AssetManager for texture lookups. Batch1147IconFixture owns MockIRenderer/AssetManager and shuts asset cache down only after icon observations.
// A loaded Sprite2D may override its Entity icon with a dynamic texture ID held in a *manager-local scratch IconInfo* with empty path; this borrowed reference can change on later lookup and must not be cached indefinitely.
// Canonical icon registration has seven named entries. Missing textures or names fail/fallback without inventing GPU textures, and update_icon changes only an existing key after a successful AssetManager texture acquisition.
#include <doctest.h>
#include <Salix/gui/imgui/ImGuiIconManager.h>
#include <Salix/gui/IconInfo.h>
#include <Salix/assets/AssetManager.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Transform.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <imgui/imgui.h>
#include <string>
#include <Salix/gui/IIconManager.h>
#include <Salix/ecs/CppScript.h>

namespace {
struct Batch1147IconFixture {
    MockIRenderer renderer;
    Salix::AssetManager assets;
    Salix::ImGuiIconManager icons;

    Batch1147IconFixture() {
        assets.initialize(&renderer);
        icons.initialize(&assets);
    }

    ~Batch1147IconFixture() {
        assets.shutdown();
    }

    void register_defaults() {
        icons.register_default_icons();
    }
};
}

TEST_SUITE("Salix::gui::ImGuiIconManagerBatch1147") {
    // QA-006 teaching: Fresh manager has no icons until explicitly initialized and registered, not a hidden global default registry.
    TEST_CASE("fresh icon manager starts with an empty registry") {
        Salix::ImGuiIconManager icons;
        CHECK(icons.get_icon_registry().empty());
    }

    // QA-006 teaching: Null AssetManager prevents default texture requests and leaves registry empty without dereference.
    TEST_CASE("null AssetManager initialization leaves default registration safely disabled") {
        Salix::ImGuiIconManager icons;
        icons.initialize(nullptr);
        CHECK_NOTHROW(icons.register_default_icons());
        CHECK(icons.get_icon_registry().empty());
    }

    // QA-006 teaching: Registering defaults adds exactly seven named Editor component, lock and fallback mappings when textures load.
    TEST_CASE("default registration installs the complete canonical icon set") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        const auto& registry = fixture.icons.get_icon_registry();
        CHECK(registry.size() == 7);
        CHECK(registry.count("Entity") == 1);
        CHECK(registry.count("Camera") == 1);
        CHECK(registry.count("Transform") == 1);
        CHECK(registry.count("Sprite2D") == 1);
        CHECK(registry.count("Panel Locked") == 1);
        CHECK(registry.count("Panel Unlocked") == 1);
        CHECK(registry.count("Default") == 1);
    }

    // QA-006 teaching: Named lookup returns the registered borrowed mock texture ID and path rather than manufacturing an icon.
    TEST_CASE("named icon lookup returns registered path and mock texture identity") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        const Salix::IconInfo& camera = fixture.icons.get_icon_by_name("Camera");
        CHECK(camera.path == "Assets/Icons/Editor/Kenney/Generic/PNG/Colored/genericItem_color_039.png");
        CHECK(camera.texture_id == ImTextureID(18));
        CHECK(camera.size.x == doctest::Approx(16.0f));
        CHECK(camera.size.y == doctest::Approx(16.0f));
    }

    // QA-006 teaching: Unknown names resolve to current Default icon value without inserting a new registry key.
    TEST_CASE("unknown icon name falls back to the registered Default icon") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        const Salix::IconInfo& fallback = fixture.icons.get_icon_by_name("Batch1147 Missing Icon");
        const Salix::IconInfo& expected = fixture.icons.get_icon_by_name("Default");
        CHECK(fallback.path == expected.path);
        CHECK(fallback.texture_id == expected.texture_id);
        CHECK(fallback.size.x == doctest::Approx(expected.size.x));
        CHECK(fallback.size.y == doctest::Approx(expected.size.y));
    }

    // QA-006 teaching: A null Entity always uses absolute default fallback instead of inspecting members.
    TEST_CASE("null entity lookup returns absolute default icon") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        const Salix::IconInfo& result = fixture.icons.get_icon_for_entity(nullptr);
        const Salix::IconInfo& expected = fixture.icons.get_icon_by_name("Default");
        CHECK(result.path == expected.path);
        CHECK(result.texture_id == expected.texture_id);
        CHECK(result.size.x == doctest::Approx(expected.size.x));
        CHECK(result.size.y == doctest::Approx(expected.size.y));
    }

    // QA-006 teaching: Ordinary entity without Camera or Sprite2D uses the registered Entity icon.
    TEST_CASE("generic entity without special elements resolves to Entity icon") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        Salix::Entity entity;
        const Salix::IconInfo& result = fixture.icons.get_icon_for_entity(&entity);
        const Salix::IconInfo& expected = fixture.icons.get_icon_by_name("Entity");
        CHECK(&result == &expected);
        CHECK(result.path == expected.path);
    }

    // QA-006 teaching: A Camera component takes priority over generic Entity icon in the same owned entity.
    TEST_CASE("entity with Camera element resolves to Camera icon") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        Salix::Entity entity;
        Salix::Camera* camera = entity.add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        const Salix::IconInfo& result = fixture.icons.get_icon_for_entity(&entity);
        const Salix::IconInfo& expected = fixture.icons.get_icon_by_name("Camera");
        CHECK(&result == &expected);
        CHECK(result.path == expected.path);
    }

    // QA-006 teaching: A Sprite2D with loaded texture uses its actual texture ID as dynamic icon ahead of Camera.
    TEST_CASE("entity with loaded Sprite2D uses sprite texture as highest-priority dynamic icon") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        Salix::Entity entity;
        Salix::Sprite2D* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->load_texture(&fixture.assets, "Assets/Images/Batch1147Sprite.png");
        REQUIRE(sprite->get_texture() != nullptr);
        const Salix::IconInfo& result = fixture.icons.get_icon_for_entity(&entity);
        CHECK(result.texture_id == sprite->get_texture()->get_imgui_texture_id());
        CHECK(result.path.empty());
    }

    // QA-006 teaching: Element lookup resolves concrete class name; replacing registered icon changes its texture/path mapping safely.
    TEST_CASE("element lookup and icon update follow registry type names and preserve texture-backed mapping") {
        Batch1147IconFixture fixture;
        fixture.register_defaults();
        Salix::Entity entity;
        Salix::Transform* transform = entity.get_transform();
        REQUIRE(transform != nullptr);

        const Salix::IconInfo& before = fixture.icons.get_icon_for_element(transform);
        CHECK(before.path == "Assets/Icons/Editor/Kenney/Generic/PNG/Colored/genericItem_color_092.png");

        fixture.icons.update_icon("Transform", "Assets/Icons/Batch1147/transform-new.png");
        const Salix::IconInfo& after = fixture.icons.get_icon_for_element(transform);
        CHECK(after.path == "Assets/Icons/Batch1147/transform-new.png");
        CHECK(after.texture_id == ImTextureID(18));

        const auto size_before_missing_update = fixture.icons.get_icon_registry().size();
        fixture.icons.update_icon("Batch1147UnknownType", "Assets/Icons/never-used.png");
        CHECK(fixture.icons.get_icon_registry().size() == size_before_missing_update);
    }
}

namespace {
struct Batch1947IconFixture {
    MockIRenderer renderer;
    Salix::AssetManager assets;
    Salix::ImGuiIconManager icons;
    Batch1947IconFixture() { assets.initialize(&renderer); icons.initialize(&assets); }
    ~Batch1947IconFixture() { assets.shutdown(); }
};
}

TEST_SUITE("Salix::gui::ImGuiIconManagerBatch1947") {
    // QA-006 teaching: Without initialized icon cache, unknown lookup returns neutral default rather than throwing.
    TEST_CASE("missing name on fresh manager returns neutral default icon") {
        Salix::ImGuiIconManager icons;
        const auto& icon = icons.get_icon_by_name("Missing");
        CHECK(icon.texture_id == ImTextureID(0));
        CHECK(icon.path.empty());
        CHECK(icon.size.x == doctest::Approx(16.0f));
        CHECK(icon.size.y == doctest::Approx(16.0f));
    }

    // QA-006 teaching: Null Element on an empty manager likewise returns neutral fallback.
    TEST_CASE("null element on fresh manager returns neutral default icon") {
        Salix::ImGuiIconManager icons;
        const auto& icon = icons.get_icon_for_element(nullptr);
        CHECK(icon.texture_id == ImTextureID(0));
        CHECK(icon.path.empty());
    }

    // QA-006 teaching: Unknown Element type falls back to registered Default icon without a new registry entry.
    TEST_CASE("unregistered element type falls back to registered Default icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::CppScript script;
        const auto& icon = fixture.icons.get_icon_for_element(&script);
        const auto& fallback = fixture.icons.get_icon_by_name("Default");
        CHECK(icon.path == fallback.path);
        CHECK(icon.texture_id == fallback.texture_id);
    }

    // QA-006 teaching: Camera lookup before registration returns neutral default instead of implicit asset load.
    TEST_CASE("camera entity before default registration falls through to neutral default") {
        Batch1947IconFixture fixture;
        Salix::Entity entity;
        REQUIRE(entity.add_element<Salix::Camera>() != nullptr);
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        CHECK(icon.texture_id == ImTextureID(0));
        CHECK(icon.path.empty());
    }

    // QA-006 teaching: Repeated default registrations update existing keys in place, preserving seven-entry cardinality.
    TEST_CASE("registering default icons repeatedly replaces mappings without growing registry") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        REQUIRE(fixture.icons.get_icon_registry().size() == 7);
        fixture.icons.register_default_icons();
        CHECK(fixture.icons.get_icon_registry().size() == 7);
        CHECK(fixture.icons.get_icon_registry().count("Default") == 1);
    }

    // QA-006 teaching: If mock renderer cannot provide icon textures, failed default registration creates no fake entries.
    TEST_CASE("failed renderer loads leave default registration empty") {
        Batch1947IconFixture fixture;
        fixture.renderer.should_texture_load_fail = true;
        fixture.icons.register_default_icons();
        CHECK(fixture.icons.get_icon_registry().empty());
        const auto& fallback = fixture.icons.get_icon_by_name("Default");
        CHECK(fallback.texture_id == ImTextureID(0));
        CHECK(fallback.path.empty());
    }

    // QA-006 teaching: Failed icon update must preserve previous successful texture ID and path.
    TEST_CASE("failed update of existing icon preserves old mapping") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const std::string old_path = fixture.icons.get_icon_by_name("Camera").path;
        fixture.renderer.should_texture_load_fail = true;
        fixture.icons.update_icon("Camera", "Assets/Icons/Batch1947/missing-camera.png");
        CHECK(fixture.icons.get_icon_by_name("Camera").path == old_path);
    }

    // QA-006 teaching: Successful update of an existing key replaces its path and texture ID together.
    TEST_CASE("successful update of existing icon replaces path and texture identity") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Camera", "Assets/Icons/Batch1947/camera-new.png");
        const auto& icon = fixture.icons.get_icon_by_name("Camera");
        CHECK(icon.path == "Assets/Icons/Batch1947/camera-new.png");
        CHECK(icon.texture_id == ImTextureID(18));
    }

    // QA-006 teaching: Textureless Sprite2D does not block fallback to Camera icon when both components are present.
    TEST_CASE("sprite without texture falls through to camera icon when entity also has camera") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        REQUIRE(entity.add_element<Salix::Sprite2D>() != nullptr);
        REQUIRE(entity.add_element<Salix::Camera>() != nullptr);
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        const auto& camera = fixture.icons.get_icon_by_name("Camera");
        CHECK(&icon == &camera);
    }

    // QA-006 teaching: IIconManager virtual dispatch exposes same registry and fallback behavior as concrete methods.
    TEST_CASE("icon manager virtual interface dispatches registry and fallback lookup") {
        Batch1947IconFixture fixture;
        Salix::IIconManager* icons = &fixture.icons;
        icons->register_default_icons();
        CHECK(icons->get_icon_registry().size() == 7);
        const auto& missing = icons->get_icon_by_name("NeverRegistered");
        const auto& fallback = icons->get_icon_by_name("Default");
        CHECK(missing.texture_id == fallback.texture_id);
        CHECK(missing.path == fallback.path);
    }
}

TEST_SUITE("Salix::gui::ImGuiIconManagerBatch2447") {
    // QA-006 teaching: Registry reference stays stable across successful value replacements; caller must still respect lifetime.
    TEST_CASE("batch2447 registry reference remains stable across successful icon updates") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto* registry = &fixture.icons.get_icon_registry();
        fixture.icons.update_icon("Camera", "Assets/Icons/Batch2447/camera.png");
        CHECK(&fixture.icons.get_icon_registry() == registry);
        CHECK(registry->at("Camera").path == "Assets/Icons/Batch2447/camera.png");
    }

    // QA-006 teaching: Transform Element resolves exactly the Transform named icon, not Entity fallback.
    TEST_CASE("batch2447 transform element lookup returns registered transform icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        Salix::Transform* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        const auto& icon = fixture.icons.get_icon_for_element(transform);
        CHECK(icon.path == "Assets/Icons/Editor/Kenney/Generic/PNG/Colored/genericItem_color_092.png");
    }

    // QA-006 teaching: Camera Element resolves the registered Camera icon by class name.
    TEST_CASE("batch2447 camera element lookup returns registered camera icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Camera camera;
        const auto& icon = fixture.icons.get_icon_for_element(&camera);
        CHECK(icon.path == "Assets/Icons/Editor/Kenney/Generic/PNG/Colored/genericItem_color_039.png");
    }

    // QA-006 teaching: Sprite2D Element uses registered Sprite2D icon even when it has no loaded texture itself.
    TEST_CASE("batch2447 sprite element lookup uses registered Sprite2D icon without requiring texture") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Sprite2D sprite;
        const auto& icon = fixture.icons.get_icon_for_element(&sprite);
        CHECK(icon.path == "Assets/Icons/Editor/Kenney/Generic/PNG/Colored/genericItem_color_031.png");
    }

    // QA-006 teaching: Updating Panel Locked path must not affect Panel Unlocked or other icon mappings.
    TEST_CASE("batch2447 updating panel locked mapping replaces only that registry path") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto camera_before = fixture.icons.get_icon_by_name("Camera").path;
        fixture.icons.update_icon("Panel Locked", "Assets/Icons/Batch2447/locked.png");
        CHECK(fixture.icons.get_icon_by_name("Panel Locked").path == "Assets/Icons/Batch2447/locked.png");
        CHECK(fixture.icons.get_icon_by_name("Camera").path == camera_before);
    }

    // QA-006 teaching: Unknown key cannot be introduced via update_icon; registry and prior values stay unchanged.
    TEST_CASE("batch2447 unknown icon update leaves registry size and contents unchanged") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto before = fixture.icons.get_icon_registry();
        fixture.icons.update_icon("NeverRegistered2447", "Assets/Icons/Batch2447/unused.png");
        CHECK(fixture.icons.get_icon_registry().size() == before.size());
        CHECK(fixture.icons.get_icon_registry().count("NeverRegistered2447") == 0);
        CHECK(fixture.icons.get_icon_by_name("Entity").path == before.at("Entity").path);
    }

    // QA-006 teaching: Failed update of Default fallback cannot replace its cached successful value.
    TEST_CASE("batch2447 failed default icon update preserves fallback value") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto before = fixture.icons.get_icon_by_name("Default");
        fixture.renderer.should_texture_load_fail = true;
        fixture.icons.update_icon("Default", "Assets/Icons/Batch2447/missing-default.png");
        const auto& fallback = fixture.icons.get_icon_by_name("Missing2447");
        CHECK(fixture.icons.get_icon_by_name("Default").path == before.path);
        CHECK(fallback.path == before.path);
        CHECK(fallback.texture_id == before.texture_id);
    }

    // QA-006 teaching: Null Entity after registration returns a value matching the stored Default entry.
    TEST_CASE("batch2447 null entity after default registration returns copied default fallback values") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto& result = fixture.icons.get_icon_for_entity(nullptr);
        const auto& registered = fixture.icons.get_icon_by_name("Default");
        CHECK(result.path == registered.path);
        CHECK(result.texture_id == registered.texture_id);
        CHECK(result.size.x == doctest::Approx(registered.size.x));
        CHECK(result.size.y == doctest::Approx(registered.size.y));
    }

    // QA-006 teaching: Calling initialize(nullptr) after valid AssetManager cannot erase the working service binding.
    TEST_CASE("batch2447 rejected null reinitialization does not discard prior usable asset manager") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.initialize(nullptr);
        fixture.icons.update_icon("Camera", "Assets/Icons/Batch2447/still-usable.png");
        CHECK(fixture.icons.get_icon_by_name("Camera").path == "Assets/Icons/Batch2447/still-usable.png");
    }

    // QA-006 teaching: Two icon managers hold independent registries and update state even if sharing mock resources.
    TEST_CASE("batch2447 separate icon managers keep independent registries and updates") {
        Batch1947IconFixture first;
        Batch1947IconFixture second;
        first.icons.register_default_icons();
        second.icons.register_default_icons();
        first.icons.update_icon("Camera", "Assets/Icons/Batch2447/first-camera.png");
        CHECK(first.icons.get_icon_by_name("Camera").path == "Assets/Icons/Batch2447/first-camera.png");
        CHECK(second.icons.get_icon_by_name("Camera").path != "Assets/Icons/Batch2447/first-camera.png");
    }
}
TEST_SUITE("Salix::gui::ImGuiIconManagerBatch3447") {
    // QA-006 teaching: A successful Default update takes effect immediately for unknown-name lookups.
    TEST_CASE("batch3447 successful Default update immediately changes unknown-name fallback") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-new.png");
        const auto& registered = fixture.icons.get_icon_by_name("Default");
        const auto& fallback = fixture.icons.get_icon_by_name("Missing3447");
        CHECK(registered.path == "Assets/Icons/Batch3447/default-new.png");
        CHECK(fallback.path == registered.path);
        CHECK(fallback.texture_id == registered.texture_id);
    }

    // QA-006 teaching: Null Entity fallback must use the latest updated Default value.
    TEST_CASE("batch3447 null entity follows the latest successful Default update") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-entity.png");
        const auto& icon = fixture.icons.get_icon_for_entity(nullptr);
        CHECK(icon.path == "Assets/Icons/Batch3447/default-entity.png");
        CHECK(icon.texture_id == fixture.icons.get_icon_by_name("Default").texture_id);
    }

    // QA-006 teaching: Null Element fallback must also track latest Default update.
    TEST_CASE("batch3447 null element follows the latest successful Default update") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-element.png");
        const auto& icon = fixture.icons.get_icon_for_element(nullptr);
        CHECK(icon.path == "Assets/Icons/Batch3447/default-element.png");
        CHECK(icon.texture_id == fixture.icons.get_icon_by_name("Default").texture_id);
    }

    // QA-006 teaching: Unregistered Element type resolves current Default instead of an obsolete cached fallback.
    TEST_CASE("batch3447 unregistered element type follows the latest Default update") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-script.png");
        Salix::CppScript script;
        const auto& icon = fixture.icons.get_icon_for_element(&script);
        CHECK(icon.path == "Assets/Icons/Batch3447/default-script.png");
        CHECK(icon.texture_id == fixture.icons.get_icon_by_name("Default").texture_id);
    }

    // QA-006 teaching: Default icon's other metadata, including size, survives replacement as intended.
    TEST_CASE("batch3447 successful Default update preserves fallback icon size metadata") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto before = fixture.icons.get_icon_by_name("Default");
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-size.png");
        const auto& after = fixture.icons.get_icon_by_name("MissingSize3447");
        CHECK(after.size.x == doctest::Approx(before.size.x));
        CHECK(after.size.y == doctest::Approx(before.size.y));
        CHECK(after.path == "Assets/Icons/Batch3447/default-size.png");
    }

    // QA-006 teaching: Changing any nondefault icon cannot mutate cached Default fallback.
    TEST_CASE("batch3447 updating nondefault icon never changes current fallback mapping") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto fallback_before = fixture.icons.get_icon_by_name("Default");
        fixture.icons.update_icon("Camera", "Assets/Icons/Batch3447/camera-only.png");
        const auto& fallback_after = fixture.icons.get_icon_by_name("MissingCamera3447");
        CHECK(fallback_after.path == fallback_before.path);
        CHECK(fallback_after.texture_id == fallback_before.texture_id);
        CHECK(fixture.icons.get_icon_by_name("Camera").path == "Assets/Icons/Batch3447/camera-only.png");
    }

    // QA-006 teaching: Two successful Default updates leave only most recent fallback mapping observable.
    TEST_CASE("batch3447 two successful Default updates expose only the latest fallback") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-first.png");
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-second.png");
        CHECK(fixture.icons.get_icon_by_name("Default").path == "Assets/Icons/Batch3447/default-second.png");
        CHECK(fixture.icons.get_icon_by_name("MissingLatest3447").path == "Assets/Icons/Batch3447/default-second.png");
    }

    // QA-006 teaching: Re-registering defaults restores canonical paths including Default after custom override.
    TEST_CASE("batch3447 default registration after override restores canonical fallback path") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-override.png");
        fixture.icons.register_default_icons();
        const std::string canonical = "Assets/Icons/Editor/Kenney/Generic/PNG/Colored/genericItem_color_153.png";
        CHECK(fixture.icons.get_icon_by_name("Default").path == canonical);
        CHECK(fixture.icons.get_icon_by_name("MissingCanonical3447").path == canonical);
    }

    // QA-006 teaching: Successful updates replace existing mappings, never increase canonical registry cardinality.
    TEST_CASE("batch3447 successful updates never grow the canonical registry") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        REQUIRE(fixture.icons.get_icon_registry().size() == 7);
        fixture.icons.update_icon("Default", "Assets/Icons/Batch3447/default-registry.png");
        fixture.icons.update_icon("Camera", "Assets/Icons/Batch3447/camera-registry.png");
        fixture.icons.update_icon("Transform", "Assets/Icons/Batch3447/transform-registry.png");
        CHECK(fixture.icons.get_icon_registry().size() == 7);
    }

    // QA-006 teaching: Separate managers can update their Default fallbacks without sharing scratch/cached records.
    TEST_CASE("batch3447 separate managers keep independently updated Default fallbacks") {
        Batch1947IconFixture first;
        Batch1947IconFixture second;
        first.icons.register_default_icons();
        second.icons.register_default_icons();
        first.icons.update_icon("Default", "Assets/Icons/Batch3447/first-default.png");
        CHECK(first.icons.get_icon_by_name("Missing3447").path == "Assets/Icons/Batch3447/first-default.png");
        CHECK(second.icons.get_icon_by_name("Missing3447").path != "Assets/Icons/Batch3447/first-default.png");
    }
}
TEST_SUITE("Salix::gui::ImGuiIconManagerBatch3847") {
    // QA-006 teaching: Generic Entity lookup uses registered Entity mapping after initialization.
    TEST_CASE("batch3847 generic entity resolves canonical Entity icon after default registration") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        CHECK(icon.path == fixture.icons.get_icon_by_name("Entity").path);
        CHECK(icon.texture_id == fixture.icons.get_icon_by_name("Entity").texture_id);
    }

    // QA-006 teaching: Camera Entity lookup chooses Camera before the generic Entity fallback.
    TEST_CASE("batch3847 camera entity resolves canonical Camera icon after default registration") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        REQUIRE(entity.add_element<Salix::Camera>() != nullptr);
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        CHECK(icon.path == fixture.icons.get_icon_by_name("Camera").path);
        CHECK(icon.texture_id == fixture.icons.get_icon_by_name("Camera").texture_id);
    }

    // QA-006 teaching: Textured Sprite2D entity uses dynamic borrowed texture ID with intentionally empty path.
    TEST_CASE("batch3847 textured sprite entity exposes runtime texture identity with established empty path") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->load_texture(&fixture.assets, "Assets/Icons/Batch3847/runtime-sprite.png");
        REQUIRE(sprite->get_texture() != nullptr);
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        CHECK(icon.texture_id == sprite->get_texture()->get_imgui_texture_id());
        CHECK(icon.path.empty());
    }

    // QA-006 teaching: Textured Sprite2D on same Entity takes priority over its Camera icon.
    TEST_CASE("batch3847 textured sprite takes priority over Camera icon on same entity") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        REQUIRE(entity.add_element<Salix::Camera>() != nullptr);
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->load_texture(&fixture.assets, "Assets/Icons/Batch3847/priority.png");
        REQUIRE(sprite->get_texture() != nullptr);
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        CHECK(icon.texture_id == sprite->get_texture()->get_imgui_texture_id());
        CHECK(icon.path.empty());
        CHECK(icon.texture_id != ImTextureID(0));
    }

    // QA-006 teaching: Each manager owns its own dynamic-icon scratch value so two managers cannot overwrite one another.
    TEST_CASE("batch3847 separate managers retain independent dynamic sprite icon scratch values") {
        Batch1947IconFixture first;
        Batch1947IconFixture second;
        Salix::Entity first_entity;
        Salix::Entity second_entity;
        auto* first_sprite = first_entity.add_element<Salix::Sprite2D>();
        auto* second_sprite = second_entity.add_element<Salix::Sprite2D>();
        REQUIRE(first_sprite != nullptr);
        REQUIRE(second_sprite != nullptr);
        first_sprite->load_texture(&first.assets, "Assets/Icons/Batch3847/first.png");
        second_sprite->load_texture(&second.assets, "Assets/Icons/Batch3847/second.png");
        const auto& first_icon = first.icons.get_icon_for_entity(&first_entity);
        const auto first_texture = first_icon.texture_id;
        const auto& second_icon = second.icons.get_icon_for_entity(&second_entity);
        CHECK(&first_icon != &second_icon);
        CHECK(first_icon.texture_id == first_texture);
        CHECK(first_icon.path.empty());
        CHECK(second_icon.path.empty());
    }

    // QA-006 teaching: Dynamic sprite lookup does not insert a new texture-specific key into canonical icon registry.
    TEST_CASE("batch3847 dynamic sprite lookup never grows canonical icon registry") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto size_before = fixture.icons.get_icon_registry().size();
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->load_texture(&fixture.assets, "Assets/Icons/Batch3847/no-registry-growth.png");
        REQUIRE(sprite->get_texture() != nullptr);
        fixture.icons.get_icon_for_entity(&entity);
        CHECK(fixture.icons.get_icon_registry().size() == size_before);
    }

    // QA-006 teaching: Changing an existing icon path does not change number of registered names.
    TEST_CASE("batch3847 updating existing icon with new path preserves registry cardinality") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto size_before = fixture.icons.get_icon_registry().size();
        fixture.icons.update_icon("Entity", "Assets/Icons/Batch3847/entity-new.png");
        CHECK(fixture.icons.get_icon_registry().size() == size_before);
        CHECK(fixture.icons.get_icon_by_name("Entity").path == "Assets/Icons/Batch3847/entity-new.png");
    }

    // QA-006 teaching: A failed nondefault update preserves both the target mapping and independent Default fallback.
    TEST_CASE("batch3847 failed nondefault update preserves both target and fallback icons") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto entity_before = fixture.icons.get_icon_by_name("Entity");
        const auto default_before = fixture.icons.get_icon_by_name("Default");
        fixture.renderer.should_texture_load_fail = true;
        fixture.icons.update_icon("Entity", "Assets/Icons/Batch3847/missing.png");
        CHECK(fixture.icons.get_icon_by_name("Entity").path == entity_before.path);
        CHECK(fixture.icons.get_icon_by_name("Entity").texture_id == entity_before.texture_id);
        CHECK(fixture.icons.get_icon_by_name("Default").path == default_before.path);
        CHECK(fixture.icons.get_icon_by_name("Default").texture_id == default_before.texture_id);
    }

    // QA-006 teaching: Repeated registration restores canonical fallback and exactly seven entries.
    TEST_CASE("batch3847 repeated default registration keeps canonical registry size and fallback path") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        REQUIRE(fixture.icons.get_icon_registry().size() == 7);
        fixture.icons.register_default_icons();
        CHECK(fixture.icons.get_icon_registry().size() == 7);
        CHECK(fixture.icons.get_icon_by_name("Missing3847").path ==
            "Assets/Icons/Editor/Kenney/Generic/PNG/Colored/genericItem_color_153.png");
    }

    // QA-006 teaching: Null initialize with unknown update on fresh manager must fail without dereferencing AssetManager.
    TEST_CASE("batch3847 fresh null initialized manager rejects unknown update without dereference") {
        Salix::ImGuiIconManager icons;
        icons.initialize(nullptr);
        CHECK_NOTHROW(icons.update_icon("Unknown3847", "unused3847.png"));
        CHECK(icons.get_icon_registry().empty());
        const auto& fallback = icons.get_icon_by_name("Missing3847");
        CHECK(fallback.texture_id == ImTextureID(0));
        CHECK(fallback.path.empty());
    }
}

TEST_SUITE("Salix::gui::ImGuiIconManagerBatch4447") {
    // QA-006 teaching: Registry reference remains a stable manager-owned container across registration/replacement.
    TEST_CASE("batch4447 registry reference remains stable across default registration and update") {
        Batch1947IconFixture fixture;
        const auto* registry = &fixture.icons.get_icon_registry();
        fixture.icons.register_default_icons();
        CHECK(&fixture.icons.get_icon_registry() == registry);
        fixture.icons.update_icon("Entity", "Assets/Icons/Batch4447/entity.png");
        CHECK(&fixture.icons.get_icon_registry() == registry);
    }

    // QA-006 teaching: Panel Locked and Panel Unlocked icon keys must remain distinct.
    TEST_CASE("batch4447 panel lock icons remain distinct canonical registrations") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto& locked = fixture.icons.get_icon_by_name("Panel Locked");
        const auto& unlocked = fixture.icons.get_icon_by_name("Panel Unlocked");
        CHECK_FALSE(locked.path.empty());
        CHECK_FALSE(unlocked.path.empty());
        CHECK(locked.path != unlocked.path);
    }

    // QA-006 teaching: Transform component lookup returns precisely its registered Transform texture path.
    TEST_CASE("batch4447 transform element resolves exact registered Transform icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        auto* transform = entity.get_transform();
        REQUIRE(transform != nullptr);
        const auto& icon = fixture.icons.get_icon_for_element(transform);
        const auto& expected = fixture.icons.get_icon_by_name("Transform");
        CHECK(icon.path == expected.path);
        CHECK(icon.texture_id == expected.texture_id);
    }

    // QA-006 teaching: Textureless Sprite2D element still resolves class-specific registry icon by name.
    TEST_CASE("batch4447 sprite element resolves registered Sprite2D icon without runtime texture") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Sprite2D sprite;
        const auto& icon = fixture.icons.get_icon_for_element(&sprite);
        const auto& expected = fixture.icons.get_icon_by_name("Sprite2D");
        CHECK(icon.path == expected.path);
        CHECK(icon.texture_id == expected.texture_id);
    }

    // QA-006 teaching: Camera element lookup returns Camera entry, not Entity by owner.
    TEST_CASE("batch4447 camera element resolves exact registered Camera icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Camera camera;
        const auto& icon = fixture.icons.get_icon_for_element(&camera);
        const auto& expected = fixture.icons.get_icon_by_name("Camera");
        CHECK(icon.path == expected.path);
        CHECK(icon.texture_id == expected.texture_id);
    }

    // QA-006 teaching: Unregistered CppScript Element uses current Default fallback rather than creating a script icon.
    TEST_CASE("batch4447 unregistered CppScript element resolves current Default fallback") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch4447/fallback.png");
        Salix::CppScript script;
        const auto& icon = fixture.icons.get_icon_for_element(&script);
        CHECK(icon.path == "Assets/Icons/Batch4447/fallback.png");
    }

    // QA-006 teaching: A failed Default update cannot alter cached fallback identity.
    TEST_CASE("batch4447 failed Default update preserves existing fallback identity") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto before = fixture.icons.get_icon_by_name("Default");
        fixture.renderer.should_texture_load_fail = true;
        fixture.icons.update_icon("Default", "Assets/Icons/Batch4447/fail-default.png");
        const auto& after = fixture.icons.get_icon_by_name("Missing4447");
        CHECK(after.path == before.path);
        CHECK(after.texture_id == before.texture_id);
    }

    // QA-006 teaching: An unknown icon update must not disturb any existing canonical entries.
    TEST_CASE("batch4447 unknown update leaves every canonical registry entry intact") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto before = fixture.icons.get_icon_registry();
        fixture.icons.update_icon("Unknown4447", "Assets/Icons/Batch4447/unused.png");
        const auto& after = fixture.icons.get_icon_registry();
        REQUIRE(after.size() == before.size());
        for (const auto& [name, info] : before) {
            REQUIRE(after.count(name) == 1);
            CHECK(after.at(name).path == info.path);
            CHECK(after.at(name).texture_id == info.texture_id);
        }
    }

    // QA-006 teaching: Dynamic sprite icon lookup reuses a manager-local scratch object; callers should not retain it past later lookups.
    TEST_CASE("batch4447 dynamic sprite lookups reuse manager local scratch object") {
        Batch1947IconFixture fixture;
        Salix::Entity first_entity, second_entity;
        auto* first = first_entity.add_element<Salix::Sprite2D>();
        auto* second = second_entity.add_element<Salix::Sprite2D>();
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        first->load_texture(&fixture.assets, "Assets/Icons/Batch4447/first.png");
        second->load_texture(&fixture.assets, "Assets/Icons/Batch4447/second.png");
        REQUIRE(first->get_texture() != nullptr); REQUIRE(second->get_texture() != nullptr);
        const auto* first_ref = &fixture.icons.get_icon_for_entity(&first_entity);
        const auto* second_ref = &fixture.icons.get_icon_for_entity(&second_entity);
        CHECK(first_ref == second_ref);
        CHECK(second_ref->texture_id == second->get_texture()->get_imgui_texture_id());
    }

    // QA-006 teaching: Repeating a dynamic sprite lookup keeps path blank and updates only runtime texture identity.
    TEST_CASE("batch4447 repeated dynamic sprite lookup keeps scratch path empty") {
        Batch1947IconFixture fixture;
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->load_texture(&fixture.assets, "Assets/Icons/Batch4447/runtime.png");
        REQUIRE(sprite->get_texture() != nullptr);
        const auto& first = fixture.icons.get_icon_for_entity(&entity);
        CHECK(first.path.empty());
        const auto& second = fixture.icons.get_icon_for_entity(&entity);
        CHECK(second.path.empty());
        CHECK(second.texture_id == sprite->get_texture()->get_imgui_texture_id());
    }
}

TEST_SUITE("Salix::gui::ImGuiIconManagerBatch4947") {
    // QA-006 teaching: Null Entity fallback is equal to current Default registry entry after registration.
    TEST_CASE("batch4947 null entity after default registration matches current Default fallback value") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto& fallback = fixture.icons.get_icon_by_name("Default");
        const auto& icon = fixture.icons.get_icon_for_entity(nullptr);
        CHECK(icon.path == fallback.path);
        CHECK(icon.texture_id == fallback.texture_id);
    }

    // QA-006 teaching: Null Element follows most recent Default update, not original built-in mapping.
    TEST_CASE("batch4947 null element follows updated Default fallback mapping") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch4947/default-null.png");
        const auto& icon = fixture.icons.get_icon_for_element(nullptr);
        CHECK(icon.path == "Assets/Icons/Batch4947/default-null.png");
        CHECK(icon.texture_id == fixture.icons.get_icon_by_name("Default").texture_id);
    }

    // QA-006 teaching: Generic Entity with no special drawable components resolves Entity icon.
    TEST_CASE("batch4947 generic entity without special components resolves registered Entity icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        const auto& expected = fixture.icons.get_icon_by_name("Entity");
        CHECK(&icon == &expected);
    }

    // QA-006 teaching: Camera component ranks above generic Entity fallback during lookup.
    TEST_CASE("batch4947 camera entity resolves Camera icon instead of generic Entity icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        REQUIRE(entity.add_element<Salix::Camera>() != nullptr);
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        const auto& camera = fixture.icons.get_icon_by_name("Camera");
        const auto& generic = fixture.icons.get_icon_by_name("Entity");
        CHECK(&icon == &camera);
        CHECK(&icon != &generic);
    }

    // QA-006 teaching: Sprite2D without texture or Camera falls back to Entity mapping, not dynamic scratch value.
    TEST_CASE("batch4947 textureless sprite without camera falls through to Entity icon") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        REQUIRE(sprite->get_texture() == nullptr);
        const auto& icon = fixture.icons.get_icon_for_entity(&entity);
        CHECK(&icon == &fixture.icons.get_icon_by_name("Entity"));
    }

    // QA-006 teaching: Dynamic sprite resolution must not modify the cached Default fallback data.
    TEST_CASE("batch4947 dynamic sprite lookup leaves current Default fallback unchanged") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch4947/default-stable.png");
        const auto default_before = fixture.icons.get_icon_by_name("Default");
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->load_texture(&fixture.assets, "Assets/Icons/Batch4947/runtime.png");
        REQUIRE(sprite->get_texture() != nullptr);
        const auto& dynamic = fixture.icons.get_icon_for_entity(&entity);
        CHECK(dynamic.path.empty());
        const auto& default_after = fixture.icons.get_icon_by_name("Default");
        CHECK(default_after.path == default_before.path);
        CHECK(default_after.texture_id == default_before.texture_id);
    }

    // QA-006 teaching: Updating Default must be visible on repeated missing-name queries without insertion.
    TEST_CASE("batch4947 updated Default icon becomes fallback for repeated unknown name lookups") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        fixture.icons.update_icon("Default", "Assets/Icons/Batch4947/repeated-default.png");
        const auto* first = &fixture.icons.get_icon_by_name("UnknownA4947");
        const auto* second = &fixture.icons.get_icon_by_name("UnknownB4947");
        const auto& fallback = fixture.icons.get_icon_by_name("Default");
        CHECK(first == second);
        CHECK(first->path == fallback.path);
        CHECK(first->texture_id == fallback.texture_id);
        CHECK(first->path == "Assets/Icons/Batch4947/repeated-default.png");
    }

    // QA-006 teaching: Reinitialization with a different AssetManager changes future texture source for updates.
    TEST_CASE("batch4947 reinitializing manager redirects later icon update to replacement AssetManager") {
        MockIRenderer first_renderer;
        MockIRenderer second_renderer;
        Salix::AssetManager first_assets;
        Salix::AssetManager second_assets;
        Salix::ImGuiIconManager icons;
        first_assets.initialize(&first_renderer);
        second_assets.initialize(&second_renderer);
        icons.initialize(&first_assets);
        icons.register_default_icons();
        REQUIRE(first_renderer.load_texture_calls == 7);
        REQUIRE(second_renderer.load_texture_calls == 0);
        icons.initialize(&second_assets);
        icons.update_icon("Entity", "Assets/Icons/Batch4947/reinitialized.png");
        CHECK(first_renderer.load_texture_calls == 7);
        CHECK(second_renderer.load_texture_calls == 1);
        CHECK(icons.get_icon_by_name("Entity").path == "Assets/Icons/Batch4947/reinitialized.png");
    }

    // QA-006 teaching: If replacement AssetManager cannot load texture, previous icon mapping stays intact.
    TEST_CASE("batch4947 failed update through replacement AssetManager preserves old icon mapping") {
        MockIRenderer first_renderer;
        MockIRenderer second_renderer;
        Salix::AssetManager first_assets;
        Salix::AssetManager second_assets;
        Salix::ImGuiIconManager icons;
        first_assets.initialize(&first_renderer);
        second_assets.initialize(&second_renderer);
        icons.initialize(&first_assets);
        icons.register_default_icons();
        const auto before = icons.get_icon_by_name("Camera");
        second_renderer.should_texture_load_fail = true;
        icons.initialize(&second_assets);
        icons.update_icon("Camera", "Assets/Icons/Batch4947/fail.png");
        CHECK(second_renderer.load_texture_calls == 1);
        CHECK(icons.get_icon_by_name("Camera").path == before.path);
        CHECK(icons.get_icon_by_name("Camera").texture_id == before.texture_id);
    }

    // QA-006 teaching: Unknown-name lookups are pure reads with no growth of canonical registry.
    TEST_CASE("batch4947 unknown lookups never insert entries into canonical registry") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto size_before = fixture.icons.get_icon_registry().size();
        fixture.icons.get_icon_by_name("UnknownOne4947");
        fixture.icons.get_icon_by_name("UnknownTwo4947");
        fixture.icons.get_icon_by_name("");
        CHECK(fixture.icons.get_icon_registry().size() == size_before);
    }
}

TEST_SUITE("Salix::gui::ImGuiIconManagerBatch5647") {
    // QA-006 teaching: Fresh manager missing lookup returns neutral fallback and does not create entries.
    TEST_CASE("batch5647 unknown lookup on fresh manager returns neutral fallback without insertion") {
        Salix::ImGuiIconManager icons;
        const auto size_before = icons.get_icon_registry().size();
        const auto& icon = icons.get_icon_by_name("Unknown5647");
        CHECK(icon.texture_id == ImTextureID(0));
        CHECK(icon.path.empty());
        CHECK(icons.get_icon_registry().size() == size_before);
    }

    // QA-006 teaching: Null service initialization cannot register icon assets.
    TEST_CASE("batch5647 null initialization keeps default registration disabled") {
        Salix::ImGuiIconManager icons;
        icons.initialize(nullptr);
        CHECK_NOTHROW(icons.register_default_icons());
        CHECK(icons.get_icon_registry().empty());
    }

    // QA-006 teaching: Canonical names remain seven after successful default registration.
    TEST_CASE("batch5647 canonical default registration remains exactly seven entries") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto& registry = fixture.icons.get_icon_registry();
        CHECK(registry.size() == 7);
        CHECK(registry.count("Entity") == 1);
        CHECK(registry.count("Camera") == 1);
        CHECK(registry.count("Transform") == 1);
        CHECK(registry.count("Sprite2D") == 1);
        CHECK(registry.count("Default") == 1);
    }

    // QA-006 teaching: Repeated default registration replaces values but cannot duplicate names.
    TEST_CASE("batch5647 repeated default registration replaces mappings without growing registry") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        REQUIRE(fixture.icons.get_icon_registry().size() == 7);
        fixture.icons.register_default_icons();
        CHECK(fixture.icons.get_icon_registry().size() == 7);
    }

    // QA-006 teaching: Successful update of Entity icon must not modify Camera mapping.
    TEST_CASE("batch5647 successful entity icon update leaves camera mapping unchanged") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto camera_before = fixture.icons.get_icon_by_name("Camera");
        fixture.icons.update_icon("Entity", "Assets/Icons/Batch5647/entity.png");
        CHECK(fixture.icons.get_icon_by_name("Entity").path == "Assets/Icons/Batch5647/entity.png");
        CHECK(fixture.icons.get_icon_by_name("Camera").path == camera_before.path);
        CHECK(fixture.icons.get_icon_by_name("Camera").texture_id == camera_before.texture_id);
    }

    // QA-006 teaching: Failed path update leaves last valid IconInfo untouched.
    TEST_CASE("batch5647 failed icon update preserves previous mapping") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        const auto before = fixture.icons.get_icon_by_name("Transform");
        fixture.renderer.should_texture_load_fail = true;
        fixture.icons.update_icon("Transform", "Assets/Icons/Batch5647/fail.png");
        CHECK(fixture.icons.get_icon_by_name("Transform").path == before.path);
        CHECK(fixture.icons.get_icon_by_name("Transform").texture_id == before.texture_id);
    }

    // QA-006 teaching: Generic entity returns current registered Entity icon value.
    TEST_CASE("batch5647 generic entity resolves entity registry mapping") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        const auto& result = fixture.icons.get_icon_for_entity(&entity);
        CHECK(&result == &fixture.icons.get_icon_by_name("Entity"));
    }

    // QA-006 teaching: Camera entity resolves its Camera mapping before generic fallback.
    TEST_CASE("batch5647 camera entity resolves camera mapping before generic fallback") {
        Batch1947IconFixture fixture;
        fixture.icons.register_default_icons();
        Salix::Entity entity;
        REQUIRE(entity.add_element<Salix::Camera>() != nullptr);
        const auto& result = fixture.icons.get_icon_for_entity(&entity);
        CHECK(&result == &fixture.icons.get_icon_by_name("Camera"));
    }

    // QA-006 teaching: Loaded sprite yields manager-local dynamic texture ID with empty source path.
    TEST_CASE("batch5647 loaded sprite entity yields manager local dynamic icon with empty path") {
        Batch1947IconFixture fixture;
        Salix::Entity entity;
        auto* sprite = entity.add_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        sprite->load_texture(&fixture.assets, "Assets/Icons/Batch5647/runtime.png");
        REQUIRE(sprite->get_texture() != nullptr);
        const auto& result = fixture.icons.get_icon_for_entity(&entity);
        CHECK(result.path.empty());
        CHECK(result.texture_id == sprite->get_texture()->get_imgui_texture_id());
    }

    // QA-006 teaching: Two independent managers own separate dynamic scratch records and cannot mutate one another's references.
    TEST_CASE("batch5647 separate icon managers own distinct dynamic sprite scratch records") {
        Batch1947IconFixture first_fixture;
        Batch1947IconFixture second_fixture;
        Salix::Entity first_entity, second_entity;
        auto* first_sprite = first_entity.add_element<Salix::Sprite2D>();
        auto* second_sprite = second_entity.add_element<Salix::Sprite2D>();
        REQUIRE(first_sprite != nullptr);
        REQUIRE(second_sprite != nullptr);
        first_sprite->load_texture(&first_fixture.assets, "Assets/Icons/Batch5647/first.png");
        second_sprite->load_texture(&second_fixture.assets, "Assets/Icons/Batch5647/second.png");
        REQUIRE(first_sprite->get_texture() != nullptr);
        REQUIRE(second_sprite->get_texture() != nullptr);
        const auto* first = &first_fixture.icons.get_icon_for_entity(&first_entity);
        const auto* second = &second_fixture.icons.get_icon_for_entity(&second_entity);
        CHECK(first != second);
        CHECK(first->path.empty());
        CHECK(second->path.empty());
    }
}

