// QA-006 suite contract: Registry uniquely owns ITheme objects; active selection borrows one. Duplicate registration fails, unregister/purge active selection clears pointer. Named and internal loaders derive identity differently and load YAML before registration. Apply delegates to the theme and available icon/font services; style scaling first reverses previous scale. Save checks path, name and concrete ImGuiTheme type.
#include <doctest.h>
#include <Salix/gui/imgui/ImGuiThemeManager.h>
#include <Salix/gui/ITheme.h>
#include <Tests/SalixEngine/mocking/gui/MockITheme.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include <atomic>
#include <filesystem>

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch1247") {
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("theme manager starts with empty registry and no active theme") {
        Salix::ImGuiThemeManager manager;
        CHECK(manager.get_registered_themes().empty());
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_theme("Missing") == nullptr);
    }

    // QA-006 teaching: Initialization borrows GUI and icon services, and rejects missing GUI. The registry is not a substitute for a valid backend context.
    // Observable (CHECK_FALSE): manager.initialize(nullptr).
    TEST_CASE("theme manager rejects null GUI initialization instead of dereferencing it") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.initialize(nullptr));
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("theme manager rejects null theme registration without changing registry") {
        Salix::ImGuiThemeManager manager;
        std::unique_ptr<Salix::ITheme> null_theme;
        CHECK_FALSE(manager.register_theme(std::move(null_theme)));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Night") == raw.
    TEST_CASE("theme manager registers and retrieves the exact owned theme") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Night");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        CHECK(manager.get_theme("Night") == raw);
        CHECK(manager.get_registered_themes().size() == 1);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Shared") == first_raw.
    TEST_CASE("theme manager duplicate names are rejected while original registration survives") {
        Salix::ImGuiThemeManager manager;
        auto first = std::make_unique<MockITheme>("Shared", "first.theme");
        MockITheme* first_raw = first.get();
        REQUIRE(manager.register_theme(std::move(first)));
        CHECK_FALSE(manager.register_theme(std::make_unique<MockITheme>("Shared", "second.theme")));
        CHECK(manager.get_theme("Shared") == first_raw);
        CHECK(manager.get_theme("Shared")->get_file_path() == "first.theme");
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): names[0] == "A".
    TEST_CASE("theme manager registered names contain each independent theme") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("A")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("B")));
        auto names = manager.get_registered_themes();
        std::sort(names.begin(), names.end());
        REQUIRE(names.size() == 2);
        CHECK(names[0] == "A");
        CHECK(names[1] == "B");
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_theme("Disposable") == nullptr.
    TEST_CASE("theme manager unregister removes existing theme and clears active pointer safely") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Disposable")));
        REQUIRE(manager.set_active_theme("Disposable"));
        REQUIRE(manager.get_active_theme() != nullptr);
        CHECK(manager.unregister_theme("Disposable"));
        CHECK(manager.get_theme("Disposable") == nullptr);
        CHECK(manager.get_active_theme() == nullptr);
        CHECK_FALSE(manager.unregister_theme("Disposable"));
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("theme manager set active accepts registered theme and exposes same pointer") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Active");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        CHECK(manager.set_active_theme("Active"));
        CHECK(manager.get_active_theme() == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("theme manager failed active selection preserves previous active theme") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Retained");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme("Retained"));
        CHECK_FALSE(manager.set_active_theme("Missing"));
        CHECK(manager.get_active_theme() == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("theme manager purge and shutdown never leave active pointers to destroyed themes") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Active")));
        REQUIRE(manager.set_active_theme("Active"));
        REQUIRE(manager.get_active_theme() != nullptr);
        CHECK(manager.purge_theme("Active"));
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_theme("Active") == nullptr);

        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Second")));
        REQUIRE(manager.set_active_theme("Second"));
        manager.shutdown();
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_registered_themes().empty());
    }
}

namespace {
class Batch1947ThemeDirectory {
public:
    Batch1947ThemeDirectory() {
        static std::atomic<unsigned long> counter{0};
        path = std::filesystem::temp_directory_path() /
            ("SalixGameStudio_Batch1947_ThemeDir_" + std::to_string(++counter));
        std::filesystem::create_directories(path);
    }
    ~Batch1947ThemeDirectory() { std::error_code ec; std::filesystem::remove_all(path, ec); }
    std::filesystem::path path;
};
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch1947") {
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("unregister missing theme is a safe false result") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.unregister_theme("Missing"));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("purging missing theme preserves an existing active theme") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Active");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme("Active"));
        CHECK_FALSE(manager.purge_theme("Missing"));
        CHECK(manager.get_active_theme() == raw);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK_FALSE): manager.save_theme_to_file("Theme", "").
    TEST_CASE("save rejects empty path before looking up registered theme") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Theme")));
        CHECK_FALSE(manager.save_theme_to_file("Theme", ""));
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK_FALSE): manager.save_theme_to_file("Missing", "unused.theme").
    TEST_CASE("save rejects missing theme name for nonempty destination") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.save_theme_to_file("Missing", "unused.theme"));
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK_FALSE): manager.save_theme_to_file("Foreign", "unused.theme").
    TEST_CASE("save rejects registered non ImGui theme implementation") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Foreign")));
        CHECK_FALSE(manager.save_theme_to_file("Foreign", "unused.theme"));
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("named theme loader rejects a missing file without registry mutation") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_theme_from_file("Missing", "__batch1947_missing_theme__.yaml", false));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("internal theme loader rejects a missing file without registry mutation") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_internal_theme_from_file("__batch1947_missing_internal_theme__.yaml", false));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK_FALSE): manager.load_themes_from_directory("__batch1947_missing_theme_directory__").
    TEST_CASE("directory loader rejects a missing directory") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_themes_from_directory("__batch1947_missing_theme_directory__"));
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("directory loader accepts an existing empty directory") {
        Batch1947ThemeDirectory directory;
        Salix::ImGuiThemeManager manager;
        CHECK(manager.load_themes_from_directory(directory.path.string()));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("unregistering inactive theme leaves active theme pointer intact") {
        Salix::ImGuiThemeManager manager;
        auto active = std::make_unique<MockITheme>("Active");
        MockITheme* raw = active.get();
        REQUIRE(manager.register_theme(std::move(active)));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Inactive")));
        REQUIRE(manager.set_active_theme("Active"));
        REQUIRE(manager.unregister_theme("Inactive"));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_theme("Inactive") == nullptr);
    }
}

#include <Salix/gui/imgui/ImGuiTheme.h>
#include <fstream>

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch2447") {
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch2447 activating a missing theme on fresh manager returns false") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.set_active_theme("Missing2447"));
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch2447 empty theme name can be registered and selected exactly") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme(""));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_theme("") == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch2447 unregistering inactive theme preserves active name selection") {
        Salix::ImGuiThemeManager manager;
        auto active = std::make_unique<MockITheme>("Active2447");
        MockITheme* raw = active.get();
        REQUIRE(manager.register_theme(std::move(active)));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Inactive2447")));
        REQUIRE(manager.set_active_theme("Active2447"));
        REQUIRE(manager.unregister_theme("Inactive2447"));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_theme("Inactive2447") == nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch2447 purging active theme clears selection and removes registration") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Purge2447")));
        REQUIRE(manager.set_active_theme("Purge2447"));
        REQUIRE(manager.purge_theme("Purge2447"));
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_theme("Purge2447") == nullptr);
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch2447 shutdown clears several registered themes and active selection") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("One2447")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Two2447")));
        REQUIRE(manager.set_active_theme("Two2447"));
        manager.shutdown();
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_registered_themes().empty());
        CHECK(manager.get_theme("One2447") == nullptr);
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch2447 nonpositive style scales return safely without ImGui context") {
        Salix::ImGuiThemeManager manager;
        CHECK_NOTHROW(manager.apply_style_scale(0.0f));
        CHECK_NOTHROW(manager.apply_style_scale(-2.0f));
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().size() == 1.
    TEST_CASE("batch2447 internal loader registers valid minimal theme by YAML name") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "internal2447.theme";
        { std::ofstream out(file); out << "name: Internal2447\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_internal_theme_from_file(file.string(), false));
        REQUIRE(manager.get_theme("Internal2447") != nullptr);
        CHECK(manager.get_registered_themes().size() == 1);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().size() == 1.
    TEST_CASE("batch2447 internal loader replaces an existing theme with the same loaded name") {
        Batch1947ThemeDirectory directory;
        const auto first = directory.path / "first2447.theme";
        const auto second = directory.path / "second2447.theme";
        { std::ofstream out(first); out << "name: Replace2447\ngui_type: ImGui\nFont:\n  font_size: 12\n"; }
        { std::ofstream out(second); out << "name: Replace2447\ngui_type: ImGui\nFont:\n  font_size: 18\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_internal_theme_from_file(first.string(), false));
        REQUIRE(manager.load_internal_theme_from_file(second.string(), false));
        CHECK(manager.get_registered_themes().size() == 1);
        REQUIRE(manager.get_theme("Replace2447") != nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Directory2447") != nullptr.
    TEST_CASE("batch2447 directory loader loads theme extension and ignores unrelated files") {
        Batch1947ThemeDirectory directory;
        { std::ofstream out(directory.path / "load2447.theme"); out << "name: Directory2447\ngui_type: ImGui\n"; }
        { std::ofstream out(directory.path / "ignore2447.txt"); out << "name: Ignored2447\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_themes_from_directory(directory.path.string()));
        CHECK(manager.get_theme("Directory2447") != nullptr);
        CHECK(manager.get_theme("Ignored2447") == nullptr);
        CHECK(manager.get_registered_themes().size() == 1);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): std::filesystem::is_regular_file(file).
    TEST_CASE("batch2447 registered ImGui theme saves successfully to owned temporary path") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "saved2447.yaml";
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<Salix::ImGuiTheme>("Saved2447")));
        REQUIRE(manager.save_theme_to_file("Saved2447", file.string()));
        CHECK(std::filesystem::is_regular_file(file));
        CHECK(std::filesystem::file_size(file) > 0);
    }
}
TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch3447") {
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Theme3447") != nullptr.
    TEST_CASE("batch3447 case distinct theme names coexist independently") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Theme3447")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("theme3447")));
        CHECK(manager.get_theme("Theme3447") != nullptr);
        CHECK(manager.get_theme("theme3447") != nullptr);
        CHECK(manager.get_registered_themes().size() == 2);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme(name) != nullptr.
    TEST_CASE("batch3447 whitespace rich theme name remains an exact registry key") {
        Salix::ImGuiThemeManager manager;
        const std::string name = "  Theme 3447  ";
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>(name)));
        CHECK(manager.get_theme(name) != nullptr);
        CHECK(manager.get_theme("Theme 3447") == nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == first_raw.
    TEST_CASE("batch3447 active selection switches from first theme to second theme") {
        Salix::ImGuiThemeManager manager;
        auto first = std::make_unique<MockITheme>("First3447");
        auto second = std::make_unique<MockITheme>("Second3447");
        MockITheme* first_raw = first.get();
        MockITheme* second_raw = second.get();
        REQUIRE(manager.register_theme(std::move(first)));
        REQUIRE(manager.register_theme(std::move(second)));
        REQUIRE(manager.set_active_theme("First3447"));
        CHECK(manager.get_active_theme() == first_raw);
        REQUIRE(manager.set_active_theme("Second3447"));
        CHECK(manager.get_active_theme() == second_raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == second_raw.
    TEST_CASE("batch3447 failed selection after switch preserves latest active theme") {
        Salix::ImGuiThemeManager manager;
        auto first = std::make_unique<MockITheme>("First3447Keep");
        auto second = std::make_unique<MockITheme>("Second3447Keep");
        MockITheme* second_raw = second.get();
        REQUIRE(manager.register_theme(std::move(first)));
        REQUIRE(manager.register_theme(std::move(second)));
        REQUIRE(manager.set_active_theme("First3447Keep"));
        REQUIRE(manager.set_active_theme("Second3447Keep"));
        CHECK_FALSE(manager.set_active_theme("Missing3447Keep"));
        CHECK(manager.get_active_theme() == second_raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == active_raw.
    TEST_CASE("batch3447 purging inactive theme removes it while preserving active identity") {
        Salix::ImGuiThemeManager manager;
        auto active = std::make_unique<MockITheme>("Active3447");
        MockITheme* active_raw = active.get();
        REQUIRE(manager.register_theme(std::move(active)));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Inactive3447")));
        REQUIRE(manager.set_active_theme("Active3447"));
        REQUIRE(manager.purge_theme("Inactive3447"));
        CHECK(manager.get_active_theme() == active_raw);
        CHECK(manager.get_theme("Inactive3447") == nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == active_raw.
    TEST_CASE("batch3447 purging missing name preserves registry and active theme") {
        Salix::ImGuiThemeManager manager;
        auto active = std::make_unique<MockITheme>("Keep3447");
        MockITheme* active_raw = active.get();
        REQUIRE(manager.register_theme(std::move(active)));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Other3447")));
        REQUIRE(manager.set_active_theme("Keep3447"));
        CHECK_FALSE(manager.purge_theme("Missing3447"));
        CHECK(manager.get_active_theme() == active_raw);
        CHECK(manager.get_registered_themes().size() == 2);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch3447 unregistering active theme leaves remaining theme available for selection") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Remove3447")));
        auto remaining = std::make_unique<MockITheme>("Remain3447");
        MockITheme* remaining_raw = remaining.get();
        REQUIRE(manager.register_theme(std::move(remaining)));
        REQUIRE(manager.set_active_theme("Remove3447"));
        REQUIRE(manager.unregister_theme("Remove3447"));
        CHECK(manager.get_active_theme() == nullptr);
        REQUIRE(manager.set_active_theme("Remain3447"));
        CHECK(manager.get_active_theme() == remaining_raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch3447 repeated shutdown is safe and manager can register again afterward") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("BeforeShutdown3447")));
        REQUIRE(manager.set_active_theme("BeforeShutdown3447"));
        manager.shutdown();
        CHECK_NOTHROW(manager.shutdown());
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_registered_themes().empty());
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("AfterShutdown3447")));
        CHECK(manager.get_theme("AfterShutdown3447") != nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == original_raw.
    TEST_CASE("batch3447 rejected duplicate registration preserves active original object") {
        Salix::ImGuiThemeManager manager;
        auto original = std::make_unique<MockITheme>("Duplicate3447", "original3447.theme");
        MockITheme* original_raw = original.get();
        REQUIRE(manager.register_theme(std::move(original)));
        REQUIRE(manager.set_active_theme("Duplicate3447"));
        CHECK_FALSE(manager.register_theme(std::make_unique<MockITheme>("Duplicate3447", "replacement3447.theme")));
        CHECK(manager.get_active_theme() == original_raw);
        REQUIRE(manager.get_theme("Duplicate3447") != nullptr);
        CHECK(manager.get_theme("Duplicate3447")->get_file_path() == "original3447.theme");
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): names[0] == "A3447".
    TEST_CASE("batch3447 registered name list reflects exact survivor after removal") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("A3447")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("B3447")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("C3447")));
        REQUIRE(manager.unregister_theme("B3447"));
        auto names = manager.get_registered_themes();
        std::sort(names.begin(), names.end());
        REQUIRE(names.size() == 2);
        CHECK(names[0] == "A3447");
        CHECK(names[1] == "C3447");
    }
}
TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch3847") {
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().size() == 2.
    TEST_CASE("batch3847 returned registered name vector is an independent snapshot") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("SnapshotA3847")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("SnapshotB3847")));
        auto names = manager.get_registered_themes();
        REQUIRE(names.size() == 2);
        names.clear();
        CHECK(names.empty());
        CHECK(manager.get_registered_themes().size() == 2);
        CHECK(manager.get_theme("SnapshotA3847") != nullptr);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme(name) != nullptr.
    TEST_CASE("batch3847 embedded null theme name remains an exact registry key") {
        Salix::ImGuiThemeManager manager;
        const std::string name("Theme\0Alt3847", 13);
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>(name)));
        CHECK(manager.get_theme(name) != nullptr);
        CHECK(manager.get_theme("Theme") == nullptr);
        CHECK(manager.get_theme(name)->get_name().size() == name.size());
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == middle_raw.
    TEST_CASE("batch3847 unregistering first inactive theme preserves active middle theme") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("First3847")));
        auto middle = std::make_unique<MockITheme>("Middle3847");
        MockITheme* middle_raw = middle.get();
        REQUIRE(manager.register_theme(std::move(middle)));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Last3847")));
        REQUIRE(manager.set_active_theme("Middle3847"));
        REQUIRE(manager.unregister_theme("First3847"));
        CHECK(manager.get_active_theme() == middle_raw);
        CHECK(manager.get_theme("Last3847") != nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == original_raw.
    TEST_CASE("batch3847 duplicate active registration preserves original active object") {
        Salix::ImGuiThemeManager manager;
        auto original = std::make_unique<MockITheme>("Active3847", "first3847.theme");
        MockITheme* original_raw = original.get();
        REQUIRE(manager.register_theme(std::move(original)));
        REQUIRE(manager.set_active_theme("Active3847"));
        CHECK_FALSE(manager.register_theme(std::make_unique<MockITheme>("Active3847", "second3847.theme")));
        CHECK(manager.get_active_theme() == original_raw);
        CHECK(manager.get_theme("Active3847")->get_file_path() == "first3847.theme");
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch3847 unregister then reregister same name allows selecting replacement") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Replace3847", "first.theme")));
        REQUIRE(manager.set_active_theme("Replace3847"));
        REQUIRE(manager.unregister_theme("Replace3847"));
        CHECK(manager.get_active_theme() == nullptr);
        auto replacement = std::make_unique<MockITheme>("Replace3847", "second.theme");
        MockITheme* replacement_raw = replacement.get();
        REQUIRE(manager.register_theme(std::move(replacement)));
        REQUIRE(manager.set_active_theme("Replace3847"));
        CHECK(manager.get_active_theme() == replacement_raw);
        CHECK(manager.get_theme("Replace3847")->get_file_path() == "second.theme");
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch3847 purging active theme leaves another registered theme selectable") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("ActivePurge3847")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Survivor3847")));
        REQUIRE(manager.set_active_theme("ActivePurge3847"));
        REQUIRE(manager.purge_theme("ActivePurge3847"));
        CHECK(manager.get_active_theme() == nullptr);
        REQUIRE(manager.set_active_theme("Survivor3847"));
        CHECK(manager.get_active_theme() == manager.get_theme("Survivor3847"));
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Requested3847") != nullptr.
    TEST_CASE("batch3847 explicit file loader registers requested name instead of YAML name") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "explicit3847.theme";
        { std::ofstream out(file); out << "name: YAMLName3847\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_theme_from_file("Requested3847", file.string(), false));
        CHECK(manager.get_theme("Requested3847") != nullptr);
        CHECK(manager.get_theme("YAMLName3847") == nullptr);
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Internal3847") != nullptr.
    TEST_CASE("batch3847 internal file loader registers YAML supplied name without activation") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "internal3847.theme";
        { std::ofstream out(file); out << "name: Internal3847\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_internal_theme_from_file(file.string(), false));
        CHECK(manager.get_theme("Internal3847") != nullptr);
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch3847 failed missing file load preserves active registry state") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Keep3847");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme("Keep3847"));
        CHECK_FALSE(manager.load_theme_from_file("Missing3847", "__missing_batch3847.theme", false));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_registered_themes().size() == 1);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch3847 shutdown permits same theme name to be registered cleanly again") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Reuse3847", "before.theme")));
        REQUIRE(manager.set_active_theme("Reuse3847"));
        manager.shutdown();
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_registered_themes().empty());
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Reuse3847", "after.theme")));
        CHECK(manager.get_theme("Reuse3847")->get_file_path() == "after.theme");
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch4447") {
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch4447 empty theme name is an exact registrable and selectable key") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme(""));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_theme("") == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch4447 whitespace rich theme name remains exact through registry and selection") {
        Salix::ImGuiThemeManager manager;
        const std::string name = "  Theme 4447  ";
        auto theme = std::make_unique<MockITheme>(name);
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme(name));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_theme(name) == raw);
    }

    // QA-006 teaching: Initialization borrows GUI and icon services, and rejects missing GUI. The registry is not a substitute for a valid backend context.
    // Observable (CHECK_FALSE): manager.initialize(nullptr).
    TEST_CASE("batch4447 failed null GUI initialization preserves existing registry") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Keep4447")));
        CHECK_FALSE(manager.initialize(nullptr));
        CHECK(manager.get_theme("Keep4447") != nullptr);
        CHECK(manager.get_registered_themes().size() == 1);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch4447 missing unregister preserves established active selection") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Active4447");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme("Active4447"));
        CHECK_FALSE(manager.unregister_theme("Missing4447"));
        CHECK(manager.get_active_theme() == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch4447 purging inactive theme preserves active peer") {
        Salix::ImGuiThemeManager manager;
        auto active = std::make_unique<MockITheme>("Active4447");
        MockITheme* raw = active.get();
        REQUIRE(manager.register_theme(std::move(active)));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Inactive4447")));
        REQUIRE(manager.set_active_theme("Active4447"));
        REQUIRE(manager.purge_theme("Inactive4447"));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_theme("Inactive4447") == nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Duplicate4447")->get_file_path() == "first4447.theme".
    TEST_CASE("batch4447 duplicate inactive registration preserves original file path") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Duplicate4447", "first4447.theme")));
        CHECK_FALSE(manager.register_theme(std::make_unique<MockITheme>("Duplicate4447", "second4447.theme")));
        REQUIRE(manager.get_theme("Duplicate4447") != nullptr);
        CHECK(manager.get_theme("Duplicate4447")->get_file_path() == "first4447.theme");
        CHECK(manager.get_registered_themes().size() == 1);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch4447 directory loader ignores non theme files") {
        Batch1947ThemeDirectory directory;
        { std::ofstream out(directory.path / "ignored4447.txt"); out << "name: Ignored4447\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_themes_from_directory(directory.path.string()));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Directory4447") != nullptr.
    TEST_CASE("batch4447 directory loader registers minimal theme file by YAML name") {
        Batch1947ThemeDirectory directory;
        { std::ofstream out(directory.path / "loaded4447.theme"); out << "name: Directory4447\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_themes_from_directory(directory.path.string()));
        CHECK(manager.get_theme("Directory4447") != nullptr);
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): std::filesystem::is_regular_file(destination).
    TEST_CASE("batch4447 loaded ImGui theme can be saved to a second file") {
        Batch1947ThemeDirectory directory;
        const auto source = directory.path / "source4447.theme";
        const auto destination = directory.path / "saved4447.theme";
        { std::ofstream out(source); out << "name: Saveable4447\ngui_type: ImGui\nStyleFloats:\n  alpha: 0.75\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_internal_theme_from_file(source.string(), false));
        REQUIRE(manager.save_theme_to_file("Saveable4447", destination.string()));
        CHECK(std::filesystem::is_regular_file(destination));
        CHECK(std::filesystem::file_size(destination) > 0);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch4447 shutdown clears loaded and manually registered themes together") {
        Batch1947ThemeDirectory directory;
        const auto source = directory.path / "loaded4447.theme";
        { std::ofstream out(source); out << "name: Loaded4447\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.load_internal_theme_from_file(source.string(), false));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Manual4447")));
        REQUIRE(manager.set_active_theme("Manual4447"));
        manager.shutdown();
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_registered_themes().empty());
        CHECK(manager.get_theme("Loaded4447") == nullptr);
        CHECK(manager.get_theme("Manual4447") == nullptr);
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch4947") {
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().size() == 2.
    TEST_CASE("batch4947 registered theme name vector is an independent value snapshot") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("SnapshotA4947")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("SnapshotB4947")));
        auto names = manager.get_registered_themes();
        REQUIRE(names.size() == 2);
        names.clear();
        CHECK(manager.get_registered_themes().size() == 2);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Case4947") != nullptr.
    TEST_CASE("batch4947 case distinct theme names coexist and remain independently retrievable") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Case4947")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("case4947")));
        CHECK(manager.get_theme("Case4947") != nullptr);
        CHECK(manager.get_theme("case4947") != nullptr);
        CHECK(manager.get_registered_themes().size() == 2);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch4947 failed missing active selection preserves established active theme") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Active4947");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme("Active4947"));
        CHECK_FALSE(manager.set_active_theme("Missing4947"));
        CHECK(manager.get_active_theme() == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch4947 unregistering active theme clears selection and removes registry entry") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("ActiveRemove4947")));
        REQUIRE(manager.set_active_theme("ActiveRemove4947"));
        REQUIRE(manager.unregister_theme("ActiveRemove4947"));
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_theme("ActiveRemove4947") == nullptr);
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch4947 purging active theme clears selection while preserving peer") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("PurgeActive4947")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Peer4947")));
        REQUIRE(manager.set_active_theme("PurgeActive4947"));
        REQUIRE(manager.purge_theme("PurgeActive4947"));
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_theme("Peer4947") != nullptr);
        CHECK(manager.get_registered_themes().size() == 1);
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): raw->apply_count == 0.
    TEST_CASE("batch4947 failed apply without GUI never invokes registered theme apply") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("NoGuiApply4947");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        CHECK_FALSE(manager.apply_theme("NoGuiApply4947"));
        CHECK(raw->apply_count == 0);
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): manager.get_active_theme() == active_raw.
    TEST_CASE("batch4947 failed apply of peer without GUI preserves existing active selection") {
        Salix::ImGuiThemeManager manager;
        auto active = std::make_unique<MockITheme>("KeepActive4947");
        MockITheme* active_raw = active.get();
        auto peer = std::make_unique<MockITheme>("PeerApply4947");
        MockITheme* peer_raw = peer.get();
        REQUIRE(manager.register_theme(std::move(active)));
        REQUIRE(manager.register_theme(std::move(peer)));
        REQUIRE(manager.set_active_theme("KeepActive4947"));
        CHECK_FALSE(manager.apply_theme("PeerApply4947"));
        CHECK(manager.get_active_theme() == active_raw);
        CHECK(peer_raw->apply_count == 0);
    }

    // QA-006 teaching: Initialization borrows GUI and icon services, and rejects missing GUI. The registry is not a substitute for a valid backend context.
    // Observable (CHECK): raw->save_count == 0.
    TEST_CASE("batch4947 saving non ImGui mock theme is rejected without calling mock serializer") {
        Batch1947ThemeDirectory directory;
        const auto target = directory.path / "mock4947.theme";
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("MockSave4947");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        CHECK_FALSE(manager.save_theme_to_file("MockSave4947", target.string()));
        CHECK(raw->save_count == 0);
        CHECK_FALSE(std::filesystem::exists(target));
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Replace4947") != nullptr.
    TEST_CASE("batch4947 internal loader replacement of active same name clears active selection when not applying") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "replace4947.theme";
        { std::ofstream out(file); out << "name: Replace4947\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Replace4947")));
        REQUIRE(manager.set_active_theme("Replace4947"));
        REQUIRE(manager.get_active_theme() != nullptr);
        REQUIRE(manager.load_internal_theme_from_file(file.string(), false));
        CHECK(manager.get_theme("Replace4947") != nullptr);
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): manager.initialize(nullptr).
    TEST_CASE("batch4947 shutdown after failed null initialization still clears registry and active state") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Shutdown4947")));
        REQUIRE(manager.set_active_theme("Shutdown4947"));
        CHECK_FALSE(manager.initialize(nullptr));
        manager.shutdown();
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_registered_themes().empty());
        CHECK(manager.get_theme("Shutdown4947") == nullptr);
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch5647") {
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch5647 fresh manager starts empty with no active theme") {
        Salix::ImGuiThemeManager manager;
        CHECK(manager.get_registered_themes().empty());
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_theme("Missing5647") == nullptr);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch5647 null registration is rejected without registry mutation") {
        Salix::ImGuiThemeManager manager;
        std::unique_ptr<Salix::ITheme> empty;
        CHECK_FALSE(manager.register_theme(std::move(empty)));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Case5647") != nullptr.
    TEST_CASE("batch5647 case distinct theme names coexist") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Case5647")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("case5647")));
        CHECK(manager.get_theme("Case5647") != nullptr);
        CHECK(manager.get_theme("case5647") != nullptr);
        CHECK(manager.get_registered_themes().size() == 2);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Shared5647") == raw.
    TEST_CASE("batch5647 duplicate registration preserves original theme object") {
        Salix::ImGuiThemeManager manager;
        auto first = std::make_unique<MockITheme>("Shared5647", "first5647.theme");
        MockITheme* raw = first.get();
        REQUIRE(manager.register_theme(std::move(first)));
        CHECK_FALSE(manager.register_theme(std::make_unique<MockITheme>("Shared5647", "second5647.theme")));
        CHECK(manager.get_theme("Shared5647") == raw);
        CHECK(manager.get_theme("Shared5647")->get_file_path() == "first5647.theme");
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().size() == 2.
    TEST_CASE("batch5647 returned theme name vector is an independent snapshot") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("A5647")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("B5647")));
        auto names = manager.get_registered_themes();
        REQUIRE(names.size() == 2);
        names.clear();
        CHECK(manager.get_registered_themes().size() == 2);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch5647 failed active selection preserves established active theme") {
        Salix::ImGuiThemeManager manager;
        auto theme = std::make_unique<MockITheme>("Active5647");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.set_active_theme("Active5647"));
        CHECK_FALSE(manager.set_active_theme("Missing5647"));
        CHECK(manager.get_active_theme() == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == raw.
    TEST_CASE("batch5647 unregistering inactive peer preserves active selection") {
        Salix::ImGuiThemeManager manager;
        auto active = std::make_unique<MockITheme>("KeepActive5647");
        MockITheme* raw = active.get();
        REQUIRE(manager.register_theme(std::move(active)));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("RemovePeer5647")));
        REQUIRE(manager.set_active_theme("KeepActive5647"));
        REQUIRE(manager.unregister_theme("RemovePeer5647"));
        CHECK(manager.get_active_theme() == raw);
        CHECK(manager.get_theme("KeepActive5647") == raw);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch5647 purging active theme clears selection but retains peer") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Purge5647")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Peer5647")));
        REQUIRE(manager.set_active_theme("Purge5647"));
        REQUIRE(manager.purge_theme("Purge5647"));
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_theme("Purge5647") == nullptr);
        CHECK(manager.get_theme("Peer5647") != nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch5647 repeated shutdown clears populated registry and stays idempotent") {
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Shutdown5647")));
        REQUIRE(manager.set_active_theme("Shutdown5647"));
        manager.shutdown();
        CHECK(manager.get_active_theme() == nullptr);
        CHECK(manager.get_registered_themes().empty());
        CHECK_NOTHROW(manager.shutdown());
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch5647 missing file and directory loaders fail without registry mutation") {
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_theme_from_file("Missing5647", "__batch5647_missing_named__.theme", false));
        CHECK_FALSE(manager.load_internal_theme_from_file("__batch5647_missing_internal__.theme", false));
        CHECK_FALSE(manager.load_themes_from_directory("__batch5647_missing_directory__"));
        CHECK(manager.get_registered_themes().empty());
        CHECK(manager.get_active_theme() == nullptr);
    }
}

#include <Salix/input/ImGuiInputManager.h>
#include <Salix/gui/imgui/ImGuiThemeData.h>
#include <Tests/SalixEngine/mocking/gui/MockIGui.h>
#include <Tests/SalixEngine/mocking/gui/MockIFontManager.h>
#include <Tests/SalixEngine/mocking/gui/MockIIconManager.h>
#include <imgui.h>

namespace {
struct Batch6947ThemeManagerContext {
    ImGuiContext* previous_test = ImGui::GetCurrentContext();
    ImGuiContext* previous_engine = Salix::ImGuiInputManager::get_context_for_testing();
    ImGuiContext* owned = ImGui::CreateContext();
    Batch6947ThemeManagerContext() {
        ImGui::SetCurrentContext(owned);
        Salix::ImGuiInputManager::set_context_for_testing(owned);
    }
    ~Batch6947ThemeManagerContext() {
        Salix::ImGuiInputManager::set_context_for_testing(previous_engine);
        ImGui::DestroyContext(owned);
        ImGui::SetCurrentContext(previous_test);
    }
};
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch6947") {
    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): manager.get_active_theme() == nullptr.
    TEST_CASE("batch6947 successful initialization captures GUI and icon manager") {
        Batch6947ThemeManagerContext context;
        MockIIconManager icons;
        MockIGui gui;
        gui.initialize(nullptr, nullptr, nullptr, nullptr, &icons);
        Salix::ImGuiThemeManager manager;
        CHECK(manager.initialize(&gui));
        CHECK(manager.get_active_theme() == nullptr);
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): ImGui::GetStyle().WindowPadding.x == doctest::Approx(before * 1.25f).
    TEST_CASE("batch6947 positive style scale executes ImGui scaling path") {
        Batch6947ThemeManagerContext context;
        Salix::ImGuiThemeManager manager;
        const float before = ImGui::GetStyle().WindowPadding.x;
        manager.apply_style_scale(1.25f);
        CHECK(ImGui::GetStyle().WindowPadding.x == doctest::Approx(before * 1.25f));
        manager.apply_style_scale(1.0f);
        CHECK(ImGui::GetStyle().WindowPadding.x == doctest::Approx(before));
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK_FALSE): manager.apply_theme("Missing6947").
    TEST_CASE("batch6947 apply missing theme after initialization returns false") {
        Batch6947ThemeManagerContext context;
        MockIGui gui;
        gui.initialize(nullptr, nullptr, nullptr, nullptr, nullptr);
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.initialize(&gui));
        CHECK_FALSE(manager.apply_theme("Missing6947"));
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): raw->apply_count == 1.
    TEST_CASE("batch6947 apply registered mock theme delegates and selects active theme") {
        Batch6947ThemeManagerContext context;
        MockIGui gui;
        gui.initialize(nullptr, nullptr, nullptr, nullptr, nullptr);
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.initialize(&gui));
        auto theme = std::make_unique<MockITheme>("MockApply6947");
        MockITheme* raw = theme.get();
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.apply_theme("MockApply6947"));
        CHECK(raw->apply_count == 1);
        CHECK(manager.get_active_theme() == raw);
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): icons.update_calls == 1.
    TEST_CASE("batch6947 actual ImGui theme apply propagates icon paths to icon manager") {
        Batch6947ThemeManagerContext context;
        MockIFontManager fonts;
        MockIIconManager icons;
        MockIGui gui;
        gui.initialize(nullptr, nullptr, nullptr, &fonts, &icons);
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.initialize(&gui));
        auto theme = std::make_unique<Salix::ImGuiTheme>("IconApply6947");
        theme->get_data()->icon_paths["Entity"] = "icons/entity6947.png";
        REQUIRE(manager.register_theme(std::move(theme)));
        REQUIRE(manager.apply_theme("IconApply6947"));
        CHECK(icons.update_calls == 1);
        CHECK(icons.last_update_name == "Entity");
        CHECK(icons.last_update_path == "icons/entity6947.png");
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_active_theme()->get_name() == "InternalApply6947".
    TEST_CASE("batch6947 internal loader can apply valid loaded theme immediately") {
        Batch6947ThemeManagerContext context;
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "apply6947.theme";
        { std::ofstream out(file); out << "name: InternalApply6947\ngui_type: ImGui\n"; }
        MockIGui gui;
        gui.initialize(nullptr, nullptr, nullptr, nullptr, nullptr);
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.initialize(&gui));
        REQUIRE(manager.load_internal_theme_from_file(file.string(), true));
        REQUIRE(manager.get_active_theme() != nullptr);
        CHECK(manager.get_active_theme()->get_name() == "InternalApply6947");
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_active_theme()->get_name() == "NamedApply6947".
    TEST_CASE("batch6947 named loader can apply valid loaded theme immediately") {
        Batch6947ThemeManagerContext context;
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "named_apply6947.theme";
        { std::ofstream out(file); out << "name: FileNameIgnored6947\ngui_type: ImGui\n"; }
        MockIGui gui;
        gui.initialize(nullptr, nullptr, nullptr, nullptr, nullptr);
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.initialize(&gui));
        REQUIRE(manager.load_theme_from_file("NamedApply6947", file.string(), true));
        REQUIRE(manager.get_active_theme() != nullptr);
        CHECK(manager.get_active_theme()->get_name() == "NamedApply6947");
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch6947 internal loader rejects existing malformed YAML") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "malformed_internal6947.theme";
        { std::ofstream out(file); out << "Style: [unterminated\n"; }
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_internal_theme_from_file(file.string(), false));
        CHECK(manager.get_registered_themes().empty());
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Malformed6947") == nullptr.
    TEST_CASE("batch6947 named loader rejects existing malformed YAML") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "malformed_named6947.theme";
        { std::ofstream out(file); out << "Colors: [unterminated\n"; }
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_theme_from_file("Malformed6947", file.string(), false));
        CHECK(manager.get_theme("Malformed6947") == nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("SaveFail6947") != nullptr.
    TEST_CASE("batch6947 saving actual ImGui theme to directory path reports delegated failure") {
        Batch1947ThemeDirectory directory;
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<Salix::ImGuiTheme>("SaveFail6947")));
        CHECK_FALSE(manager.save_theme_to_file("SaveFail6947", directory.path.string()));
        CHECK(manager.get_theme("SaveFail6947") != nullptr);
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch7047") {
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): dynamic_cast<Salix::ImGuiTheme*>(manager.get_theme("Overwrite7047A"))!=nullptr.
    TEST_CASE("batch7047 internal loader overwrites preexisting theme with YAML identity") {
        Batch1947ThemeDirectory directory; const auto file=directory.path/"overwrite7047a.theme";
        {std::ofstream out(file);out<<"name: Overwrite7047A\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Overwrite7047A")));
        REQUIRE(manager.load_internal_theme_from_file(file.string(),false));
        CHECK(dynamic_cast<Salix::ImGuiTheme*>(manager.get_theme("Overwrite7047A"))!=nullptr);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): dynamic_cast<Salix::ImGuiTheme*>(manager.get_theme("Overwrite7047B"))!=nullptr.
    TEST_CASE("batch7047 named loader overwrites preexisting theme with requested identity") {
        Batch1947ThemeDirectory directory; const auto file=directory.path/"overwrite7047b.theme";
        {std::ofstream out(file);out<<"name: FileName7047B\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Overwrite7047B")));
        REQUIRE(manager.load_theme_from_file("Overwrite7047B",file.string(),false));
        CHECK(dynamic_cast<Salix::ImGuiTheme*>(manager.get_theme("Overwrite7047B"))!=nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme()==nullptr.
    TEST_CASE("batch7047 overwriting active internal theme clears stale active pointer") {
        Batch1947ThemeDirectory directory; const auto file=directory.path/"active7047c.theme";
        {std::ofstream out(file);out<<"name: Active7047C\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Active7047C")));
        REQUIRE(manager.set_active_theme("Active7047C")); REQUIRE(manager.get_active_theme()!=nullptr);
        REQUIRE(manager.load_internal_theme_from_file(file.string(),false));
        CHECK(manager.get_active_theme()==nullptr);
    }

    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme()==nullptr.
    TEST_CASE("batch7047 overwriting active named theme clears stale active pointer") {
        Batch1947ThemeDirectory directory; const auto file=directory.path/"active7047d.theme";
        {std::ofstream out(file);out<<"name: Ignored7047D\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Active7047D")));
        REQUIRE(manager.set_active_theme("Active7047D"));
        REQUIRE(manager.load_theme_from_file("Active7047D",file.string(),false));
        CHECK(manager.get_active_theme()==nullptr);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().size()==1.
    TEST_CASE("batch7047 internal overwrite keeps registry size stable") {
        Batch1947ThemeDirectory directory; const auto file=directory.path/"size7047e.theme";
        {std::ofstream out(file);out<<"name: Size7047E\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Size7047E")));
        REQUIRE(manager.load_internal_theme_from_file(file.string(),false));
        CHECK(manager.get_registered_themes().size()==1);
    }

    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Peer7047F")!=nullptr.
    TEST_CASE("batch7047 named overwrite keeps unrelated peer theme registered") {
        Batch1947ThemeDirectory directory; const auto file=directory.path/"peer7047f.theme";
        {std::ofstream out(file);out<<"name: Ignored7047F\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager;
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Overwrite7047F")));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Peer7047F")));
        REQUIRE(manager.load_theme_from_file("Overwrite7047F",file.string(),false));
        CHECK(manager.get_theme("Peer7047F")!=nullptr); CHECK(manager.get_registered_themes().size()==2);
    }

    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): dynamic_cast<Salix::ImGuiTheme*>(manager.get_theme("Directory7047G"))!=nullptr.
    TEST_CASE("batch7047 directory loader overwrites duplicate YAML identity") {
        Batch1947ThemeDirectory directory;
        {std::ofstream out(directory.path/"a.theme");out<<"name: Directory7047G\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Directory7047G")));
        REQUIRE(manager.load_themes_from_directory(directory.path.string()));
        CHECK(dynamic_cast<Salix::ImGuiTheme*>(manager.get_theme("Directory7047G"))!=nullptr);
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): manager.get_active_theme()->get_name()=="Apply7047H".
    TEST_CASE("batch7047 internal overwrite can apply replacement immediately") {
        Batch6947ThemeManagerContext context; Batch1947ThemeDirectory directory; const auto file=directory.path/"apply7047h.theme";
        {std::ofstream out(file);out<<"name: Apply7047H\ngui_type: ImGui\n";}
        MockIGui gui; gui.initialize(nullptr,nullptr,nullptr,nullptr,nullptr); Salix::ImGuiThemeManager manager; REQUIRE(manager.initialize(&gui));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Apply7047H")));
        REQUIRE(manager.load_internal_theme_from_file(file.string(),true)); REQUIRE(manager.get_active_theme()!=nullptr);
        CHECK(manager.get_active_theme()->get_name()=="Apply7047H");
    }

    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK): manager.get_active_theme()->get_name()=="Apply7047I".
    TEST_CASE("batch7047 named overwrite can apply replacement immediately") {
        Batch6947ThemeManagerContext context; Batch1947ThemeDirectory directory; const auto file=directory.path/"apply7047i.theme";
        {std::ofstream out(file);out<<"name: Ignored7047I\ngui_type: ImGui\n";}
        MockIGui gui; gui.initialize(nullptr,nullptr,nullptr,nullptr,nullptr); Salix::ImGuiThemeManager manager; REQUIRE(manager.initialize(&gui));
        REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Apply7047I")));
        REQUIRE(manager.load_theme_from_file("Apply7047I",file.string(),true)); REQUIRE(manager.get_active_theme()!=nullptr);
        CHECK(manager.get_active_theme()->get_name()=="Apply7047I");
    }

    // QA-006 teaching: Initialization borrows GUI and icon services, and rejects missing GUI. The registry is not a substitute for a valid backend context.
    // Observable (CHECK): manager.get_registered_themes().size()==1.
    TEST_CASE("batch7047 repeated named overwrite leaves one latest ImGui theme") {
        Batch1947ThemeDirectory directory; const auto file=directory.path/"repeat7047j.theme";
        {std::ofstream out(file);out<<"name: Ignored7047J\ngui_type: ImGui\n";}
        Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Repeat7047J")));
        REQUIRE(manager.load_theme_from_file("Repeat7047J",file.string(),false));
        REQUIRE(manager.load_theme_from_file("Repeat7047J",file.string(),false));
        CHECK(manager.get_registered_themes().size()==1);
        CHECK(dynamic_cast<Salix::ImGuiTheme*>(manager.get_theme("Repeat7047J"))!=nullptr);
    }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch7478") {
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch7478 fresh manager remains empty") { Salix::ImGuiThemeManager manager; CHECK(manager.get_registered_themes().empty()); CHECK(manager.get_active_theme()==nullptr); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch7478 null registration is rejected") { Salix::ImGuiThemeManager manager; std::unique_ptr<Salix::ITheme> empty; CHECK_FALSE(manager.register_theme(std::move(empty))); CHECK(manager.get_registered_themes().empty()); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): manager.get_theme("Duplicate7478")==raw.
    TEST_CASE("batch7478 duplicate registration preserves original theme") { Salix::ImGuiThemeManager manager; auto first=std::make_unique<MockITheme>("Duplicate7478","first7478.theme"); MockITheme* raw=first.get(); REQUIRE(manager.register_theme(std::move(first))); CHECK_FALSE(manager.register_theme(std::make_unique<MockITheme>("Duplicate7478","second7478.theme"))); CHECK(manager.get_theme("Duplicate7478")==raw); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme()==before.
    TEST_CASE("batch7478 missing active selection preserves current active theme") { Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Active7478"))); REQUIRE(manager.set_active_theme("Active7478")); Salix::ITheme* before=manager.get_active_theme(); CHECK_FALSE(manager.set_active_theme("Missing7478")); CHECK(manager.get_active_theme()==before); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_active_theme()==nullptr.
    TEST_CASE("batch7478 unregistering active theme clears active pointer") { Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Unregister7478"))); REQUIRE(manager.set_active_theme("Unregister7478")); REQUIRE(manager.unregister_theme("Unregister7478")); CHECK(manager.get_active_theme()==nullptr); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_theme("Purge7478")==nullptr.
    TEST_CASE("batch7478 purging active theme clears registry and active pointer") { Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("Purge7478"))); REQUIRE(manager.set_active_theme("Purge7478")); REQUIRE(manager.purge_theme("Purge7478")); CHECK(manager.get_theme("Purge7478")==nullptr); CHECK(manager.get_active_theme()==nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK_FALSE): manager.load_internal_theme_from_file(file.string(),false).
    TEST_CASE("batch7478 malformed internal theme file is rejected") { Batch1947ThemeDirectory directory; const auto file=directory.path/"malformed7478a.theme"; {std::ofstream out(file);out<<"Style: [unterminated\n";} Salix::ImGuiThemeManager manager; CHECK_FALSE(manager.load_internal_theme_from_file(file.string(),false)); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): manager.get_theme("Malformed7478")==nullptr.
    TEST_CASE("batch7478 malformed named theme file is rejected") { Batch1947ThemeDirectory directory; const auto file=directory.path/"malformed7478b.theme"; {std::ofstream out(file);out<<"Colors: [unterminated\n";} Salix::ImGuiThemeManager manager; CHECK_FALSE(manager.load_theme_from_file("Malformed7478",file.string(),false)); CHECK(manager.get_theme("Malformed7478")==nullptr); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK_FALSE): manager.save_theme_to_file("Missing7478",(directory.path/"missing7478.theme").string()).
    TEST_CASE("batch7478 saving missing theme is rejected") { Batch1947ThemeDirectory directory; Salix::ImGuiThemeManager manager; CHECK_FALSE(manager.save_theme_to_file("Missing7478",(directory.path/"missing7478.theme").string())); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): manager.get_registered_themes().empty().
    TEST_CASE("batch7478 shutdown clears multiple registered themes") { Salix::ImGuiThemeManager manager; REQUIRE(manager.register_theme(std::make_unique<MockITheme>("A7478"))); REQUIRE(manager.register_theme(std::make_unique<MockITheme>("B7478"))); REQUIRE(manager.set_active_theme("B7478")); manager.shutdown(); CHECK(manager.get_registered_themes().empty()); CHECK(manager.get_active_theme()==nullptr); }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch7878") {
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): dynamic_cast<Salix::ImGuiTheme*>(m.get_theme("Named7878"))!=nullptr.
    TEST_CASE("batch7878 named loader replaces existing requested theme identity") { Batch1947ThemeDirectory d;auto f=d.path/"named7878.theme";{std::ofstream o(f);o<<"name: Ignored7878\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.register_theme(std::make_unique<MockITheme>("Named7878")));REQUIRE(m.load_theme_from_file("Named7878",f.string(),false));CHECK(dynamic_cast<Salix::ImGuiTheme*>(m.get_theme("Named7878"))!=nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): dynamic_cast<Salix::ImGuiTheme*>(m.get_theme("Internal7878"))!=nullptr.
    TEST_CASE("batch7878 internal loader replaces existing YAML theme identity") { Batch1947ThemeDirectory d;auto f=d.path/"internal7878.theme";{std::ofstream o(f);o<<"name: Internal7878\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.register_theme(std::make_unique<MockITheme>("Internal7878")));REQUIRE(m.load_internal_theme_from_file(f.string(),false));CHECK(dynamic_cast<Salix::ImGuiTheme*>(m.get_theme("Internal7878"))!=nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_active_theme()->get_name()=="Apply7878".
    TEST_CASE("batch7878 named loader can immediately apply with live context") { Batch6947ThemeManagerContext c;Batch1947ThemeDirectory d;auto f=d.path/"apply7878.theme";{std::ofstream o(f);o<<"name: Ignored7878\ngui_type: ImGui\n";}MockIGui gui;gui.initialize(nullptr,nullptr,nullptr,nullptr,nullptr);Salix::ImGuiThemeManager m;REQUIRE(m.initialize(&gui));REQUIRE(m.load_theme_from_file("Apply7878",f.string(),true));REQUIRE(m.get_active_theme());CHECK(m.get_active_theme()->get_name()=="Apply7878"); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_active_theme()->get_name()=="InternalApply7878".
    TEST_CASE("batch7878 internal loader can immediately apply with live context") { Batch6947ThemeManagerContext c;Batch1947ThemeDirectory d;auto f=d.path/"internal_apply7878.theme";{std::ofstream o(f);o<<"name: InternalApply7878\ngui_type: ImGui\n";}MockIGui gui;gui.initialize(nullptr,nullptr,nullptr,nullptr,nullptr);Salix::ImGuiThemeManager m;REQUIRE(m.initialize(&gui));REQUIRE(m.load_internal_theme_from_file(f.string(),true));REQUIRE(m.get_active_theme());CHECK(m.get_active_theme()->get_name()=="InternalApply7878"); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("Peer7878")!=nullptr.
    TEST_CASE("batch7878 malformed named loader preserves existing peer") { Batch1947ThemeDirectory d;auto f=d.path/"bad7878.theme";{std::ofstream o(f);o<<"Colors: [unterminated\n";}Salix::ImGuiThemeManager m;REQUIRE(m.register_theme(std::make_unique<MockITheme>("Peer7878")));CHECK_FALSE(m.load_theme_from_file("Bad7878",f.string(),false));CHECK(m.get_theme("Peer7878")!=nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_registered_themes().empty().
    TEST_CASE("batch7878 malformed internal loader leaves registry unchanged") { Batch1947ThemeDirectory d;auto f=d.path/"badinternal7878.theme";{std::ofstream o(f);o<<"Style: [unterminated\n";}Salix::ImGuiThemeManager m;CHECK_FALSE(m.load_internal_theme_from_file(f.string(),false));CHECK(m.get_registered_themes().empty()); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_active_theme()==nullptr.
    TEST_CASE("batch7878 purge active loaded theme clears active selection") { Batch1947ThemeDirectory d;auto f=d.path/"purge7878.theme";{std::ofstream o(f);o<<"name: Purge7878\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(f.string(),false));REQUIRE(m.set_active_theme("Purge7878"));REQUIRE(m.purge_theme("Purge7878"));CHECK(m.get_active_theme()==nullptr);CHECK(m.get_theme("Purge7878")==nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): std::filesystem::is_regular_file(out).
    TEST_CASE("batch7878 save loaded theme delegates to ImGui theme serializer") { Batch1947ThemeDirectory d;auto source=d.path/"source7878.theme",out=d.path/"saved7878.theme";{std::ofstream o(source);o<<"name: Save7878\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(source.string(),false));REQUIRE(m.save_theme_to_file("Save7878",out.string()));CHECK(std::filesystem::is_regular_file(out)); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): m.get_registered_themes().size()==1.
    TEST_CASE("batch7878 repeated named overwrite retains one registry entry") { Batch1947ThemeDirectory d;auto f=d.path/"repeat7878.theme";{std::ofstream o(f);o<<"name: Ignored7878\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_theme_from_file("Repeat7878",f.string(),false));REQUIRE(m.load_theme_from_file("Repeat7878",f.string(),false));CHECK(m.get_registered_themes().size()==1); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_active_theme()==nullptr.
    TEST_CASE("batch7878 shutdown after applied loaded theme clears all state") { Batch6947ThemeManagerContext c;Batch1947ThemeDirectory d;auto f=d.path/"shutdown7878.theme";{std::ofstream o(f);o<<"name: Shutdown7878\ngui_type: ImGui\n";}MockIGui gui;gui.initialize(nullptr,nullptr,nullptr,nullptr,nullptr);Salix::ImGuiThemeManager m;REQUIRE(m.initialize(&gui));REQUIRE(m.load_internal_theme_from_file(f.string(),true));m.shutdown();CHECK(m.get_active_theme()==nullptr);CHECK(m.get_registered_themes().empty()); }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch8078") {
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("A8078")!=nullptr.
    TEST_CASE("batch8078 internal load registers one minimal theme") { Batch1947ThemeDirectory d; auto f=d.path/"a8078.theme"; {std::ofstream o(f);o<<"name: A8078\ngui_type: ImGui\n";} Salix::ImGuiThemeManager m; REQUIRE(m.load_internal_theme_from_file(f.string(),false)); CHECK(m.get_theme("A8078")!=nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("B8078")!=nullptr.
    TEST_CASE("batch8078 named load uses requested registry identity") { Batch1947ThemeDirectory d; auto f=d.path/"b8078.theme"; {std::ofstream o(f);o<<"name: Ignored8078\ngui_type: ImGui\n";} Salix::ImGuiThemeManager m; REQUIRE(m.load_theme_from_file("B8078",f.string(),false)); CHECK(m.get_theme("B8078")!=nullptr); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): m.get_registered_themes().size()==1.
    TEST_CASE("batch8078 repeated internal overwrite keeps one entry") { Batch1947ThemeDirectory d; auto f=d.path/"c8078.theme"; {std::ofstream o(f);o<<"name: C8078\ngui_type: ImGui\n";} Salix::ImGuiThemeManager m; REQUIRE(m.load_internal_theme_from_file(f.string(),false)); REQUIRE(m.load_internal_theme_from_file(f.string(),false)); CHECK(m.get_registered_themes().size()==1); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK): m.get_registered_themes().size()==1.
    TEST_CASE("batch8078 repeated named overwrite keeps one entry") { Batch1947ThemeDirectory d; auto f=d.path/"d8078.theme"; {std::ofstream o(f);o<<"name: IgnoreD8078\ngui_type: ImGui\n";} Salix::ImGuiThemeManager m; REQUIRE(m.load_theme_from_file("D8078",f.string(),false)); REQUIRE(m.load_theme_from_file("D8078",f.string(),false)); CHECK(m.get_registered_themes().size()==1); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_registered_themes().empty().
    TEST_CASE("batch8078 malformed internal file leaves registry empty") { Batch1947ThemeDirectory d; auto f=d.path/"bad8078.theme"; {std::ofstream o(f);o<<"Style: [bad\n";} Salix::ImGuiThemeManager m; CHECK_FALSE(m.load_internal_theme_from_file(f.string(),false)); CHECK(m.get_registered_themes().empty()); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("Bad8078")==nullptr.
    TEST_CASE("batch8078 malformed named file leaves requested key absent") { Batch1947ThemeDirectory d; auto f=d.path/"badnamed8078.theme"; {std::ofstream o(f);o<<"Colors: [bad\n";} Salix::ImGuiThemeManager m; CHECK_FALSE(m.load_theme_from_file("Bad8078",f.string(),false)); CHECK(m.get_theme("Bad8078")==nullptr); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.unregister_theme("Missing8078").
    TEST_CASE("batch8078 unregister missing theme remains false") { Salix::ImGuiThemeManager m; CHECK_FALSE(m.unregister_theme("Missing8078")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.purge_theme("Missing8078").
    TEST_CASE("batch8078 purge missing theme remains false") { Salix::ImGuiThemeManager m; CHECK_FALSE(m.purge_theme("Missing8078")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): m.get_active_theme()==nullptr.
    TEST_CASE("batch8078 missing active selection leaves null active pointer") { Salix::ImGuiThemeManager m; CHECK_FALSE(m.set_active_theme("Missing8078")); CHECK(m.get_active_theme()==nullptr); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): m.get_registered_themes().empty().
    TEST_CASE("batch8078 shutdown empty manager remains idempotent") { Salix::ImGuiThemeManager m; m.shutdown(); m.shutdown(); CHECK(m.get_registered_themes().empty()); CHECK(m.get_active_theme()==nullptr); }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch8278") {
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK_FALSE): m.register_theme(std::move(t)).
    TEST_CASE("batch8278 theme manager rejects null registration") { Salix::ImGuiThemeManager m;std::unique_ptr<Salix::ITheme> t;CHECK_FALSE(m.register_theme(std::move(t))); }
    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK_FALSE): m.apply_theme("Missing8278").
    TEST_CASE("batch8278 theme manager rejects missing apply") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.apply_theme("Missing8278")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.set_active_theme("Missing8278").
    TEST_CASE("batch8278 theme manager rejects missing active selection") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.set_active_theme("Missing8278")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.purge_theme("Missing8278").
    TEST_CASE("batch8278 theme manager rejects missing purge") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.purge_theme("Missing8278")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.unregister_theme("Missing8278").
    TEST_CASE("batch8278 theme manager rejects missing unregister") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.unregister_theme("Missing8278")); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("Internal8278")!=nullptr.
    TEST_CASE("batch8278 theme manager loads minimal internal theme") { Batch1947ThemeDirectory d;auto p=d.path/"i8278.theme";{std::ofstream o(p);o<<"name: Internal8278\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(p.string(),false));CHECK(m.get_theme("Internal8278")!=nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("Named8278")!=nullptr.
    TEST_CASE("batch8278 theme manager loads requested named theme") { Batch1947ThemeDirectory d;auto p=d.path/"n8278.theme";{std::ofstream o(p);o<<"name: File8278\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_theme_from_file("Named8278",p.string(),false));CHECK(m.get_theme("Named8278")!=nullptr); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK_FALSE): m.load_internal_theme_from_file(p.string(),false).
    TEST_CASE("batch8278 theme manager malformed internal theme remains false") { Batch1947ThemeDirectory d;auto p=d.path/"bad8278.theme";{std::ofstream o(p);o<<"Colors: [bad\n";}Salix::ImGuiThemeManager m;CHECK_FALSE(m.load_internal_theme_from_file(p.string(),false)); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_registered_themes().size()==1.
    TEST_CASE("batch8278 theme manager repeated internal load keeps one identity") { Batch1947ThemeDirectory d;auto p=d.path/"dup8278.theme";{std::ofstream o(p);o<<"name: Dup8278\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(p.string(),false));REQUIRE(m.load_internal_theme_from_file(p.string(),false));CHECK(m.get_registered_themes().size()==1); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_registered_themes().empty().
    TEST_CASE("batch8278 theme manager shutdown clears loaded registry") { Batch1947ThemeDirectory d;auto p=d.path/"s8278.theme";{std::ofstream o(p);o<<"name: Shutdown8278\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(p.string(),false));m.shutdown();CHECK(m.get_registered_themes().empty()); }
}

TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch8378") {
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK_FALSE): m.register_theme(std::move(t)).
    TEST_CASE("batch8378 manager null theme registration remains false") { Salix::ImGuiThemeManager m;std::unique_ptr<Salix::ITheme> t;CHECK_FALSE(m.register_theme(std::move(t))); }
    // QA-006 teaching: Applying a named theme requires a registered entry and GUI; delegate to its apply operation and available icon/font services. Style scale removes previous scale before applying the next; tests observe only requested state/fields.
    // Observable (CHECK_FALSE): m.apply_theme("Missing8378").
    TEST_CASE("batch8378 manager missing apply remains false") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.apply_theme("Missing8378")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.set_active_theme("Missing8378").
    TEST_CASE("batch8378 manager missing set active remains false") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.set_active_theme("Missing8378")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.purge_theme("Missing8378").
    TEST_CASE("batch8378 manager missing purge remains false") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.purge_theme("Missing8378")); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK_FALSE): m.unregister_theme("Missing8378").
    TEST_CASE("batch8378 manager missing unregister remains false") { Salix::ImGuiThemeManager m;CHECK_FALSE(m.unregister_theme("Missing8378")); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("A8378")!=nullptr.
    TEST_CASE("batch8378 manager loads minimal internal theme") { Batch1947ThemeDirectory d;auto p=d.path/"a8378.theme";{std::ofstream o(p);o<<"name: A8378\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(p.string(),false));CHECK(m.get_theme("A8378")!=nullptr); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_theme("B8378")!=nullptr.
    TEST_CASE("batch8378 manager named load uses requested identity") { Batch1947ThemeDirectory d;auto p=d.path/"b8378.theme";{std::ofstream o(p);o<<"name: File8378\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_theme_from_file("B8378",p.string(),false));CHECK(m.get_theme("B8378")!=nullptr); }
    // QA-006 teaching: Registry accepts a nonnull uniquely named theme by ownership transfer; duplicates leave the original identity intact. Queries borrow entries and enumerate independent names.
    // Observable (CHECK_FALSE): m.load_internal_theme_from_file(p.string(),false).
    TEST_CASE("batch8378 manager malformed theme remains false") { Batch1947ThemeDirectory d;auto p=d.path/"bad8378.theme";{std::ofstream o(p);o<<"Colors: [bad\n";}Salix::ImGuiThemeManager m;CHECK_FALSE(m.load_internal_theme_from_file(p.string(),false)); }
    // QA-006 teaching: File loading delegates YAML parsing to a new owned theme; internal names follow YAML while explicit loader names follow the caller. Save requires a registered concrete ImGuiTheme and nonempty destination. Missing/malformed input is checked before the relevant registry action.
    // Observable (CHECK): m.get_registered_themes().size()==1.
    TEST_CASE("batch8378 manager duplicate load retains one theme") { Batch1947ThemeDirectory d;auto p=d.path/"dup8378.theme";{std::ofstream o(p);o<<"name: Dup8378\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(p.string(),false));REQUIRE(m.load_internal_theme_from_file(p.string(),false));CHECK(m.get_registered_themes().size()==1); }
    // QA-006 teaching: The active pointer borrows the owned registry entry. Invalid selection must preserve valid selection where tested; removal of active theme or shutdown clears it before object lifetime ends.
    // Observable (CHECK): m.get_registered_themes().empty().
    TEST_CASE("batch8378 manager shutdown clears registry") { Batch1947ThemeDirectory d;auto p=d.path/"s8378.theme";{std::ofstream o(p);o<<"name: Shutdown8378\ngui_type: ImGui\n";}Salix::ImGuiThemeManager m;REQUIRE(m.load_internal_theme_from_file(p.string(),false));m.shutdown();CHECK(m.get_registered_themes().empty()); }
}


TEST_SUITE("Salix::gui::ImGuiThemeManagerBatch8678") {
    // QA-006 teaching: The registration failure hook exercises the existing loader failure branch after YAML decoding; inspect the checked cleanup/result, rather than assuming successful registration.
    // Observable (CHECK): manager.get_theme("Internal8678") == nullptr.
    TEST_CASE("batch8678 forced internal theme registration failure reaches loader error branch") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "internal8678.theme";
        { std::ofstream out(file); out << "name: Internal8678\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager::set_force_registration_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::ImGuiThemeManager::set_force_registration_failure_for_testing(false); }
        } reset;
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_internal_theme_from_file(file.string(), false));
        CHECK(manager.get_theme("Internal8678") == nullptr);
    }

    // QA-006 teaching: The registration failure hook exercises the existing loader failure branch after YAML decoding; inspect the checked cleanup/result, rather than assuming successful registration.
    // Observable (CHECK): manager.get_theme("Named8678") == nullptr.
    TEST_CASE("batch8678 forced named theme registration failure reaches loader cleanup branch") {
        Batch1947ThemeDirectory directory;
        const auto file = directory.path / "named8678.theme";
        { std::ofstream out(file); out << "name: Ignored8678\ngui_type: ImGui\n"; }
        Salix::ImGuiThemeManager::set_force_registration_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::ImGuiThemeManager::set_force_registration_failure_for_testing(false); }
        } reset;
        Salix::ImGuiThemeManager manager;
        CHECK_FALSE(manager.load_theme_from_file("Named8678", file.string(), false));
        CHECK(manager.get_theme("Named8678") == nullptr);
    }
}
