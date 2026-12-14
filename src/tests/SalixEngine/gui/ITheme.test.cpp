// QA-006: These are contract tests for a configurable MockITheme, not evidence of real YAML file I/O.
// QA-006: In particular, mock load/save success flags are injected; the assertions verify virtual dispatch and state transitions.
#include <doctest.h>
#include <Salix/gui/ITheme.h>
#include <Tests/SalixEngine/mocking/gui/MockITheme.h>
#include <Tests/SalixEngine/mocking/gui/MockIGui.h>
#include <memory>
#include <string>

TEST_SUITE("Salix::gui::IThemeBatch1447") {
    // QA-006 contract: The interface must expose the configured user-facing name separately from the theme file path.
    TEST_CASE("theme interface exposes configured name and file path") {
        MockITheme theme("Dark", "themes/dark.yaml");
        Salix::ITheme* interface_ptr = &theme;
        CHECK(interface_ptr->get_name() == "Dark");
        CHECK(interface_ptr->get_file_path() == "themes/dark.yaml");
    }

    // QA-006 contract: Apply through ITheme should forward the exact GUI service pointer, preserving backend identity.
    TEST_CASE("theme apply dispatch records exact GUI pointer") {
        MockITheme theme;
        MockIGui gui;
        Salix::ITheme* interface_ptr = &theme;
        interface_ptr->apply(&gui);
        CHECK(theme.apply_count == 1);
        CHECK(theme.last_gui == &gui);
    }

    // QA-006 contract: Passing null into the fake is an intentional negative-path probe; no real GUI style application occurs.
    TEST_CASE("theme apply accepts null GUI for controlled mock testing") {
        MockITheme theme;
        Salix::ITheme* interface_ptr = &theme;
        interface_ptr->apply(nullptr);
        CHECK(theme.apply_count == 1);
        CHECK(theme.last_gui == nullptr);
    }

    // QA-006 contract: Successful injected load replaces the stored theme path and records the exact requested filename.
    TEST_CASE("theme load success records requested path and updates theme file path") {
        MockITheme theme("Theme", "old.yaml");
        theme.load_result = true;
        CHECK(theme.load_from_yaml("new.yaml"));
        CHECK(theme.load_count == 1);
        CHECK(theme.last_load_path == "new.yaml");
        CHECK(theme.get_file_path() == "new.yaml");
    }

    // QA-006 contract: Failed injected load records the attempt but must retain the previously usable path.
    TEST_CASE("theme load failure records request without replacing stored path") {
        MockITheme theme("Theme", "stable.yaml");
        theme.load_result = false;
        CHECK_FALSE(theme.load_from_yaml("missing.yaml"));
        CHECK(theme.load_count == 1);
        CHECK(theme.last_load_path == "missing.yaml");
        CHECK(theme.get_file_path() == "stable.yaml");
    }

    // QA-006 contract: A successful mock save records its exact destination without requiring actual filesystem publication.
    TEST_CASE("theme save success records exact destination") {
        MockITheme theme;
        theme.save_result = true;
        const Salix::ITheme* interface_ptr = &theme;
        CHECK(interface_ptr->save_to_yaml("export/theme.yaml"));
        CHECK(theme.save_count == 1);
        CHECK(theme.last_save_path == "export/theme.yaml");
    }

    // QA-006 contract: An injected save error returns false while retaining the attempted destination for diagnostics.
    TEST_CASE("theme save failure remains observable with requested path retained") {
        MockITheme theme;
        theme.save_result = false;
        CHECK_FALSE(theme.save_to_yaml("readonly/theme.yaml"));
        CHECK(theme.save_count == 1);
        CHECK(theme.last_save_path == "readonly/theme.yaml");
    }

    // QA-006 contract: Loading and saving have independent accounting; a later save must not erase the last load path.
    TEST_CASE("theme load and save accounting remain independent") {
        MockITheme theme;
        theme.load_from_yaml("loaded.yaml");
        theme.save_to_yaml("saved.yaml");
        theme.save_to_yaml("saved2.yaml");
        CHECK(theme.load_count == 1);
        CHECK(theme.save_count == 2);
        CHECK(theme.last_load_path == "loaded.yaml");
        CHECK(theme.last_save_path == "saved2.yaml");
    }

    // QA-006 contract: Different mock objects own independent counters and paths so one theme cannot contaminate another.
    TEST_CASE("separate theme instances retain independent file paths and counters") {
        MockITheme first("First", "first.yaml");
        MockITheme second("Second", "second.yaml");
        first.load_from_yaml("changed.yaml");
        first.apply(nullptr);
        CHECK(second.get_file_path() == "second.yaml");
        CHECK(second.load_count == 0);
        CHECK(second.apply_count == 0);
    }

    // QA-006 contract: A theme created concretely must be safely destroyable through the ITheme base interface.
    TEST_CASE("theme interface supports polymorphic destruction") {
        std::unique_ptr<Salix::ITheme> theme =
            std::make_unique<MockITheme>("Poly", "poly.yaml");
        REQUIRE(theme != nullptr);
        CHECK(theme->get_name() == "Poly");
        CHECK(theme->save_to_yaml("out.yaml"));
    }
}

TEST_SUITE("Salix::gui::IThemeBatch6647") {
    // QA-006 contract: The default mock's name and path provide deterministic fixture identity without external theme files.
    TEST_CASE("batch6647 default mock identity remains canonical") {
        MockITheme theme;
        CHECK(theme.get_name() == "MockTheme");
        CHECK(theme.get_file_path() == "mock.theme");
    }

    // QA-006 contract: Empty theme name and source path remain representable at the interface level; the fake does not validate them.
    TEST_CASE("batch6647 empty theme name and path remain representable") {
        MockITheme theme("", "");
        CHECK(theme.get_name().empty());
        CHECK(theme.get_file_path().empty());
    }

    // QA-006 contract: Repeated apply calls replace the remembered GUI pointer rather than retaining a stale service.
    TEST_CASE("batch6647 repeated apply records latest GUI pointer and call count") {
        MockITheme theme;
        MockIGui first;
        MockIGui second;
        theme.apply(&first);
        theme.apply(&second);
        CHECK(theme.apply_count == 2);
        CHECK(theme.last_gui == &second);
    }

    // QA-006 contract: An empty but successful mock load becomes the new stored path; validation is not performed by this fake.
    TEST_CASE("batch6647 successful empty path load replaces stored file path with empty string") {
        MockITheme theme("Theme6647", "old6647.yaml");
        theme.load_result = true;
        CHECK(theme.load_from_yaml(""));
        CHECK(theme.get_file_path().empty());
        CHECK(theme.last_load_path.empty());
    }

    // QA-006 contract: An unsuccessful empty-path load leaves the previously stored theme path untouched.
    TEST_CASE("batch6647 failed empty path load preserves stored file path") {
        MockITheme theme("Theme6647", "stable6647.yaml");
        theme.load_result = false;
        CHECK_FALSE(theme.load_from_yaml(""));
        CHECK(theme.get_file_path() == "stable6647.yaml");
        CHECK(theme.last_load_path.empty());
    }

    // QA-006 contract: After multiple successful loads the latest path must be authoritative for future persistence.
    TEST_CASE("batch6647 repeated successful loads keep latest requested file path") {
        MockITheme theme;
        REQUIRE(theme.load_from_yaml("first6647.yaml"));
        REQUIRE(theme.load_from_yaml("second6647.yaml"));
        CHECK(theme.load_count == 2);
        CHECK(theme.get_file_path() == "second6647.yaml");
        CHECK(theme.last_load_path == "second6647.yaml");
    }

    // QA-006 contract: Saves remember their most recent destination without silently changing the loaded theme's source path.
    TEST_CASE("batch6647 repeated saves keep latest destination without changing theme path") {
        MockITheme theme("Theme6647", "source6647.yaml");
        REQUIRE(theme.save_to_yaml("one6647.yaml"));
        REQUIRE(theme.save_to_yaml("two6647.yaml"));
        CHECK(theme.save_count == 2);
        CHECK(theme.last_save_path == "two6647.yaml");
        CHECK(theme.get_file_path() == "source6647.yaml");
    }

    // QA-006 contract: A failed save followed by success changes reported result without corrupting stored theme metadata.
    TEST_CASE("batch6647 save result may transition from failure to success") {
        MockITheme theme;
        theme.save_result = false;
        CHECK_FALSE(theme.save_to_yaml("first6647.yaml"));
        theme.save_result = true;
        CHECK(theme.save_to_yaml("second6647.yaml"));
        CHECK(theme.save_count == 2);
        CHECK(theme.last_save_path == "second6647.yaml");
    }

    // QA-006 contract: A failed load followed by success can recover and replace the saved path only on success.
    TEST_CASE("batch6647 load result may transition from failure to success") {
        MockITheme theme("Theme6647", "stable6647.yaml");
        theme.load_result = false;
        CHECK_FALSE(theme.load_from_yaml("missing6647.yaml"));
        theme.load_result = true;
        CHECK(theme.load_from_yaml("loaded6647.yaml"));
        CHECK(theme.load_count == 2);
        CHECK(theme.get_file_path() == "loaded6647.yaml");
    }

    // QA-006 contract: Applying a theme is a presentation operation; it must not rewrite the stored source path.
    TEST_CASE("batch6647 applying theme never changes persisted file path") {
        MockITheme theme("Theme6647", "persist6647.yaml");
        MockIGui gui;
        theme.apply(&gui);
        CHECK(theme.get_file_path() == "persist6647.yaml");
        CHECK(theme.apply_count == 1);
    }
}
