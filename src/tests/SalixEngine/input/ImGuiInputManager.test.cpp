// QA-006 suite contract: Manager queries the current ImGui frame/IO; update and process_event do not advance/consume input themselves. Salix enums map to ImGui key/button codes. is_down means press/click without repeats, held means down, released is frame-local; unmapped input is inactive/up. All-of aggregates are vacuously true for empty lists, any-release false. Mouse float coordinates truncate toward zero and null outputs are independent. Headless context/queued IO fixtures do not prove physical input.
// =================================================================================
// Filename:    src/Tests/SalixEngine/input/ImGuiInputManager.test.cpp
// Description: Contains unit tests for the ImGuiInputManager.
// ================================================================================= 

#include <doctest.h>
#include <Salix/input/ImGuiInputManager.h>
#include <Tests/TestFixtures.h> // <-- Include the updated fixtures file
#include <imgui.h>
#include <SDL.h>

// The ImGuiTestFixture struct definition is now removed from this file.

TEST_SUITE("Salix::input::ImGuiInputManager") {

    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK): ctx != nullptr.
    TEST_CASE("Minimal ImGui Context Creation") {
        // This is the most basic ImGui initialization.
        // If this fails, the issue is definitely in the build configuration.
        ImGuiContext* ctx = ImGui::CreateContext();
        CHECK(ctx != nullptr);
        ImGui::DestroyContext(ctx);
    }
    
}

// Pure ImGui input context: no SDL window or graphics backend required.
#include <vector>
#include <Tests/SalixEngine/mocking/events/MockEventSystem.h>
#include <limits>
#include <cmath>
namespace {
struct InputManagerContext {
    ImGuiContext* previous_test = ImGui::GetCurrentContext();
    ImGuiContext* previous_engine = Salix::ImGuiInputManager::get_context_for_testing();
    ImGuiContext* owned = ImGui::CreateContext();

    InputManagerContext() {
        // A copy of ImGui's global current-context pointer may live in
        // SalixEngine.dll when it is statically linked into both modules.
        // Ensure the exported input manager sees this same owned context.
        Salix::ImGuiInputManager::set_context_for_testing(owned);
    }

    ~InputManagerContext() {
        // Restore the engine's context before destroying the owned context:
        // no dangling DLL-side GImGui survives between CTest cases.
        Salix::ImGuiInputManager::set_context_for_testing(previous_engine);
        ImGui::DestroyContext(owned);
        ImGui::SetCurrentContext(previous_test);
    }
};
}
TEST_SUITE("Salix::input::ImGuiInputManagerExtended") {
    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == 0.f.
    TEST_CASE("imgui input default scroll state does not report wheel activity") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.get_mouse_scroll_delta() == 0.f);
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(1.5f).
    TEST_CASE("imgui input positive scroll is classified as forward only") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 1.5f;
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(1.5f));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(-2.25f).
    TEST_CASE("imgui input negative scroll is classified as backward only") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = -2.25f;
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(-2.25f));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK_FALSE): manager.did_scroll(Salix::MouseScroll::Forward).
    TEST_CASE("imgui input changing scroll sign immediately changes reported direction") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 3.f;
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        ImGui::GetIO().MouseWheel = -1.f;
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
        ImGui::GetIO().MouseWheel = 0.f;
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == 117.
    TEST_CASE("imgui input mouse coordinates convert floating point position toward zero") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(117.9f, -23.6f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(x == 117);
        CHECK(y == -23);
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): y == 25.
    TEST_CASE("imgui input mouse position query permits a missing X output pointer") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(10.f, 25.f);
        int y = -1;
        manager.get_mouse_position(nullptr, &y);
        CHECK(y == 25);
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK_NOTHROW): manager.get_mouse_position(nullptr, nullptr).
    TEST_CASE("imgui input mouse position query permits a missing Y output pointer") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(-11.f, 9.f);
        int x = 0;
        manager.get_mouse_position(&x, nullptr);
        CHECK(x == -11);
        CHECK_NOTHROW(manager.get_mouse_position(nullptr, nullptr));
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(0.75f).
    TEST_CASE("imgui input raw engine events do not mutate UI scroll state or request quit") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 0.75f;
        Salix::MockEvent event;
        manager.process_event(event);
        manager.update(0.25f);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(0.75f));
        CHECK_FALSE(manager.wants_to_quit());
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released(none).
    TEST_CASE("imgui input empty keyboard chords follow universal and existential semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> none;
        CHECK(manager.multiple_are_down(none));
        CHECK(manager.multiple_are_held_down(none));
        CHECK(manager.multiple_are_held_down_for(none, 0.5f));
        CHECK(manager.multiple_were_released(none));
        CHECK(manager.multiple_are_up(none));
        CHECK_FALSE(manager.any_of_combo_was_released(none));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released(none).
    TEST_CASE("imgui input empty mouse chords follow universal and existential semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> none;
        CHECK(manager.multiple_are_down(none));
        CHECK(manager.multiple_are_held_down(none));
        CHECK(manager.multiple_are_held_down_for(none, 0.5f));
        CHECK(manager.multiple_were_released(none));
        CHECK(manager.multiple_are_up(none));
        CHECK_FALSE(manager.any_of_combo_was_released(none));
    }
}

// Isolated virtual-dispatch and GUI-input state behavioral contracts.
TEST_SUITE("Salix::Batch747::ImGuiInputBatch747") {
    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK): Salix::ImGuiInputManager::get_context_for_testing()==fixture.owned.
    TEST_CASE("imgui test context bridge points to the owned context throughout a fixture lifetime") {
        InputManagerContext fixture;CHECK(Salix::ImGuiInputManager::get_context_for_testing()==fixture.owned);CHECK(ImGui::GetCurrentContext()==fixture.owned);
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): m.get_mouse_scroll_delta()==0.125f.
    TEST_CASE("imgui scroll sign detection handles positive subunit wheel deltas") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;ImGui::GetIO().MouseWheel=0.125f;CHECK(m.did_scroll(Salix::MouseScroll::Forward));CHECK_FALSE(m.did_scroll(Salix::MouseScroll::Backward));CHECK(m.get_mouse_scroll_delta()==0.125f);
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): m.get_mouse_scroll_delta()==-0.125f.
    TEST_CASE("imgui scroll sign detection handles negative subunit wheel deltas") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;ImGui::GetIO().MouseWheel=-0.125f;CHECK_FALSE(m.did_scroll(Salix::MouseScroll::Forward));CHECK(m.did_scroll(Salix::MouseScroll::Backward));CHECK(m.get_mouse_scroll_delta()==-0.125f);
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK_FALSE): m.did_scroll(Salix::MouseScroll::Forward).
    TEST_CASE("imgui changing wheel delta back to zero clears both direction flags") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;ImGui::GetIO().MouseWheel=2.f;CHECK(m.did_scroll(Salix::MouseScroll::Forward));ImGui::GetIO().MouseWheel=0.f;CHECK_FALSE(m.did_scroll(Salix::MouseScroll::Forward));CHECK_FALSE(m.did_scroll(Salix::MouseScroll::Backward));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): m.get_mouse_scroll_delta()==doctest::Approx(0.625f).
    TEST_CASE("imgui update does not consume a recorded fractional scroll signal") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;ImGui::GetIO().MouseWheel=0.625f;m.update(1.f/30.f);CHECK(m.get_mouse_scroll_delta()==doctest::Approx(0.625f));m.update(1.f/60.f);CHECK(m.did_scroll(Salix::MouseScroll::Forward));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x==0.
    TEST_CASE("imgui mouse position rounds negative subpixel offsets toward zero") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;ImGui::GetIO().MousePos=ImVec2(-0.875f,-0.125f);int x=77,y=99;m.get_mouse_position(&x,&y);CHECK(x==0);CHECK(y==0);
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x==42.
    TEST_CASE("imgui mouse coordinates query does not modify their float source position") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;ImGui::GetIO().MousePos=ImVec2(42.75f,-9.5f);int x=0,y=0;m.get_mouse_position(&x,&y);CHECK(x==42);CHECK(y==-9);CHECK(ImGui::GetIO().MousePos.x==doctest::Approx(42.75f));CHECK(ImGui::GetIO().MousePos.y==doctest::Approx(-9.5f));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x==3.
    TEST_CASE("imgui mouse position may be queried repeatedly after changing the raw coordinates") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;int x=0,y=0;ImGui::GetIO().MousePos=ImVec2(3.f,4.f);m.get_mouse_position(&x,&y);CHECK(x==3);CHECK(y==4);ImGui::GetIO().MousePos=ImVec2(-8.f,20.f);m.get_mouse_position(&x,&y);CHECK(x==-8);CHECK(y==20);
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK_FALSE): m.wants_to_quit().
    TEST_CASE("imgui manager update preserves quit state while wheel deltas change") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;for(float wheel:{-1.f,0.f,1.f}){ImGui::GetIO().MouseWheel=wheel;m.update(0.125f);CHECK_FALSE(m.wants_to_quit());}
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK): x==-24.
    TEST_CASE("imgui raw engine event does not overwrite the GUI mouse coordinates") {
        InputManagerContext fixture;Salix::ImGuiInputManager m;ImGui::GetIO().MousePos=ImVec2(-24.5f,56.75f);Salix::MockEvent raw;m.process_event(raw);int x=0,y=0;m.get_mouse_position(&x,&y);CHECK(x==-24);CHECK(y==56);CHECK_FALSE(m.wants_to_quit());
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch947") {
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::None, 0.0f).
    TEST_CASE("unmapped None key can never satisfy held duration query") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::None, 0.0f));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::None, 1.0f));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::Separator, 0.0f).
    TEST_CASE("unmapped Separator key can never satisfy held duration query") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::Separator, 0.0f));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::Separator, 5.0f));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.is_down(Salix::MouseButton::None).
    TEST_CASE("unmapped mouse button follows safe inactive semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_down(Salix::MouseButton::None));
        CHECK_FALSE(manager.is_held_down(Salix::MouseButton::None));
        CHECK_FALSE(manager.is_held_down_for(Salix::MouseButton::None, 0.0f));
        CHECK_FALSE(manager.was_released(Salix::MouseButton::None));
        CHECK(manager.is_up(Salix::MouseButton::None));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.multiple_are_down(buttons).
    TEST_CASE("mouse chord containing only unmapped button is inactive but fully up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> buttons{Salix::MouseButton::None};
        CHECK_FALSE(manager.multiple_are_down(buttons));
        CHECK_FALSE(manager.multiple_are_held_down(buttons));
        CHECK_FALSE(manager.multiple_are_held_down_for(buttons, 0.0f));
        CHECK_FALSE(manager.multiple_were_released(buttons));
        CHECK_FALSE(manager.any_of_combo_was_released(buttons));
        CHECK(manager.multiple_are_up(buttons));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK_FALSE): manager.did_scroll(Salix::MouseScroll::None).
    TEST_CASE("MouseScroll None never matches a positive wheel delta") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 4.5f;
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::None));
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK_FALSE): manager.did_scroll(Salix::MouseScroll::None).
    TEST_CASE("MouseScroll None never matches a negative wheel delta") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = -4.5f;
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::None));
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(123.75f).
    TEST_CASE("large fractional wheel values remain unchanged by direction queries") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 123.75f;
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(123.75f));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == 32767.
    TEST_CASE("mouse coordinate conversion handles large signed fractional positions") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(32767.875f, -32767.875f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(x == 32767);
        CHECK(y == -32767);
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(-0.75f).
    TEST_CASE("multiple raw engine events preserve GUI wheel and mouse position") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = -0.75f;
        ImGui::GetIO().MousePos = ImVec2(19.5f, -41.25f);
        Salix::MockEvent first, second, third;
        manager.process_event(first);
        manager.process_event(second);
        manager.process_event(third);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(-0.75f));
        CHECK(x == 19);
        CHECK(y == -41);
        CHECK_FALSE(manager.wants_to_quit());
    }

    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK): ImGui::GetCurrentContext() == fixture.owned.
    TEST_CASE("manager construction and destruction never replace the owned ImGui context") {
        InputManagerContext fixture;
        REQUIRE(ImGui::GetCurrentContext() == fixture.owned);
        {
            Salix::ImGuiInputManager manager;
            CHECK(ImGui::GetCurrentContext() == fixture.owned);
            CHECK(Salix::ImGuiInputManager::get_context_for_testing() == fixture.owned);
        }
        CHECK(ImGui::GetCurrentContext() == fixture.owned);
        CHECK(Salix::ImGuiInputManager::get_context_for_testing() == fixture.owned);
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch2547") {
    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::A).
    TEST_CASE("batch2547 alphabetic key mappings A through E safely query inactive context") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::A)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::B));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::C)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::D)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::E));
    }
    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::V).
    TEST_CASE("batch2547 alphabetic key mappings V through Z safely query inactive context") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::V)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::W));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::X)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Y)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Z));
    }
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::Alpha1).
    TEST_CASE("batch2547 numeric row mappings cover one five nine and zero") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Alpha1)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Alpha5));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Alpha9)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Alpha0));
    }
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::Up).
    TEST_CASE("batch2547 navigation and editing mappings safely remain inactive") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Up)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Down));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Left)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Right));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Delete)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::BackSpace));
    }
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::LeftShift).
    TEST_CASE("batch2547 primary modifier mappings safely remain inactive") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::LeftShift)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::RightShift));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::LeftControl)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::RightControl));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::LeftAlt)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::RightAlt));
    }
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::Tab).
    TEST_CASE("batch2547 text control mappings tab enter escape and space stay inactive") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Tab)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Enter));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Escape)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Space));
    }
    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::Comma).
    TEST_CASE("batch2547 punctuation mappings safely query inactive context") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Comma)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Period));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Minus)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::Equals));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Slash)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::BackSlash));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::Apostrophe)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::SemiColon));
    }
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::F1).
    TEST_CASE("batch2547 function key mappings cover both ends and middle of range") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::F1)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::F6));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::F10)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::F12));
    }
    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::KeyCode::LeftGui).
    TEST_CASE("batch2547 system key mappings query GUI context safely") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::LeftGui)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::RightGui));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::ContextMenu)); CHECK_FALSE(m.is_held_down(Salix::KeyCode::PrintScreen));
        CHECK_FALSE(m.is_held_down(Salix::KeyCode::CapsLock));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): m.is_held_down(Salix::MouseButton::Left).
    TEST_CASE("batch2547 mapped left middle and right mouse buttons are all initially up") {
        InputManagerContext fixture; Salix::ImGuiInputManager m;
        CHECK(m.is_up(Salix::MouseButton::Left)); CHECK(m.is_up(Salix::MouseButton::Middle)); CHECK(m.is_up(Salix::MouseButton::Right));
        CHECK_FALSE(m.is_held_down(Salix::MouseButton::Left)); CHECK_FALSE(m.is_held_down(Salix::MouseButton::Middle)); CHECK_FALSE(m.is_held_down(Salix::MouseButton::Right));
    }
}
TEST_SUITE("Salix::input::ImGuiInputManagerBatch3747") {
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for(keys, -1.0f).
    TEST_CASE("batch3747 empty keyboard duration chord remains vacuously true for negative threshold") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys;
        CHECK(manager.multiple_are_held_down_for(keys, -1.0f));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for(buttons, -1.0f).
    TEST_CASE("batch3747 empty mouse duration chord remains vacuously true for negative threshold") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> buttons;
        CHECK(manager.multiple_are_held_down_for(buttons, -1.0f));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.multiple_are_down(keys).
    TEST_CASE("batch3747 duplicate unmapped keys remain inactive but universally up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys{Salix::KeyCode::None, Salix::KeyCode::None};
        CHECK_FALSE(manager.multiple_are_down(keys));
        CHECK_FALSE(manager.multiple_are_held_down(keys));
        CHECK_FALSE(manager.multiple_were_released(keys));
        CHECK_FALSE(manager.any_of_combo_was_released(keys));
        CHECK(manager.multiple_are_up(keys));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.multiple_are_down(buttons).
    TEST_CASE("batch3747 duplicate unmapped mouse buttons remain inactive but universally up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> buttons{Salix::MouseButton::None, Salix::MouseButton::None};
        CHECK_FALSE(manager.multiple_are_down(buttons));
        CHECK_FALSE(manager.multiple_are_held_down(buttons));
        CHECK_FALSE(manager.multiple_were_released(buttons));
        CHECK(manager.multiple_are_up(buttons));
    }

    // QA-006 teaching: Held duration reads ImGui's frame-local DownDuration with the mapped key/button currently down; manager update itself does not advance time.
    // Observable (CHECK_FALSE): manager.is_down(invalid).
    TEST_CASE("batch3747 invalid key enum safely fails held duration query") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const auto invalid = static_cast<Salix::KeyCode>(9999);
        CHECK_FALSE(manager.is_down(invalid));
        CHECK_FALSE(manager.is_held_down(invalid));
        CHECK_FALSE(manager.is_held_down_for(invalid, 0.0f));
        CHECK_FALSE(manager.was_released(invalid));
        CHECK(manager.is_up(invalid));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK_FALSE): manager.is_down(invalid).
    TEST_CASE("batch3747 invalid mouse enum follows safe inactive and up semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const auto invalid = static_cast<Salix::MouseButton>(9999);
        CHECK_FALSE(manager.is_down(invalid));
        CHECK_FALSE(manager.is_held_down(invalid));
        CHECK_FALSE(manager.is_held_down_for(invalid, 0.0f));
        CHECK_FALSE(manager.was_released(invalid));
        CHECK(manager.is_up(invalid));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): std::isinf(manager.get_mouse_scroll_delta()).
    TEST_CASE("batch3747 positive infinite wheel delta is classified forward without normalization") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = std::numeric_limits<float>::infinity();
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(std::isinf(manager.get_mouse_scroll_delta()));
        CHECK(manager.get_mouse_scroll_delta() > 0.0f);
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): std::isinf(manager.get_mouse_scroll_delta()).
    TEST_CASE("batch3747 negative infinite wheel delta is classified backward without normalization") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = -std::numeric_limits<float>::infinity();
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(std::isinf(manager.get_mouse_scroll_delta()));
        CHECK(manager.get_mouse_scroll_delta() < 0.0f);
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(3.747f).
    TEST_CASE("batch3747 update with NaN delta leaves GUI wheel and mouse position untouched") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 3.747f;
        ImGui::GetIO().MousePos = ImVec2(-17.75f, 42.5f);
        manager.update(std::numeric_limits<float>::quiet_NaN());
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(3.747f));
        CHECK(x == -17);
        CHECK(y == 42);
    }

    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK): Salix::ImGuiInputManager::get_context_for_testing() == nullptr.
    TEST_CASE("batch3747 test context bridge can clear and restore owned context explicitly") {
        InputManagerContext fixture;
        REQUIRE(Salix::ImGuiInputManager::get_context_for_testing() == fixture.owned);
        Salix::ImGuiInputManager::set_context_for_testing(nullptr);
        CHECK(Salix::ImGuiInputManager::get_context_for_testing() == nullptr);
        Salix::ImGuiInputManager::set_context_for_testing(fixture.owned);
        CHECK(Salix::ImGuiInputManager::get_context_for_testing() == fixture.owned);
        CHECK(ImGui::GetCurrentContext() == fixture.owned);
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch4747") {
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.is_down(Salix::KeyCode::Separator).
    TEST_CASE("batch4747 unmapped Separator key follows full safe inactive semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_down(Salix::KeyCode::Separator));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::Separator));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::Separator, -1.0f));
        CHECK_FALSE(manager.was_released(Salix::KeyCode::Separator));
        CHECK(manager.is_up(Salix::KeyCode::Separator));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK_FALSE): manager.did_scroll(static_cast<Salix::MouseScroll>(9999)).
    TEST_CASE("batch4747 invalid scroll enum never matches nonzero wheel movement") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 4.747f;
        CHECK_FALSE(manager.did_scroll(static_cast<Salix::MouseScroll>(9999)));
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK_NOTHROW): manager.get_mouse_position(nullptr, nullptr).
    TEST_CASE("batch4747 mouse position query independently supports null x and null y") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(-47.75f, 74.5f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, nullptr);
        manager.get_mouse_position(nullptr, &y);
        CHECK(x == -47);
        CHECK(y == 74);
        CHECK_NOTHROW(manager.get_mouse_position(nullptr, nullptr));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(-4.747f).
    TEST_CASE("batch4747 infinite update delta does not consume GUI wheel or position state") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = -4.747f;
        ImGui::GetIO().MousePos = ImVec2(47.25f, -74.75f);
        manager.update(std::numeric_limits<float>::infinity());
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(-4.747f));
        CHECK(x == 47);
        CHECK(y == -74);
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK): event.handled.
    TEST_CASE("batch4747 processing prehandled engine event preserves handled flag and GUI state") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 2.5f;
        Salix::MockEvent event;
        event.handled = true;
        manager.process_event(event);
        CHECK(event.handled);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(2.5f));
        CHECK_FALSE(manager.wants_to_quit());
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (REQUIRE_FALSE): event.handled.
    TEST_CASE("batch4747 processing ordinary engine event never marks event handled") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        Salix::MockEvent event;
        REQUIRE_FALSE(event.handled);
        manager.process_event(event);
        CHECK_FALSE(event.handled);
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released(keys).
    TEST_CASE("batch4747 empty keyboard chord uses vacuous all semantics but no release trigger") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys;
        CHECK(manager.multiple_are_down(keys));
        CHECK(manager.multiple_are_held_down(keys));
        CHECK(manager.multiple_are_held_down_for(keys, 4747.0f));
        CHECK(manager.multiple_were_released(keys));
        CHECK(manager.multiple_are_up(keys));
        CHECK_FALSE(manager.any_of_combo_was_released(keys));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released(buttons).
    TEST_CASE("batch4747 empty mouse chord uses vacuous all semantics but no release trigger") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> buttons;
        CHECK(manager.multiple_are_down(buttons));
        CHECK(manager.multiple_are_held_down(buttons));
        CHECK(manager.multiple_are_held_down_for(buttons, 4747.0f));
        CHECK(manager.multiple_were_released(buttons));
        CHECK(manager.multiple_are_up(buttons));
        CHECK_FALSE(manager.any_of_combo_was_released(buttons));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.multiple_are_down(keys).
    TEST_CASE("batch4747 mixed mapped and unmapped inactive keyboard chord is fully up only") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys{Salix::KeyCode::A, Salix::KeyCode::None};
        CHECK_FALSE(manager.multiple_are_down(keys));
        CHECK_FALSE(manager.multiple_are_held_down(keys));
        CHECK_FALSE(manager.multiple_were_released(keys));
        CHECK(manager.multiple_are_up(keys));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.multiple_are_down(buttons).
    TEST_CASE("batch4747 mixed mapped and unmapped inactive mouse chord is fully up only") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> buttons{Salix::MouseButton::Left, Salix::MouseButton::None};
        CHECK_FALSE(manager.multiple_are_down(buttons));
        CHECK_FALSE(manager.multiple_are_held_down(buttons));
        CHECK_FALSE(manager.multiple_were_released(buttons));
        CHECK(manager.multiple_are_up(buttons));
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch5347") {
    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(5.347f).
    TEST_CASE("batch5347 update is a no op for wheel and position state") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 5.347f;
        ImGui::GetIO().MousePos = ImVec2(53.75f, -47.25f);
        manager.update(0.25f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(5.347f));
        CHECK(x == 53);
        CHECK(y == -47);
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (REQUIRE_FALSE): event.handled.
    TEST_CASE("batch5347 process event leaves handled flag unchanged") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        Salix::MockEvent event;
        REQUIRE_FALSE(event.handled);
        manager.process_event(event);
        CHECK_FALSE(event.handled);
        event.handled = true;
        manager.process_event(event);
        CHECK(event.handled);
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK_FALSE): manager.wants_to_quit().
    TEST_CASE("batch5347 GUI input manager never requests engine quit") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.wants_to_quit());
        manager.update(-5.347f);
        CHECK_FALSE(manager.wants_to_quit());
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK_FALSE): manager.did_scroll(static_cast<Salix::MouseScroll>(5347)).
    TEST_CASE("batch5347 invalid scroll direction is always false") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = -53.47f;
        CHECK_FALSE(manager.did_scroll(static_cast<Salix::MouseScroll>(5347)));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.is_down(Salix::KeyCode::Separator).
    TEST_CASE("batch5347 unmapped Separator key remains safely inactive and up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_down(Salix::KeyCode::Separator));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::Separator));
        CHECK_FALSE(manager.was_released(Salix::KeyCode::Separator));
        CHECK(manager.is_up(Salix::KeyCode::Separator));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK_FALSE): manager.is_down(Salix::KeyCode::None).
    TEST_CASE("batch5347 None key remains safely inactive and up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_down(Salix::KeyCode::None));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::None));
        CHECK_FALSE(manager.was_released(Salix::KeyCode::None));
        CHECK(manager.is_up(Salix::KeyCode::None));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK_FALSE): manager.is_down(Salix::MouseButton::None).
    TEST_CASE("batch5347 None mouse button remains safely inactive and up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_down(Salix::MouseButton::None));
        CHECK_FALSE(manager.is_held_down(Salix::MouseButton::None));
        CHECK_FALSE(manager.was_released(Salix::MouseButton::None));
        CHECK(manager.is_up(Salix::MouseButton::None));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released(keys).
    TEST_CASE("batch5347 empty keyboard combos retain vacuous all semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys;
        CHECK(manager.multiple_are_down(keys));
        CHECK(manager.multiple_are_held_down(keys));
        CHECK(manager.multiple_are_held_down_for(keys, 5347.0f));
        CHECK(manager.multiple_were_released(keys));
        CHECK(manager.multiple_are_up(keys));
        CHECK_FALSE(manager.any_of_combo_was_released(keys));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released(buttons).
    TEST_CASE("batch5347 empty mouse combos retain vacuous all semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> buttons;
        CHECK(manager.multiple_are_down(buttons));
        CHECK(manager.multiple_are_held_down(buttons));
        CHECK(manager.multiple_are_held_down_for(buttons, 5347.0f));
        CHECK(manager.multiple_were_released(buttons));
        CHECK(manager.multiple_are_up(buttons));
        CHECK_FALSE(manager.any_of_combo_was_released(buttons));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK): first.get_mouse_scroll_delta() == doctest::Approx(0.5347f).
    TEST_CASE("batch5347 separate managers observe the same isolated ImGui IO state") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager first, second;
        ImGui::GetIO().MouseWheel = 0.5347f;
        ImGui::GetIO().MousePos = ImVec2(12.9f, 34.1f);
        int x = 0, y = 0;
        second.get_mouse_position(&x, &y);
        CHECK(first.get_mouse_scroll_delta() == doctest::Approx(0.5347f));
        CHECK(second.get_mouse_scroll_delta() == doctest::Approx(0.5347f));
        CHECK(x == 12);
        CHECK(y == 34);
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch5847") {
    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == 0.0f.
    TEST_CASE("batch5847 zero wheel remains directionless") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 0.0f;
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(5.847f).
    TEST_CASE("batch5847 positive fractional wheel remains forward only") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 5.847f;
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(5.847f));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(-5.847f).
    TEST_CASE("batch5847 negative fractional wheel remains backward only") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = -5.847f;
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(-5.847f));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == -58.
    TEST_CASE("batch5847 mouse position truncates each component toward zero") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(-58.99f, 47.99f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(x == -58);
        CHECK(y == 47);
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK_NOTHROW): manager.get_mouse_position(nullptr, nullptr).
    TEST_CASE("batch5847 mouse position query permits independently null outputs") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(58.4f, -47.4f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, nullptr);
        manager.get_mouse_position(nullptr, &y);
        CHECK(x == 58);
        CHECK(y == -47);
        CHECK_NOTHROW(manager.get_mouse_position(nullptr, nullptr));
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK_FALSE): event.handled.
    TEST_CASE("batch5847 process event remains a no op for handled state") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        Salix::MockEvent event;
        manager.process_event(event);
        CHECK_FALSE(event.handled);
        event.handled = true;
        manager.process_event(event);
        CHECK(event.handled);
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(0.5847f).
    TEST_CASE("batch5847 update leaves externally supplied IO values untouched") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 0.5847f;
        ImGui::GetIO().MousePos = ImVec2(12.75f, -34.75f);
        manager.update(-5847.0f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(0.5847f));
        CHECK(x == 12);
        CHECK(y == -34);
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.is_down(Salix::KeyCode::Separator).
    TEST_CASE("batch5847 unmapped Separator key remains inactive and up for negative duration") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK_FALSE(manager.is_down(Salix::KeyCode::Separator));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::Separator));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::Separator, -5847.0f));
        CHECK_FALSE(manager.was_released(Salix::KeyCode::Separator));
        CHECK(manager.is_up(Salix::KeyCode::Separator));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released(keys).
    TEST_CASE("batch5847 empty keyboard and mouse combos retain documented vacuous all semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys;
        const std::vector<Salix::MouseButton> buttons;
        CHECK(manager.multiple_are_down(keys));
        CHECK(manager.multiple_are_up(keys));
        CHECK_FALSE(manager.any_of_combo_was_released(keys));
        CHECK(manager.multiple_are_down(buttons));
        CHECK(manager.multiple_are_up(buttons));
        CHECK_FALSE(manager.any_of_combo_was_released(buttons));
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK_FALSE): manager.wants_to_quit().
    TEST_CASE("batch5847 manager never requests quit regardless of IO state") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = std::numeric_limits<float>::infinity();
        manager.update(std::numeric_limits<float>::quiet_NaN());
        CHECK_FALSE(manager.wants_to_quit());
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch6247") {
    // QA-006 teaching: Fixture establishes and owns a current ImGui context; context bridge identity is a prerequisite for IO queries, not proof of platform/GPU initialization.
    // Observable (CHECK): Salix::ImGuiInputManager::get_context_for_testing() == ImGui::GetCurrentContext().
    TEST_CASE("batch6247 testing context accessor matches current fixture context") {
        InputManagerContext fixture;
        CHECK(Salix::ImGuiInputManager::get_context_for_testing() == ImGui::GetCurrentContext());
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(6.247f).
    TEST_CASE("batch6247 update with zero and positive delta leaves wheel unchanged") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = 6.247f;
        manager.update(0.0f);
        manager.update(1.0f);
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(6.247f));
    }

    // QA-006 teaching: ImGuiInputManager reads frame IO rather than consuming engine IEvents; wants_to_quit is always false, and update/process_event do not replace recorded coordinates or wheel.
    // Observable (CHECK_FALSE): event.handled.
    TEST_CASE("batch6247 process event preserves false and true handled states") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        Salix::MockEvent event;
        manager.process_event(event);
        CHECK_FALSE(event.handled);
        event.handled = true;
        manager.process_event(event);
        CHECK(event.handled);
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK_FALSE): manager.is_down(invalid).
    TEST_CASE("batch6247 invalid key enum remains inactive and considered up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const auto invalid = static_cast<Salix::KeyCode>(6247);
        CHECK_FALSE(manager.is_down(invalid));
        CHECK_FALSE(manager.is_held_down(invalid));
        CHECK_FALSE(manager.was_released(invalid));
        CHECK(manager.is_up(invalid));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK_FALSE): manager.is_down(invalid).
    TEST_CASE("batch6247 invalid mouse enum remains inactive and considered up") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const auto invalid = static_cast<Salix::MouseButton>(6247);
        CHECK_FALSE(manager.is_down(invalid));
        CHECK_FALSE(manager.is_held_down(invalid));
        CHECK_FALSE(manager.was_released(invalid));
        CHECK(manager.is_up(invalid));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.multiple_are_down(keys).
    TEST_CASE("batch6247 one invalid key combo follows vacuous invalid mapping semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys{static_cast<Salix::KeyCode>(6247)};
        CHECK_FALSE(manager.multiple_are_down(keys));
        CHECK_FALSE(manager.multiple_are_held_down(keys));
        CHECK_FALSE(manager.multiple_were_released(keys));
        CHECK(manager.multiple_are_up(keys));
        CHECK_FALSE(manager.any_of_combo_was_released(keys));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK_FALSE): manager.multiple_are_down(buttons).
    TEST_CASE("batch6247 one invalid mouse combo follows invalid mapping semantics") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::MouseButton> buttons{static_cast<Salix::MouseButton>(6247)};
        CHECK_FALSE(manager.multiple_are_down(buttons));
        CHECK_FALSE(manager.multiple_are_held_down(buttons));
        CHECK_FALSE(manager.multiple_were_released(buttons));
        CHECK(manager.multiple_are_up(buttons));
        CHECK_FALSE(manager.any_of_combo_was_released(buttons));
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK_FALSE): manager.did_scroll(Salix::MouseScroll::Backward).
    TEST_CASE("batch6247 infinite wheel signs map to forward and backward directions") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MouseWheel = (std::numeric_limits<float>::infinity)();
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
        ImGui::GetIO().MouseWheel = -(std::numeric_limits<float>::infinity)();
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == 6247.
    TEST_CASE("batch6247 mouse position truncates large signed fractions toward zero") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().MousePos = ImVec2(6247.99f, -4726.99f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(x == 6247);
        CHECK(y == -4726);
    }

    // QA-006 teaching: MouseWheel sign determines forward/backward and the raw fractional vertical delta remains in ImGui IO; manager queries/update do not consume it. None never matches.
    // Observable (CHECK): first.get_mouse_scroll_delta() == doctest::Approx(-0.6247f).
    TEST_CASE("batch6247 separate managers observe identical shared IO wheel value") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager first, second;
        ImGui::GetIO().MouseWheel = -0.6247f;
        CHECK(first.get_mouse_scroll_delta() == doctest::Approx(-0.6247f));
        CHECK(second.get_mouse_scroll_delta() == doctest::Approx(-0.6247f));
        CHECK_FALSE(first.wants_to_quit());
        CHECK_FALSE(second.wants_to_quit());
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch6947") {
    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::Alpha2).
    TEST_CASE("batch6947 numeric key mapping covers Alpha2 Alpha3 Alpha4") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::Alpha2));
        CHECK(manager.is_up(Salix::KeyCode::Alpha3));
        CHECK(manager.is_up(Salix::KeyCode::Alpha4));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::Alpha6).
    TEST_CASE("batch6947 numeric key mapping covers Alpha6 Alpha7 Alpha8") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::Alpha6));
        CHECK(manager.is_up(Salix::KeyCode::Alpha7));
        CHECK(manager.is_up(Salix::KeyCode::Alpha8));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::F).
    TEST_CASE("batch6947 alphabetic key mapping covers F through I") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::F));
        CHECK(manager.is_up(Salix::KeyCode::G));
        CHECK(manager.is_up(Salix::KeyCode::H));
        CHECK(manager.is_up(Salix::KeyCode::I));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::J).
    TEST_CASE("batch6947 alphabetic key mapping covers J through M") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::J));
        CHECK(manager.is_up(Salix::KeyCode::K));
        CHECK(manager.is_up(Salix::KeyCode::L));
        CHECK(manager.is_up(Salix::KeyCode::M));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::N).
    TEST_CASE("batch6947 alphabetic key mapping covers N through Q") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::N));
        CHECK(manager.is_up(Salix::KeyCode::O));
        CHECK(manager.is_up(Salix::KeyCode::P));
        CHECK(manager.is_up(Salix::KeyCode::Q));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::R).
    TEST_CASE("batch6947 alphabetic key mapping covers R through U") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::R));
        CHECK(manager.is_up(Salix::KeyCode::S));
        CHECK(manager.is_up(Salix::KeyCode::T));
        CHECK(manager.is_up(Salix::KeyCode::U));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::F2).
    TEST_CASE("batch6947 function key mapping covers F2 through F5") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::F2));
        CHECK(manager.is_up(Salix::KeyCode::F3));
        CHECK(manager.is_up(Salix::KeyCode::F4));
        CHECK(manager.is_up(Salix::KeyCode::F5));
    }

    // QA-006 teaching: Enum conversion maps supported Salix keys/buttons to ImGui codes. Unmapped input returns false for press/held/release and true for up, without accessing an invalid IO index.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::F7).
    TEST_CASE("batch6947 function key mapping covers F7 through F9 and F11") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::F7));
        CHECK(manager.is_up(Salix::KeyCode::F8));
        CHECK(manager.is_up(Salix::KeyCode::F9));
        CHECK(manager.is_up(Salix::KeyCode::F11));
    }

    // QA-006 teaching: Held duration reads ImGui's frame-local DownDuration with the mapped key/button currently down; manager update itself does not advance time.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::F, 1.0f).
    TEST_CASE("batch6947 held duration paths execute mapped key and mouse comparisons") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        ImGui::GetIO().AddKeyEvent(ImGuiKey_F, true);
        ImGui::GetIO().MouseDown[ImGuiMouseButton_Left] = true;
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::F, 1.0f));
        CHECK_FALSE(manager.is_held_down_for(Salix::MouseButton::Left, 1.0f));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.multiple_are_down(keys).
    TEST_CASE("batch6947 combo loops visit all mapped keys and mouse buttons") {
        InputManagerContext fixture;
        Salix::ImGuiInputManager manager;
        const std::vector<Salix::KeyCode> keys{Salix::KeyCode::F, Salix::KeyCode::G, Salix::KeyCode::H};
        const std::vector<Salix::MouseButton> buttons{
            Salix::MouseButton::Left, Salix::MouseButton::Middle, Salix::MouseButton::Right};
        CHECK_FALSE(manager.multiple_are_down(keys));
        CHECK(manager.multiple_are_up(keys));
        CHECK_FALSE(manager.any_of_combo_was_released(keys));
        CHECK_FALSE(manager.multiple_are_down(buttons));
        CHECK(manager.multiple_are_up(buttons));
        CHECK_FALSE(manager.any_of_combo_was_released(buttons));
    }
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch7047") {
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_down(std::vector<Salix::KeyCode>{}).
    TEST_CASE("batch7047 empty key combo is vacuously all down") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_down(std::vector<Salix::KeyCode>{}));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down(std::vector<Salix::KeyCode>{}).
    TEST_CASE("batch7047 empty key combo is vacuously all held") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_held_down(std::vector<Salix::KeyCode>{}));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for(std::vector<Salix::KeyCode>{},7047.0f).
    TEST_CASE("batch7047 empty key combo is vacuously held for any duration") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_held_down_for(std::vector<Salix::KeyCode>{},7047.0f));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_were_released(std::vector<Salix::KeyCode>{}).
    TEST_CASE("batch7047 empty key combo is vacuously all released") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_were_released(std::vector<Salix::KeyCode>{}));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_up(std::vector<Salix::KeyCode>{}).
    TEST_CASE("batch7047 empty key combo is vacuously all up") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_up(std::vector<Salix::KeyCode>{}));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_down(std::vector<Salix::MouseButton>{}).
    TEST_CASE("batch7047 empty mouse combo is vacuously all down") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_down(std::vector<Salix::MouseButton>{}));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down(std::vector<Salix::MouseButton>{}).
    TEST_CASE("batch7047 empty mouse combo is vacuously all held") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_held_down(std::vector<Salix::MouseButton>{}));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for(std::vector<Salix::MouseButton>{},7047.0f).
    TEST_CASE("batch7047 empty mouse combo is vacuously held for any duration") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_held_down_for(std::vector<Salix::MouseButton>{},7047.0f));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_were_released(std::vector<Salix::MouseButton>{}).
    TEST_CASE("batch7047 empty mouse combo is vacuously all released") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_were_released(std::vector<Salix::MouseButton>{}));
    }
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_up(std::vector<Salix::MouseButton>{}).
    TEST_CASE("batch7047 empty mouse combo is vacuously all up") {
        InputManagerContext fixture; Salix::ImGuiInputManager manager;
        CHECK(manager.multiple_are_up(std::vector<Salix::MouseButton>{}));
    }
}

namespace {
struct Batch7147InputFrame {
    ImGuiContext* previous_test = ImGui::GetCurrentContext();
    ImGuiContext* previous_engine = Salix::ImGuiInputManager::get_context_for_testing();
    ImGuiContext* owned = ImGui::CreateContext();
    bool frame_open = false;

    Batch7147InputFrame() {
        ImGui::SetCurrentContext(owned);
        Salix::ImGuiInputManager::set_context_for_testing(owned);
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(800.0f, 600.0f);
        io.DeltaTime = 1.0f / 60.0f;
        if (io.Fonts->Fonts.empty()) io.Fonts->AddFontDefault();
        io.Fonts->Build();
    }

    ~Batch7147InputFrame() {
        if (frame_open) ImGui::EndFrame();
        Salix::ImGuiInputManager::set_context_for_testing(previous_engine);
        ImGui::DestroyContext(owned);
        ImGui::SetCurrentContext(previous_test);
    }

    ImGuiIO& io() { return ImGui::GetIO(); }

    void begin() {
        ImGui::NewFrame();
        frame_open = true;
    }

    void end() {
        if (frame_open) {
            ImGui::EndFrame();
            frame_open = false;
        }
    }

    void key_press(ImGuiKey key) {
        io().AddKeyEvent(key, true);
    }

    void key_release(ImGuiKey key) {
        io().AddKeyEvent(key, false);
    }

    void mouse_press(ImGuiMouseButton button) {
        io().AddMouseButtonEvent(button, true);
    }

    void mouse_release(ImGuiMouseButton button) {
        io().AddMouseButtonEvent(button, false);
    }
};
}

TEST_SUITE("Salix::input::ImGuiInputManagerBatch7147") {
    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_down({Salix::KeyCode::A, Salix::KeyCode::B}).
    TEST_CASE("batch7147 nonempty key combo all down reaches true aggregate return") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_A);
        frame.key_press(ImGuiKey_B);
        frame.begin();
        CHECK(manager.multiple_are_down({Salix::KeyCode::A, Salix::KeyCode::B}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down({Salix::KeyCode::C, Salix::KeyCode::D}).
    TEST_CASE("batch7147 nonempty key combo all held reaches true aggregate return") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_C);
        frame.key_press(ImGuiKey_D);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::KeyCode::C, Salix::KeyCode::D}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for({Salix::KeyCode::E, Salix::KeyCode::F}, 0.0f).
    TEST_CASE("batch7147 nonempty key combo held for zero duration reaches true aggregate return") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_E);
        frame.key_press(ImGuiKey_F);
        frame.begin();
        CHECK(manager.multiple_are_held_down_for({Salix::KeyCode::E, Salix::KeyCode::F}, 0.0f));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_were_released({Salix::KeyCode::G, Salix::KeyCode::H}).
    TEST_CASE("batch7147 nonempty key combo all released reaches true aggregate return") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_G);
        frame.key_press(ImGuiKey_H);
        frame.begin();
        frame.end();
        frame.key_release(ImGuiKey_G);
        frame.key_release(ImGuiKey_H);
        frame.begin();
        CHECK(manager.multiple_were_released({Salix::KeyCode::G, Salix::KeyCode::H}));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK): manager.any_of_combo_was_released({Salix::KeyCode::I, Salix::KeyCode::J}).
    TEST_CASE("batch7147 key release search returns true for first released key") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_I);
        frame.begin();
        frame.end();
        frame.key_release(ImGuiKey_I);
        frame.begin();
        CHECK(manager.any_of_combo_was_released({Salix::KeyCode::I, Salix::KeyCode::J}));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK): manager.any_of_combo_was_released({Salix::KeyCode::J, Salix::KeyCode::K}).
    TEST_CASE("batch7147 key release search returns true for later released key") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_K);
        frame.begin();
        frame.end();
        frame.key_release(ImGuiKey_K);
        frame.begin();
        CHECK(manager.any_of_combo_was_released({Salix::KeyCode::J, Salix::KeyCode::K}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_down({Salix::KeyCode::L}).
    TEST_CASE("batch7147 single pressed key satisfies nonempty all down aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_L);
        frame.begin();
        CHECK(manager.multiple_are_down({Salix::KeyCode::L}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down({Salix::KeyCode::M}).
    TEST_CASE("batch7147 single held key satisfies nonempty all held aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_M);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::KeyCode::M}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for({Salix::KeyCode::N}, 0.0f).
    TEST_CASE("batch7147 single held key satisfies zero duration aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_N);
        frame.begin();
        CHECK(manager.multiple_are_held_down_for({Salix::KeyCode::N}, 0.0f));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_were_released({Salix::KeyCode::O}).
    TEST_CASE("batch7147 single released key satisfies nonempty all released aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_O);
        frame.begin();
        frame.end();
        frame.key_release(ImGuiKey_O);
        frame.begin();
        CHECK(manager.multiple_were_released({Salix::KeyCode::O}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_down({Salix::KeyCode::P, Salix::KeyCode::Q, Salix::KeyCode::R}).
    TEST_CASE("batch7147 three pressed keys satisfy all down aggregate together") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_P);
        frame.key_press(ImGuiKey_Q);
        frame.key_press(ImGuiKey_R);
        frame.begin();
        CHECK(manager.multiple_are_down({Salix::KeyCode::P, Salix::KeyCode::Q, Salix::KeyCode::R}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down({Salix::KeyCode::S, Salix::KeyCode::T, Salix::KeyCode::U}).
    TEST_CASE("batch7147 three held keys satisfy all held aggregate together") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_S);
        frame.key_press(ImGuiKey_T);
        frame.key_press(ImGuiKey_U);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::KeyCode::S, Salix::KeyCode::T, Salix::KeyCode::U}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_down({Salix::MouseButton::Left, Salix::MouseButton::Right}).
    TEST_CASE("batch7147 left and right mouse press reaches true all down aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Left);
        frame.mouse_press(ImGuiMouseButton_Right);
        frame.begin();
        CHECK(manager.multiple_are_down({Salix::MouseButton::Left, Salix::MouseButton::Right}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down({Salix::MouseButton::Left, Salix::MouseButton::Middle}).
    TEST_CASE("batch7147 left and middle mouse hold reaches true all held aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Left);
        frame.mouse_press(ImGuiMouseButton_Middle);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::MouseButton::Left, Salix::MouseButton::Middle}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for({Salix::MouseButton::Middle, Salix::MouseButton::Right}, 0.0f).
    TEST_CASE("batch7147 middle and right mouse hold for zero reaches true aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Middle);
        frame.mouse_press(ImGuiMouseButton_Right);
        frame.begin();
        CHECK(manager.multiple_are_held_down_for({Salix::MouseButton::Middle, Salix::MouseButton::Right}, 0.0f));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_were_released({Salix::MouseButton::Left, Salix::MouseButton::Right}).
    TEST_CASE("batch7147 left and right mouse release reaches true all released aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Left);
        frame.mouse_press(ImGuiMouseButton_Right);
        frame.begin();
        frame.end();
        frame.mouse_release(ImGuiMouseButton_Left);
        frame.mouse_release(ImGuiMouseButton_Right);
        frame.begin();
        CHECK(manager.multiple_were_released({Salix::MouseButton::Left, Salix::MouseButton::Right}));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK): manager.any_of_combo_was_released({Salix::MouseButton::Left, Salix::MouseButton::Right}).
    TEST_CASE("batch7147 mouse release search returns true for first released button") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Left);
        frame.begin();
        frame.end();
        frame.mouse_release(ImGuiMouseButton_Left);
        frame.begin();
        CHECK(manager.any_of_combo_was_released({Salix::MouseButton::Left, Salix::MouseButton::Right}));
    }

    // QA-006 teaching: Mapped input predicates query ImGui's press-without-repeat, down, release and up state for the current synthetic frame, not a separately maintained engine input map.
    // Observable (CHECK): manager.any_of_combo_was_released({Salix::MouseButton::Left, Salix::MouseButton::Right}).
    TEST_CASE("batch7147 mouse release search returns true for later released button") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Right);
        frame.begin();
        frame.end();
        frame.mouse_release(ImGuiMouseButton_Right);
        frame.begin();
        CHECK(manager.any_of_combo_was_released({Salix::MouseButton::Left, Salix::MouseButton::Right}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_down({Salix::MouseButton::Left}).
    TEST_CASE("batch7147 single left mouse press satisfies nonempty all down aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Left);
        frame.begin();
        CHECK(manager.multiple_are_down({Salix::MouseButton::Left}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down({Salix::MouseButton::Middle}).
    TEST_CASE("batch7147 single middle mouse hold satisfies nonempty all held aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Middle);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::MouseButton::Middle}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down_for({Salix::MouseButton::Right}, 0.0f).
    TEST_CASE("batch7147 single right mouse hold satisfies zero duration aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Right);
        frame.begin();
        CHECK(manager.multiple_are_held_down_for({Salix::MouseButton::Right}, 0.0f));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_were_released({Salix::MouseButton::Middle}).
    TEST_CASE("batch7147 single middle mouse release satisfies nonempty all released aggregate") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Middle);
        frame.begin();
        frame.end();
        frame.mouse_release(ImGuiMouseButton_Middle);
        frame.begin();
        CHECK(manager.multiple_were_released({Salix::MouseButton::Middle}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released({Salix::KeyCode::A, Salix::KeyCode::B}).
    TEST_CASE("batch7147 key aggregate true paths preserve unrelated released query false") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_A);
        frame.key_press(ImGuiKey_B);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::KeyCode::A, Salix::KeyCode::B}));
        CHECK_FALSE(manager.any_of_combo_was_released({Salix::KeyCode::A, Salix::KeyCode::B}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK_FALSE): manager.any_of_combo_was_released({Salix::MouseButton::Left, Salix::MouseButton::Right}).
    TEST_CASE("batch7147 mouse aggregate true paths preserve unrelated released query false") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.mouse_press(ImGuiMouseButton_Left);
        frame.mouse_press(ImGuiMouseButton_Right);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::MouseButton::Left, Salix::MouseButton::Right}));
        CHECK_FALSE(manager.any_of_combo_was_released({Salix::MouseButton::Left, Salix::MouseButton::Right}));
    }

    // QA-006 teaching: ImGui aggregate all-of queries require every listed frame predicate (empty list is true); any-release short-circuits on a released mapped member and is false for empty. Press and held derive from separate ImGui queries.
    // Observable (CHECK): manager.multiple_are_held_down({Salix::KeyCode::C}).
    TEST_CASE("batch7147 simultaneous key and mouse aggregate true paths coexist in one frame") {
        Batch7147InputFrame frame;
        Salix::ImGuiInputManager manager;
        frame.key_press(ImGuiKey_C);
        frame.mouse_press(ImGuiMouseButton_Left);
        frame.begin();
        CHECK(manager.multiple_are_held_down({Salix::KeyCode::C}));
        CHECK(manager.multiple_are_held_down({Salix::MouseButton::Left}));
    }
}
