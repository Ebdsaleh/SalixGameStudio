// QA-006 teaching: MockIFontManager owns fonts in a unique_ptr registry and borrows its GUI and active-font pointers.
// QA-006 teaching: These tests verify registry, selection and call transport contracts, NOT font rasterization or GPU atlas creation.
#include <doctest.h>
#include <Salix/gui/IFontManager.h>
#include <Tests/SalixEngine/mocking/gui/MockIFontManager.h>
#include <Tests/SalixEngine/mocking/gui/MockIFont.h>
#include <Tests/SalixEngine/mocking/gui/MockIGui.h>
#include <memory>
#include <vector>

TEST_SUITE("Salix::gui::IFontManagerBatch1447") {
    // QA-006 teaching: Virtual initialization forwards the same GUI service pointer and records a single initialize request.
    TEST_CASE("font manager interface initialization stores exact GUI pointer") {
        MockIFontManager manager;
        MockIGui gui;
        Salix::IFontManager* interface_ptr = &manager;
        CHECK(interface_ptr->initialize(&gui));
        CHECK(manager.gui == &gui);
        CHECK(manager.initialize_calls == 1);
    }

    // QA-006 teaching: Injected initialization failure is observable without a real ImGui context; the fake preserves the supplied null pointer.
    TEST_CASE("font manager interface can report controlled initialization failure") {
        MockIFontManager manager;
        manager.initialize_result = false;
        Salix::IFontManager* interface_ptr = &manager;
        CHECK_FALSE(interface_ptr->initialize(nullptr));
        CHECK(manager.initialize_calls == 1);
        CHECK(manager.gui == nullptr);
    }

    // QA-006 teaching: Successful registration transfers unique_ptr ownership; duplicate font names must not evict an earlier registration.
    TEST_CASE("font manager registration owns font and rejects duplicate names") {
        MockIFontManager manager;
        CHECK(manager.register_font(std::make_unique<MockIFont>("Body16", "Body", 16.0f)));
        CHECK_FALSE(manager.register_font(std::make_unique<MockIFont>("Body16", "Other", 20.0f)));
        CHECK(manager.get_font("Body16") != nullptr);
        CHECK(manager.get_registered_font_names().size() == 1);
    }

    // QA-006 teaching: Registered font names and distinct family names are returned sorted, independent of unordered registry iteration.
    TEST_CASE("font manager registered names and unique families are deterministic") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Mono18", "Mono", 18.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Body16", "Body", 16.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Body24", "Body", 24.0f)));
        const auto names = manager.get_registered_font_names();
        const auto families = manager.get_unique_font_families();
        REQUIRE(names.size() == 3);
        CHECK(names[0] == "Body16");
        CHECK(names[1] == "Body24");
        CHECK(names[2] == "Mono18");
        REQUIRE(families.size() == 2);
        CHECK(families[0] == "Body");
        CHECK(families[1] == "Mono");
    }

    // QA-006 teaching: Size queries filter to one family then sort values so UI consumers can present deterministic choices.
    TEST_CASE("font manager family size query filters and sorts sizes") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Body24", "Body", 24.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Body12", "Body", 12.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Mono18", "Mono", 18.0f)));
        const auto sizes = manager.get_font_sizes_for_font_family("Body");
        REQUIRE(sizes.size() == 2);
        CHECK(sizes[0] == doctest::Approx(12.0f));
        CHECK(sizes[1] == doctest::Approx(24.0f));
    }

    // QA-006 teaching: Purging an active owned font clears the borrowed active pointer before releasing the registry entry.
    TEST_CASE("font manager active selection and purge clear owned pointer safely") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Active", "Body", 16.0f)));
        REQUIRE(manager.set_active_font("Active"));
        REQUIRE(manager.get_active_font() != nullptr);
        CHECK(manager.purge_font("Active"));
        CHECK(manager.get_active_font() == nullptr);
        CHECK(manager.get_font("Active") == nullptr);
    }

    // QA-006 teaching: Font application accounting and atlas-rebuild accounting are separate operations; the fake never creates a texture.
    TEST_CASE("font manager apply and atlas rebuild are independently observable") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Body16", "Body", 16.0f)));
        CHECK(manager.apply_font("Body16"));
        CHECK_FALSE(manager.apply_font("Missing"));
        manager.rebuild_result = false;
        CHECK_FALSE(manager.rebuild_font_atlas_texture());
        CHECK(manager.apply_calls == 2);
        CHECK(manager.rebuild_calls == 1);
    }

    // QA-006 teaching: Batch and default-font setup should record the exact parameters supplied by the caller.
    TEST_CASE("font manager batch and default setup preserve exact request metadata") {
        MockIFontManager manager;
        manager.create_font_batch("Fonts/body.ttf", "Body", 8.0f, 72.0f);
        manager.setup_default_fonts();
        CHECK(manager.create_batch_calls == 1);
        CHECK(manager.last_batch_path == "Fonts/body.ttf");
        CHECK(manager.last_batch_family == "Body");
        CHECK(manager.last_batch_min == doctest::Approx(8.0f));
        CHECK(manager.last_batch_max == doctest::Approx(72.0f));
        CHECK(manager.setup_default_calls == 1);
    }

    // QA-006 teaching: File and directory font loader paths are recorded for dispatch tests; no actual TTF files are read.
    TEST_CASE("font manager file and directory loaders transport arguments exactly") {
        MockIFontManager manager;
        CHECK(manager.load_font_from_file("Fonts/ui.ttf", "UI18", 18.0f, true));
        CHECK(manager.last_file_path == "Fonts/ui.ttf");
        CHECK(manager.last_file_name == "UI18");
        CHECK(manager.last_file_size == doctest::Approx(18.0f));
        CHECK(manager.last_apply_immediately);
        CHECK(manager.load_fonts_from_directory("Fonts"));
        CHECK(manager.last_directory == "Fonts");
    }

    // QA-006 teaching: Shutdown clears owned fonts and nulls active selection so no borrowed pointer outlives the registry.
    TEST_CASE("font manager shutdown clears registry and active state") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Body16", "Body", 16.0f)));
        REQUIRE(manager.set_active_font("Body16"));
        manager.shutdown();
        CHECK(manager.shutdown_calls == 1);
        CHECK(manager.get_registered_font_names().empty());
        CHECK(manager.get_active_font() == nullptr);
    }
}

TEST_SUITE("Salix::gui::IFontManagerBatch6647") {
    // QA-006 teaching: A null font cannot be added and must not create a registry entry.
    TEST_CASE("batch6647 null font registration is rejected without changing registry") {
        MockIFontManager manager;
        CHECK_FALSE(manager.register_font(nullptr));
        CHECK(manager.get_registered_font_names().empty());
        CHECK(manager.get_font_registry().empty());
    }

    // QA-006 teaching: Unregistering a missing font reports failure without deleting a different owned font.
    TEST_CASE("batch6647 missing font unregister is rejected without changing registry") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Keep6647", "Body", 16.0f)));
        CHECK_FALSE(manager.unregister_font("Missing6647"));
        REQUIRE(manager.get_registered_font_names().size() == 1);
        CHECK(manager.get_font("Keep6647") != nullptr);
    }

    // QA-006 teaching: A failed attempt to set a missing active font must not disturb a previously valid selection.
    TEST_CASE("batch6647 failed active selection preserves existing active font") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Active6647", "Body", 16.0f)));
        REQUIRE(manager.set_active_font("Active6647"));
        Salix::IFont* active = manager.get_active_font();
        REQUIRE(active != nullptr);
        CHECK_FALSE(manager.set_active_font("Missing6647"));
        CHECK(manager.get_active_font() == active);
    }

    // QA-006 teaching: Purging a missing font must likewise preserve an existing active font.
    TEST_CASE("batch6647 missing purge preserves existing active font") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Active6647", "Body", 16.0f)));
        REQUIRE(manager.set_active_font("Active6647"));
        Salix::IFont* active = manager.get_active_font();
        CHECK_FALSE(manager.purge_font("Missing6647"));
        CHECK(manager.get_active_font() == active);
    }

    // QA-006 teaching: A borrowed registry reference exposes later registrations; it must not outlive the manager.
    TEST_CASE("batch6647 registry reference observes later registration") {
        MockIFontManager manager;
        const auto& registry = manager.get_font_registry();
        REQUIRE(registry.empty());
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Later6647", "Later", 22.0f)));
        CHECK(registry.size() == 1);
        CHECK(registry.count("Later6647") == 1);
    }

    // QA-006 teaching: Distinct fonts with equal sizes remain separate entries in the family result; only sorting is performed.
    TEST_CASE("batch6647 family size query preserves duplicate sizes and sorting") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("BodyA6647", "Body", 24.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("BodyB6647", "Body", 12.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("BodyC6647", "Body", 24.0f)));
        const auto sizes = manager.get_font_sizes_for_font_family("Body");
        REQUIRE(sizes.size() == 3);
        CHECK(sizes[0] == doctest::Approx(12.0f));
        CHECK(sizes[1] == doctest::Approx(24.0f));
        CHECK(sizes[2] == doctest::Approx(24.0f));
    }

    // QA-006 teaching: An empty family name is a valid string identity in this fake and should appear only once among unique families.
    TEST_CASE("batch6647 unique families include empty family exactly once") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("EmptyA6647", "", 10.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("EmptyB6647", "", 20.0f)));
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Body6647", "Body", 30.0f)));
        const auto families = manager.get_unique_font_families();
        REQUIRE(families.size() == 2);
        CHECK(families[0].empty());
        CHECK(families[1] == "Body");
    }

    // QA-006 teaching: Invalid negative/reversed batch bounds are forwarded verbatim for higher-layer validation rather than silently corrected.
    TEST_CASE("batch6647 font batch records negative and reversed bounds verbatim") {
        MockIFontManager manager;
        manager.create_font_batch("Fonts/Batch6647.ttf", "Batch6647", 66.47f, -6.647f);
        CHECK(manager.create_batch_calls == 1);
        CHECK(manager.last_batch_path == "Fonts/Batch6647.ttf");
        CHECK(manager.last_batch_family == "Batch6647");
        CHECK(manager.last_batch_min == doctest::Approx(66.47f));
        CHECK(manager.last_batch_max == doctest::Approx(-6.647f));
    }

    // QA-006 teaching: An injected failed font load still records complete request metadata for error-handling diagnostics.
    TEST_CASE("batch6647 controlled file load failure still records complete request") {
        MockIFontManager manager;
        manager.load_file_result = false;
        CHECK_FALSE(manager.load_font_from_file("missing6647.ttf", "Missing6647", 66.47f, true));
        CHECK(manager.load_file_calls == 1);
        CHECK(manager.last_file_path == "missing6647.ttf");
        CHECK(manager.last_file_name == "Missing6647");
        CHECK(manager.last_file_size == doctest::Approx(66.47f));
        CHECK(manager.last_apply_immediately);
    }

    // QA-006 teaching: Repeated shutdown must be safe, clear state each time and keep explicit call accounting.
    TEST_CASE("batch6647 repeated shutdown remains safe and increments accounting") {
        MockIFontManager manager;
        REQUIRE(manager.register_font(std::make_unique<MockIFont>("Disposable6647", "Body", 16.0f)));
        REQUIRE(manager.set_active_font("Disposable6647"));
        manager.shutdown();
        manager.shutdown();
        CHECK(manager.shutdown_calls == 2);
        CHECK(manager.get_font_registry().empty());
        CHECK(manager.get_active_font() == nullptr);
    }
}
