// QA-006 teaching: MockIThemeData is a value-only theme descriptor, not a theme loader or style applicator.
// QA-006 teaching: Name and GUI backend are independent owned strings, including edge-case text unsuitable for later IO.
#include <doctest.h>
#include <Salix/gui/IThemeData.h>
#include <Tests/SalixEngine/mocking/gui/MockIThemeData.h>
#include <memory>

TEST_SUITE("Salix::gui::IThemeDataBatch1447") {
    // QA-006 teaching: Read name and GUI backend through the abstract interface so callers can distinguish identity from renderer-specific applicability.
    TEST_CASE("theme data interface exposes configured name and GUI type") {
        MockIThemeData data("Dark", "ImGui");
        Salix::IThemeData* interface_ptr = &data;
        CHECK(interface_ptr->get_name() == "Dark");
        CHECK(interface_ptr->get_gui_type() == "ImGui");
    }

    // QA-006 teaching: An empty theme name must not clear or replace the separately stored GUI backend value.
    TEST_CASE("theme data permits empty name without changing GUI type") {
        MockIThemeData data("", "ImGui");
        CHECK(data.get_name().empty());
        CHECK(data.get_gui_type() == "ImGui");
    }

    // QA-006 teaching: An empty backend identifier must be preserved without implicitly renaming the theme.
    TEST_CASE("theme data permits empty GUI type without changing name") {
        MockIThemeData data("Theme", "");
        CHECK(data.get_name() == "Theme");
        CHECK(data.get_gui_type().empty());
    }

    // QA-006 teaching: Changing theme identity is a field-level update and should be visible through the same interface.
    TEST_CASE("theme data name mutation is independently observable") {
        MockIThemeData data("Old", "MockGui");
        data.set_name("New");
        CHECK(data.get_name() == "New");
        CHECK(data.get_gui_type() == "MockGui");
    }

    // QA-006 teaching: Changing the backend identifier cannot implicitly overwrite theme name metadata.
    TEST_CASE("theme data GUI type mutation is independently observable") {
        MockIThemeData data("Theme", "OldGui");
        data.set_gui_type("NewGui");
        CHECK(data.get_name() == "Theme");
        CHECK(data.get_gui_type() == "NewGui");
    }

    // QA-006 teaching: The getter returns a reference to owned name storage; replacing content changes the observed string without replacing the descriptor.
    TEST_CASE("theme data name getter returns stable internal storage across replacement") {
        MockIThemeData data("Short", "Gui");
        const std::string* storage = &data.get_name();
        data.set_name("LongerThemeName");
        CHECK(&data.get_name() == storage);
        CHECK(*storage == "LongerThemeName");
    }

    // QA-006 teaching: The GUI type getter similarly exposes current internal storage rather than a stale constructor snapshot.
    TEST_CASE("theme data GUI type getter returns stable internal storage across replacement") {
        MockIThemeData data("Theme", "A");
        const std::string* storage = &data.get_gui_type();
        data.set_gui_type("DifferentGui");
        CHECK(&data.get_gui_type() == storage);
        CHECK(*storage == "DifferentGui");
    }

    // QA-006 teaching: Two descriptors with separate names must remain independent after mutations.
    TEST_CASE("separate theme data instances keep independent names") {
        MockIThemeData first("First", "Gui");
        MockIThemeData second("Second", "Gui");
        first.set_name("Changed");
        CHECK(first.get_name() == "Changed");
        CHECK(second.get_name() == "Second");
    }

    // QA-006 teaching: Separate instances must own GUI backend identifiers independently as well.
    TEST_CASE("separate theme data instances keep independent GUI types") {
        MockIThemeData first("One", "GuiA");
        MockIThemeData second("Two", "GuiB");
        first.set_gui_type("ChangedA");
        CHECK(second.get_gui_type() == "GuiB");
    }

    // QA-006 teaching: Delete through IThemeData to verify the abstract interface supports proper derived cleanup.
    TEST_CASE("theme data interface supports polymorphic destruction") {
        std::unique_ptr<Salix::IThemeData> data =
            std::make_unique<MockIThemeData>("PolyTheme", "MockGui");
        REQUIRE(data != nullptr);
        CHECK(data->get_name() == "PolyTheme");
        CHECK(data->get_gui_type() == "MockGui");
    }
}

TEST_SUITE("Salix::gui::IThemeDataBatch6647") {
    // QA-006 teaching: The mock's default name/backend are stable fixture choices and not required editor preferences.
    TEST_CASE("batch6647 default mock theme data remains canonical") {
        MockIThemeData data;
        CHECK(data.get_name() == "MockThemeData");
        CHECK(data.get_gui_type() == "MockGui");
    }

    // QA-006 teaching: Both descriptor fields may be explicitly empty simultaneously without constructor normalization.
    TEST_CASE("batch6647 both strings may be empty simultaneously") {
        MockIThemeData data("", "");
        CHECK(data.get_name().empty());
        CHECK(data.get_gui_type().empty());
    }

    // QA-006 teaching: Punctuation, spaces and traversal-looking name text are stored literally; no file resolution is being tested.
    TEST_CASE("batch6647 name preserves spaces punctuation and traversal text") {
        MockIThemeData data;
        data.set_name("../Theme #6647");
        CHECK(data.get_name() == "../Theme #6647");
    }

    // QA-006 teaching: Backend identifiers can carry punctuation as ordinary metadata without forced normalization.
    TEST_CASE("batch6647 GUI type preserves spaces and punctuation") {
        MockIThemeData data;
        data.set_gui_type("Mock GUI #6647");
        CHECK(data.get_gui_type() == "Mock GUI #6647");
    }

    // QA-006 teaching: Embedded NUL in theme name must survive C++ string storage, though downstream C interfaces require separate care.
    TEST_CASE("batch6647 name preserves embedded null bytes") {
        MockIThemeData data;
        data.set_name(std::string("Theme\0Data", 10));
        CHECK(data.get_name().size() == 10);
        CHECK(data.get_name()[5] == '\0');
    }

    // QA-006 teaching: Embedded NUL in backend text must not be silently truncated by the mock value getter.
    TEST_CASE("batch6647 GUI type preserves embedded null bytes") {
        MockIThemeData data;
        data.set_gui_type(std::string("Gui\0Type", 8));
        CHECK(data.get_gui_type().size() == 8);
        CHECK(data.get_gui_type()[3] == '\0');
    }

    // QA-006 teaching: After copying a descriptor, source-name mutation must not alter the copied object's name.
    TEST_CASE("batch6647 copy remains independent after source name mutation") {
        MockIThemeData source("Source6647", "Gui6647");
        MockIThemeData copy = source;
        source.set_name("Changed6647");
        CHECK(copy.get_name() == "Source6647");
        CHECK(copy.get_gui_type() == "Gui6647");
    }

    // QA-006 teaching: After copying a descriptor, source-backend mutation must not alter the copied backend value.
    TEST_CASE("batch6647 copy remains independent after source GUI type mutation") {
        MockIThemeData source("Source6647", "Gui6647");
        MockIThemeData copy = source;
        source.set_gui_type("ChangedGui6647");
        CHECK(copy.get_name() == "Source6647");
        CHECK(copy.get_gui_type() == "Gui6647");
    }

    // QA-006 teaching: Assignment must replace both owned strings, not retain one stale field from the destination.
    TEST_CASE("batch6647 assignment replaces both owned strings") {
        MockIThemeData source("Assigned6647", "AssignedGui6647");
        MockIThemeData destination("Old6647", "OldGui6647");
        destination = source;
        CHECK(destination.get_name() == "Assigned6647");
        CHECK(destination.get_gui_type() == "AssignedGui6647");
    }

    // QA-006 teaching: Access through IThemeData after concrete mutations must observe the updated name and GUI type.
    TEST_CASE("batch6647 base interface observes later concrete mutations") {
        MockIThemeData data("Before6647", "BeforeGui6647");
        Salix::IThemeData& interface = data;
        data.set_name("After6647");
        data.set_gui_type("AfterGui6647");
        CHECK(interface.get_name() == "After6647");
        CHECK(interface.get_gui_type() == "AfterGui6647");
    }
}
