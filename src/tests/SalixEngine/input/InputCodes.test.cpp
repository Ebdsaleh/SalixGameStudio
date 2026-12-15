// QA-006 teaching: KeyCode, MouseButton and MouseScroll are separate strongly typed symbol domains, not physical SDL codes.
// The tests pin enum uniqueness and value transport for maps/arrays; numeric values are implementation metadata, not real keyboard scan codes.
#include <doctest.h>
#include <Salix/input/InputCodes.h>
#include <array>
#include <map>
#include <set>
#include <string>
#include <type_traits>

TEST_SUITE("Salix::input::InputCodesBatch1547") {
    // QA-006 teaching: None must not collide with actual example keys; a sentinel should remain distinguishable from a valid binding.
    TEST_CASE("key code none is distinct from representative usable keys") {
        CHECK(Salix::KeyCode::None != Salix::KeyCode::A);
        CHECK(Salix::KeyCode::None != Salix::KeyCode::Space);
        CHECK(Salix::KeyCode::None != Salix::KeyCode::Escape);
    }

    // QA-006 teaching: Every alphabetic KeyCode needs a distinct identity so shortcut maps can address each independently.
    TEST_CASE("alphabetic key identifiers are all unique") {
        const std::array<Salix::KeyCode, 26> keys{
            Salix::KeyCode::A, Salix::KeyCode::B, Salix::KeyCode::C, Salix::KeyCode::D,
            Salix::KeyCode::E, Salix::KeyCode::F, Salix::KeyCode::G, Salix::KeyCode::H,
            Salix::KeyCode::I, Salix::KeyCode::J, Salix::KeyCode::K, Salix::KeyCode::L,
            Salix::KeyCode::M, Salix::KeyCode::N, Salix::KeyCode::O, Salix::KeyCode::P,
            Salix::KeyCode::Q, Salix::KeyCode::R, Salix::KeyCode::S, Salix::KeyCode::T,
            Salix::KeyCode::U, Salix::KeyCode::V, Salix::KeyCode::W, Salix::KeyCode::X,
            Salix::KeyCode::Y, Salix::KeyCode::Z
        };
        std::set<Salix::KeyCode> unique(keys.begin(), keys.end());
        CHECK(unique.size() == keys.size());
    }

    // QA-006 teaching: Numeric-row keys must be unique without assuming numeric characters are contiguous SDL scancodes.
    TEST_CASE("numeric row key identifiers are all unique") {
        const std::array<Salix::KeyCode, 10> keys{
            Salix::KeyCode::Alpha0, Salix::KeyCode::Alpha1, Salix::KeyCode::Alpha2,
            Salix::KeyCode::Alpha3, Salix::KeyCode::Alpha4, Salix::KeyCode::Alpha5,
            Salix::KeyCode::Alpha6, Salix::KeyCode::Alpha7, Salix::KeyCode::Alpha8,
            Salix::KeyCode::Alpha9
        };
        std::set<Salix::KeyCode> unique(keys.begin(), keys.end());
        CHECK(unique.size() == keys.size());
    }

    // QA-006 teaching: Left and right modifier variants must not alias when an editor distinguishes chord sides.
    TEST_CASE("left and right modifier key identifiers remain distinct") {
        const std::array<Salix::KeyCode, 8> modifiers{
            Salix::KeyCode::LeftShift, Salix::KeyCode::RightShift,
            Salix::KeyCode::LeftControl, Salix::KeyCode::RightControl,
            Salix::KeyCode::LeftAlt, Salix::KeyCode::RightAlt,
            Salix::KeyCode::LeftGui, Salix::KeyCode::RightGui
        };
        std::set<Salix::KeyCode> unique(modifiers.begin(), modifiers.end());
        CHECK(unique.size() == modifiers.size());
        CHECK(Salix::KeyCode::LeftShift != Salix::KeyCode::RightShift);
        CHECK(Salix::KeyCode::LeftControl != Salix::KeyCode::RightControl);
        CHECK(Salix::KeyCode::LeftAlt != Salix::KeyCode::RightAlt);
    }

    // QA-006 teaching: Function keys F1 through F12 need unique values so commands cannot silently share a binding.
    TEST_CASE("function key identifiers F1 through F12 are all unique") {
        const std::array<Salix::KeyCode, 12> keys{
            Salix::KeyCode::F1, Salix::KeyCode::F2, Salix::KeyCode::F3, Salix::KeyCode::F4,
            Salix::KeyCode::F5, Salix::KeyCode::F6, Salix::KeyCode::F7, Salix::KeyCode::F8,
            Salix::KeyCode::F9, Salix::KeyCode::F10, Salix::KeyCode::F11, Salix::KeyCode::F12
        };
        std::set<Salix::KeyCode> unique(keys.begin(), keys.end());
        CHECK(unique.size() == keys.size());
    }

    // QA-006 teaching: Navigation and editing key identities must not collide with each other.
    TEST_CASE("navigation and editing key identifiers do not alias one another") {
        const std::array<Salix::KeyCode, 9> keys{
            Salix::KeyCode::Up, Salix::KeyCode::Down, Salix::KeyCode::Left, Salix::KeyCode::Right,
            Salix::KeyCode::Tab, Salix::KeyCode::Delete, Salix::KeyCode::BackSpace,
            Salix::KeyCode::ContextMenu, Salix::KeyCode::PrintScreen
        };
        std::set<Salix::KeyCode> unique(keys.begin(), keys.end());
        CHECK(unique.size() == keys.size());
    }

    // QA-006 teaching: Punctuation and editing symbols remain individually distinguishable even if glyph layouts vary by keyboard.
    TEST_CASE("punctuation key identifiers remain individually addressable") {
        const std::array<Salix::KeyCode, 10> keys{
            Salix::KeyCode::BackSlash, Salix::KeyCode::Comma, Salix::KeyCode::Separator,
            Salix::KeyCode::Slash, Salix::KeyCode::Apostrophe, Salix::KeyCode::SemiColon,
            Salix::KeyCode::Period, Salix::KeyCode::Minus, Salix::KeyCode::Equals,
            Salix::KeyCode::CapsLock
        };
        std::set<Salix::KeyCode> unique(keys.begin(), keys.end());
        CHECK(unique.size() == keys.size());
    }

    // QA-006 teaching: Mouse button enum includes None and three distinct buttons rather than using KeyCode values.
    TEST_CASE("mouse button identifiers include distinct none left middle and right states") {
        const std::array<Salix::MouseButton, 4> buttons{
            Salix::MouseButton::None,
            Salix::MouseButton::Left,
            Salix::MouseButton::Middle,
            Salix::MouseButton::Right
        };
        std::set<Salix::MouseButton> unique(buttons.begin(), buttons.end());
        CHECK(unique.size() == buttons.size());
        CHECK(Salix::MouseButton::None != Salix::MouseButton::Left);
    }

    // QA-006 teaching: Scroll direction None, Forward, Backward are distinct so neutral scroll cannot trigger directional action.
    TEST_CASE("mouse scroll identifiers keep neutral forward and backward states distinct") {
        const std::array<Salix::MouseScroll, 3> directions{
            Salix::MouseScroll::None,
            Salix::MouseScroll::Forward,
            Salix::MouseScroll::Backward
        };
        std::set<Salix::MouseScroll> unique(directions.begin(), directions.end());
        CHECK(unique.size() == directions.size());
        CHECK(Salix::MouseScroll::Forward != Salix::MouseScroll::Backward);
    }

    // QA-006 teaching: Distinct strongly typed domains can act as ordered map keys without accidental cross-domain comparison.
    TEST_CASE("input code domains remain strongly typed and usable as ordered lookup keys") {
        CHECK_FALSE((std::is_same_v<Salix::KeyCode, Salix::MouseButton>));
        CHECK_FALSE((std::is_same_v<Salix::KeyCode, Salix::MouseScroll>));
        CHECK_FALSE((std::is_same_v<Salix::MouseButton, Salix::MouseScroll>));

        std::map<Salix::KeyCode, const char*> labels;
        labels[Salix::KeyCode::Escape] = "Escape";
        labels[Salix::KeyCode::Space] = "Space";
        CHECK(std::string(labels.at(Salix::KeyCode::Escape)) == "Escape");
        CHECK(std::string(labels.at(Salix::KeyCode::Space)) == "Space");
    }
}


TEST_SUITE("Salix::input::InputCodesBatch2047") {
    // QA-006 teaching: Value initialization must select the KeyCode None sentinel rather than an arbitrary real key.
    TEST_CASE("value initialized key code selects None") { Salix::KeyCode key{}; CHECK(key == Salix::KeyCode::None); }
    // QA-006 teaching: Value initialization of MouseButton must select None, safe for initially unset bindings.
    TEST_CASE("value initialized mouse button selects None") { Salix::MouseButton button{}; CHECK(button == Salix::MouseButton::None); }
    // QA-006 teaching: Value initialization of MouseScroll must select None, not infer a wheel direction.
    TEST_CASE("value initialized mouse scroll selects None") { Salix::MouseScroll scroll{}; CHECK(scroll == Salix::MouseScroll::None); }
    // QA-006 teaching: Assigning one key enum copies its exact identity without mapping to a character code.
    TEST_CASE("key code copy assignment preserves selected key identity") {
        Salix::KeyCode source = Salix::KeyCode::F12; Salix::KeyCode destination = Salix::KeyCode::A; destination = source;
        CHECK(destination == Salix::KeyCode::F12); CHECK(source == Salix::KeyCode::F12);
    }
    // QA-006 teaching: MouseButton assignment transports the chosen button identity exactly.
    TEST_CASE("mouse button copy assignment preserves selected button identity") {
        Salix::MouseButton source = Salix::MouseButton::Right; Salix::MouseButton destination = Salix::MouseButton::Left; destination = source;
        CHECK(destination == Salix::MouseButton::Right);
    }
    // QA-006 teaching: MouseScroll assignment preserves direction identity as a simple enum value.
    TEST_CASE("mouse scroll copy assignment preserves selected direction identity") {
        Salix::MouseScroll source = Salix::MouseScroll::Backward; Salix::MouseScroll destination = Salix::MouseScroll::Forward; destination = source;
        CHECK(destination == Salix::MouseScroll::Backward);
    }
    // QA-006 teaching: Key identities from separate groups must stay disjoint within the keyboard domain.
    TEST_CASE("representative keys from separate groups never alias within keyboard domain") {
        const std::array<Salix::KeyCode, 10> keys{Salix::KeyCode::Alpha1, Salix::KeyCode::A, Salix::KeyCode::Space, Salix::KeyCode::LeftShift, Salix::KeyCode::F1, Salix::KeyCode::BackSlash, Salix::KeyCode::Up, Salix::KeyCode::LeftGui, Salix::KeyCode::ContextMenu, Salix::KeyCode::PrintScreen};
        std::set<Salix::KeyCode> unique(keys.begin(), keys.end()); CHECK(unique.size() == keys.size());
    }
    // QA-006 teaching: All mouse button values can be addressed independently as map keys, including None.
    TEST_CASE("all mouse button states remain independently addressable as map keys") {
        std::map<Salix::MouseButton, int> values; values[Salix::MouseButton::None] = 0; values[Salix::MouseButton::Left] = 1;
        values[Salix::MouseButton::Middle] = 2; values[Salix::MouseButton::Right] = 3;
        CHECK(values.size() == 4); CHECK(values.at(Salix::MouseButton::Middle) == 2); CHECK(values.at(Salix::MouseButton::Right) == 3);
    }
    // QA-006 teaching: KeyCode has an integral underlying representation and representative values survive casts without a native keyboard.
    TEST_CASE("key code underlying representation is integral and roundtrips representative values") {
        using U = std::underlying_type_t<Salix::KeyCode>; CHECK((std::is_integral_v<U>));
        const auto key = Salix::KeyCode::Delete; CHECK(static_cast<Salix::KeyCode>(static_cast<U>(key)) == key);
    }
    // QA-006 teaching: Button and wheel direction enums likewise round-trip through their integral representations.
    TEST_CASE("mouse button and scroll underlying representations are integral and roundtrip") {
        using ButtonU = std::underlying_type_t<Salix::MouseButton>; using ScrollU = std::underlying_type_t<Salix::MouseScroll>;
        CHECK((std::is_integral_v<ButtonU>)); CHECK((std::is_integral_v<ScrollU>));
        CHECK(static_cast<Salix::MouseButton>(static_cast<ButtonU>(Salix::MouseButton::Middle)) == Salix::MouseButton::Middle);
        CHECK(static_cast<Salix::MouseScroll>(static_cast<ScrollU>(Salix::MouseScroll::Forward)) == Salix::MouseScroll::Forward);
    }
}

TEST_SUITE("Salix::input::InputCodesBatch6347") {
    // QA-006 teaching: All ten Alpha digit identities must remain unique, avoiding shortcuts that collide on number row keys.
    TEST_CASE("batch6347 numeric key identifiers remain ten unique values") {
        const std::array<Salix::KeyCode, 10> keys{
            Salix::KeyCode::Alpha0, Salix::KeyCode::Alpha1, Salix::KeyCode::Alpha2,
            Salix::KeyCode::Alpha3, Salix::KeyCode::Alpha4, Salix::KeyCode::Alpha5,
            Salix::KeyCode::Alpha6, Salix::KeyCode::Alpha7, Salix::KeyCode::Alpha8,
            Salix::KeyCode::Alpha9
        };
        CHECK(std::set<Salix::KeyCode>(keys.begin(), keys.end()).size() == 10);
    }

    // QA-006 teaching: Twelve function-key entries remain separately addressable, regardless of current keyboard availability.
    TEST_CASE("batch6347 function key identifiers remain twelve unique values") {
        const std::array<Salix::KeyCode, 12> keys{
            Salix::KeyCode::F1, Salix::KeyCode::F2, Salix::KeyCode::F3, Salix::KeyCode::F4,
            Salix::KeyCode::F5, Salix::KeyCode::F6, Salix::KeyCode::F7, Salix::KeyCode::F8,
            Salix::KeyCode::F9, Salix::KeyCode::F10, Salix::KeyCode::F11, Salix::KeyCode::F12
        };
        CHECK(std::set<Salix::KeyCode>(keys.begin(), keys.end()).size() == 12);
    }

    // QA-006 teaching: Six left/right Shift, Control and Alt identities must remain unique for modifier chords.
    TEST_CASE("batch6347 modifier key identifiers remain six unique values") {
        const std::array<Salix::KeyCode, 6> keys{
            Salix::KeyCode::LeftShift, Salix::KeyCode::LeftControl, Salix::KeyCode::LeftAlt,
            Salix::KeyCode::RightShift, Salix::KeyCode::RightControl, Salix::KeyCode::RightAlt
        };
        CHECK(std::set<Salix::KeyCode>(keys.begin(), keys.end()).size() == 6);
    }

    // QA-006 teaching: Up, Down, Left and Right are independent navigation controls.
    TEST_CASE("batch6347 arrow key identifiers remain four unique values") {
        const std::array<Salix::KeyCode, 4> keys{
            Salix::KeyCode::Up, Salix::KeyCode::Down, Salix::KeyCode::Left, Salix::KeyCode::Right
        };
        CHECK(std::set<Salix::KeyCode>(keys.begin(), keys.end()).size() == 4);
    }

    // QA-006 teaching: Left/Right GUI and ContextMenu are distinct keys and must not be collapsed into one modifier.
    TEST_CASE("batch6347 GUI and menu keys remain distinct") {
        CHECK(Salix::KeyCode::LeftGui != Salix::KeyCode::RightGui);
        CHECK(Salix::KeyCode::LeftGui != Salix::KeyCode::ContextMenu);
        CHECK(Salix::KeyCode::ContextMenu != Salix::KeyCode::PrintScreen);
    }

    // QA-006 teaching: The defined mouse button values are currently zero through three, a narrow compatibility check for this enum.
    TEST_CASE("batch6347 mouse button underlying values remain zero through three") {
        CHECK(static_cast<int>(Salix::MouseButton::None) == 0);
        CHECK(static_cast<int>(Salix::MouseButton::Left) == 1);
        CHECK(static_cast<int>(Salix::MouseButton::Middle) == 2);
        CHECK(static_cast<int>(Salix::MouseButton::Right) == 3);
    }

    // QA-006 teaching: The wheel direction values are currently zero through two; this does not prove hardware scroll calibration.
    TEST_CASE("batch6347 mouse scroll underlying values remain zero through two") {
        CHECK(static_cast<int>(Salix::MouseScroll::None) == 0);
        CHECK(static_cast<int>(Salix::MouseScroll::Forward) == 1);
        CHECK(static_cast<int>(Salix::MouseScroll::Backward) == 2);
    }

    // QA-006 teaching: Copying an array of keys must retain position order for deterministic shortcut declaration.
    TEST_CASE("batch6347 copied key array preserves exact ordering") {
        const std::array<Salix::KeyCode, 4> original{
            Salix::KeyCode::Escape, Salix::KeyCode::Enter, Salix::KeyCode::Space, Salix::KeyCode::Tab
        };
        const auto copy = original;
        CHECK(copy == original);
    }

    // QA-006 teaching: Updating one entry in a key-indexed map must not change any other registered key.
    TEST_CASE("batch6347 map replacement for one key leaves unrelated key untouched") {
        std::map<Salix::KeyCode, std::string> labels;
        labels[Salix::KeyCode::A] = "old";
        labels[Salix::KeyCode::B] = "bee";
        labels[Salix::KeyCode::A] = "aye";
        CHECK(labels.at(Salix::KeyCode::A) == "aye");
        CHECK(labels.at(Salix::KeyCode::B) == "bee");
    }

    // QA-006 teaching: All three input enums expose integral underlying types, but their C++ types remain distinct.
    TEST_CASE("batch6347 all input domains retain integral underlying representations") {
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::KeyCode>>));
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::MouseButton>>));
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::MouseScroll>>));
    }
}
