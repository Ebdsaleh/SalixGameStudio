// QA-006 teaching: MockIFont owns a copied MockIFontData descriptor and a separate family string.
// QA-006 teaching: Its ImFont* is an opaque non-owning pointer; no ImGui atlas or resource lifecycle is created here.
#include <doctest.h>
#include <Salix/gui/IFont.h>
#include <Tests/SalixEngine/mocking/gui/MockIFont.h>
#include <Tests/SalixEngine/mocking/gui/MockIFontData.h>
#include <memory>
#include <cstdint>
#include <string>

TEST_SUITE("Salix::gui::IFontBatch1447") {
    // QA-006 teaching: Use IFont virtual access to observe logical name, family and owned font-data descriptor together.
    TEST_CASE("font interface exposes configured name family and data") {
        MockIFont font("Body_16px", "Body", 16.0f);
        Salix::IFont* interface_ptr = &font;
        CHECK(interface_ptr->get_name() == "Body_16px");
        CHECK(interface_ptr->get_family() == "Body");
        REQUIRE(interface_ptr->get_data() != nullptr);
        CHECK(interface_ptr->get_data()->get_font_size() == doctest::Approx(16.0f));
    }

    // QA-006 teaching: Changing family classification must not alter the font's identity or configured size.
    TEST_CASE("font family setter updates family without changing font identity") {
        MockIFont font("Body_16px", "Body", 16.0f);
        font.set_family("Readable");
        CHECK(font.get_family() == "Readable");
        CHECK(font.get_name() == "Body_16px");
    }

    // QA-006 teaching: Before replacement, get_data must point to the same owned descriptor; callers must not assume this address survives set_data.
    TEST_CASE("font data pointer is stable until data replacement") {
        MockIFont font("Body_16px", "Body", 16.0f);
        Salix::IFontData* first = font.get_data();
        REQUIRE(first != nullptr);
        first->set_font_size(18.0f);
        CHECK(font.get_data() == first);
        CHECK(font.get_data()->get_font_size() == doctest::Approx(18.0f));
    }

    // QA-006 teaching: set_data must copy all fields from the supplied IFontData, allowing caller-owned source metadata to expire afterward.
    TEST_CASE("font set data copies incoming font data contract") {
        MockIFont font("Old", "Family", 12.0f);
        MockIFontData replacement("New", "new.ttf", 30.0f, "ImGui");
        font.set_data(&replacement);
        REQUIRE(font.get_data() != nullptr);
        CHECK(font.get_name() == "New");
        CHECK(font.get_data()->get_file_path() == "new.ttf");
        CHECK(font.get_data()->get_font_size() == doctest::Approx(30.0f));
        CHECK(font.get_data()->get_gui_type() == "ImGui");
    }

    // QA-006 teaching: Passing null to set_data must leave the existing owned metadata intact rather than dropping the font descriptor.
    TEST_CASE("font set data ignores null replacement") {
        MockIFont font("Keep", "Family", 14.0f);
        Salix::IFontData* before = font.get_data();
        font.set_data(nullptr);
        CHECK(font.get_data() == before);
        CHECK(font.get_name() == "Keep");
    }

    // QA-006 teaching: After copying source metadata, subsequent source mutation must not change the font's owned data snapshot.
    TEST_CASE("font data copy remains independent from source after replacement") {
        MockIFont font("Old", "Family", 12.0f);
        MockIFontData replacement("Copied", "copied.ttf", 20.0f, "Mock");
        font.set_data(&replacement);
        replacement.set_font_size(99.0f);
        replacement.set_name("ChangedSource");
        CHECK(font.get_name() == "Copied");
        CHECK(font.get_data()->get_font_size() == doctest::Approx(20.0f));
    }

    // QA-006 teaching: A freshly constructed fake has no attached ImGui font pointer; GUI resource attachment is a separate operation.
    TEST_CASE("font ImGui pointer defaults to null") {
        MockIFont font;
        Salix::IFont* interface_ptr = &font;
        CHECK(interface_ptr->get_imgui_font_ptr() == nullptr);
    }

    // QA-006 teaching: An opaque ImFont address is carried unchanged without dereferencing, allocating or taking ownership of it.
    TEST_CASE("font ImGui pointer transports exact opaque font address") {
        MockIFont font;
        ImFont* fake = reinterpret_cast<ImFont*>(static_cast<uintptr_t>(0x1234));
        font.set_imgui_font_ptr(fake);
        CHECK(font.get_imgui_font_ptr() == fake);
    }

    // QA-006 teaching: Separate fonts may share family strings yet keep independent names, sizes and font data.
    TEST_CASE("separate font instances keep independent family and data state") {
        MockIFont first("First", "Sans", 12.0f);
        MockIFont second("Second", "Mono", 24.0f);
        first.set_family("Serif");
        first.get_data()->set_font_size(18.0f);
        CHECK(second.get_family() == "Mono");
        CHECK(second.get_data()->get_font_size() == doctest::Approx(24.0f));
    }

    // QA-006 teaching: Deleting a MockIFont through IFont checks virtual destruction of the owned descriptor.
    TEST_CASE("font interface supports polymorphic destruction") {
        std::unique_ptr<Salix::IFont> font =
            std::make_unique<MockIFont>("Poly", "Family", 15.0f);
        REQUIRE(font != nullptr);
        CHECK(font->get_name() == "Poly");
        font->set_family("Changed");
        CHECK(font->get_family() == "Changed");
    }
}

TEST_SUITE("Salix::gui::IFontBatch6547") {
    // QA-006 teaching: Pin the mock's default identity/family/data contract so downstream fixtures have predictable starting values.
    TEST_CASE("batch6547 default mock font identity family and data remain canonical") {
        MockIFont font;
        CHECK(font.get_name() == "MockFont");
        CHECK(font.get_family() == "MockFamily");
        REQUIRE(font.get_data() != nullptr);
        CHECK(font.get_data()->get_font_size() == doctest::Approx(16.0f));
    }

    // QA-006 teaching: An empty family label is stored without clearing the owned font descriptor.
    TEST_CASE("batch6547 empty family is stored independently from font data") {
        MockIFont font("Name6547", "Family6547", 18.0f);
        font.set_family("");
        CHECK(font.get_family().empty());
        CHECK(font.get_name() == "Name6547");
        CHECK(font.get_data()->get_font_size() == doctest::Approx(18.0f));
    }

    // QA-006 teaching: Replacing font data must not unintentionally rewrite the independent family classification.
    TEST_CASE("batch6547 replacing data preserves existing family") {
        MockIFont font("Old6547", "Family6547", 12.0f);
        MockIFontData replacement("New6547", "new6547.ttf", 22.0f, "Gui6547");
        font.set_data(&replacement);
        CHECK(font.get_family() == "Family6547");
        CHECK(font.get_name() == "New6547");
        CHECK(font.get_data()->get_gui_type() == "Gui6547");
    }

    // QA-006 teaching: A later valid replacement supersedes the earlier copied descriptor in all fields.
    TEST_CASE("batch6547 second data replacement completely replaces first copied data") {
        MockIFont font;
        MockIFontData first("First6547", "first.ttf", 10.0f, "A");
        MockIFontData second("Second6547", "second.ttf", 20.0f, "B");
        font.set_data(&first);
        font.set_data(&second);
        CHECK(font.get_name() == "Second6547");
        CHECK(font.get_data()->get_file_path() == "second.ttf");
        CHECK(font.get_data()->get_font_size() == doctest::Approx(20.0f));
        CHECK(font.get_data()->get_gui_type() == "B");
    }

    // QA-006 teaching: After a successful replacement, null input must not destroy that valid snapshot.
    TEST_CASE("batch6547 null replacement after valid replacement preserves copied data") {
        MockIFont font;
        MockIFontData replacement("Keep6547", "keep.ttf", 19.0f, "KeepGui");
        font.set_data(&replacement);
        font.set_data(nullptr);
        CHECK(font.get_name() == "Keep6547");
        CHECK(font.get_data()->get_file_path() == "keep.ttf");
        CHECK(font.get_data()->get_font_size() == doctest::Approx(19.0f));
    }

    // QA-006 teaching: GUI type is also copied; changing source backend after set_data cannot change owned font metadata.
    TEST_CASE("batch6547 source changes after replacement never affect copied GUI type") {
        MockIFont font;
        MockIFontData replacement("Copy6547", "copy.ttf", 15.0f, "OriginalGui");
        font.set_data(&replacement);
        replacement.set_gui_type("ChangedGui");
        CHECK(font.get_data()->get_gui_type() == "OriginalGui");
    }

    // QA-006 teaching: Family text is held in std::string and retains embedded null even if a C UI API would truncate it.
    TEST_CASE("batch6547 family preserves embedded null bytes as owned string") {
        MockIFont font;
        font.set_family(std::string("Fam\0ily", 7));
        CHECK(font.get_family().size() == 7);
        CHECK(font.get_family()[3] == '\0');
    }

    // QA-006 teaching: The borrowed ImFont address can be set and explicitly cleared; the fake never deletes it.
    TEST_CASE("batch6547 opaque ImGui pointer can be set then cleared") {
        MockIFont font;
        ImFont* fake = reinterpret_cast<ImFont*>(static_cast<uintptr_t>(0x6547));
        font.set_imgui_font_ptr(fake);
        REQUIRE(font.get_imgui_font_ptr() == fake);
        font.set_imgui_font_ptr(nullptr);
        CHECK(font.get_imgui_font_ptr() == nullptr);
    }

    // QA-006 teaching: Equal family labels do not imply shared font-data ownership between separate font objects.
    TEST_CASE("batch6547 two fonts may share family text while retaining independent data") {
        MockIFont first("First6547", "Shared", 11.0f);
        MockIFont second("Second6547", "Shared", 22.0f);
        CHECK(first.get_family() == second.get_family());
        CHECK(first.get_name() != second.get_name());
        CHECK(first.get_data()->get_font_size() == doctest::Approx(11.0f));
        CHECK(second.get_data()->get_font_size() == doctest::Approx(22.0f));
    }

    // QA-006 teaching: Virtual setter/getter calls through IFont must act on the same concrete family and data state.
    TEST_CASE("batch6547 base interface family setter and data getters dispatch together") {
        MockIFont font("Base6547", "OldFamily", 13.0f);
        Salix::IFont& interface = font;
        interface.set_family("NewFamily6547");
        CHECK(interface.get_family() == "NewFamily6547");
        REQUIRE(interface.get_data() != nullptr);
        CHECK(interface.get_name() == "Base6547");
    }
}
