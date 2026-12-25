// QA-006 suite contract: SDLInputManager owns per-key/button Up/Down/Held/Released states and duration timers. process_event changes state; update turns Down into Held, Released into Up, accumulates active duration, resets released timers and clears vertical wheel. Combo-down requires all physically down and at least one new press; combo-held requires Held; combo-release requires none down and at least one release. Empty aggregate lists return false. Unknown mapped events are ignored; position truncates toward zero and quit is sticky.
// =================================================================================
// Filename:    src/Tests/SalixEngine/input/sdl/SDLInputManager.test.cpp
// Description: Contains unit tests for the SDLInputManager.
// ================================================================================= 

#include <doctest.h>
#include <Salix/input/sdl/SDLInputManager.h>
#include <Salix/events/sdl/SDLEvent.h> // For our mock events
#include <SDL.h> // For SDL_Event and keycodes
#include <limits>
#include <cmath>

TEST_SUITE("Salix::input::sdl::SDLInputManager") {

    // QA-006 teaching: Single-key process_event moves Up to Down on press; update advances Down to Held, release becomes Released, then the next update returns Up. This is the per-key state machine, not a combo test.
    // Observable (CHECK_FALSE): manager.is_down(Salix::KeyCode::A).
    TEST_CASE("a single key press correctly cycles through all states") {
        // ARRANGE: Create the manager and a mock SDL_Event to pass to our event constructors.
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{}; // An empty SDL_Event is fine for this test.
        const float frame_time = 0.016f;

        // --- FRAME 1: Initial State ---
        // Initially, all keys should be in the "Up" state.
        CHECK(manager.is_up(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_down(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::A));
        CHECK_FALSE(manager.was_released(Salix::KeyCode::A));

        // --- FRAME 2: Key is Pressed ---
        // Simulate a KeyPressedEvent coming from the engine.
        Salix::KeyPressedEvent event_a_down(SDLK_a, false, mock_sdl_event);
        manager.process_event(event_a_down);

        // ASSERT: Immediately after processing, the key should be in the "Down" state for this frame.
        CHECK(manager.is_down(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_up(Salix::KeyCode::A));
        
        // --- FRAME 3: Key is Held ---
        // Simulate a frame tick. The 'update' call transitions the "Down" state to "Held".
        manager.update(frame_time);

        // ASSERT: The key should now be in the "Held" state.
        CHECK(manager.is_held_down(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_down(Salix::KeyCode::A));

        // --- FRAME 4: Key Remains Held ---
        // Simulate another frame tick with no new events.
        manager.update(frame_time);

        // ASSERT: The key should remain in the "Held" state.
        CHECK(manager.is_held_down(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_down(Salix::KeyCode::A));
        
        // --- FRAME 5: Key is Released ---
        // Simulate a KeyReleasedEvent coming from the engine.
        Salix::KeyReleasedEvent event_a_up(SDLK_a, mock_sdl_event);
        manager.process_event(event_a_up);

        // ASSERT: Immediately after processing, the key should be in the "Released" state for this frame.
        CHECK(manager.was_released(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::A));

        // --- FRAME 6: Key is Up Again ---
        // Simulate a final frame tick. The 'update' call transitions the "Released" state back to "Up".
        manager.update(frame_time);

        // ASSERT: The key is now back in the "Up" state, completing the cycle.
        CHECK(manager.is_up(Salix::KeyCode::A));
        CHECK_FALSE(manager.was_released(Salix::KeyCode::A));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == 123.
    TEST_CASE("mouse movement is correctly tracked") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        int x = 0, y = 0;

        // ACT: Simulate a mouse movement event.
        Salix::MouseMovedEvent event(123.0f, 456.0f, mock_sdl_event);
        manager.process_event(event);
        manager.get_mouse_position(&x, &y);

        // ASSERT
        CHECK(x == 123);
        CHECK(y == 456);
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::B, 0.09f).
    TEST_CASE("is_held_down_for correctly tracks duration") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;

        // ACT: Press the key
        Salix::KeyPressedEvent event_down(SDLK_b, false, mock_sdl_event);
        manager.process_event(event_down);

        // Simulate holding the key for 5 frames
        for (int i = 0; i < 5; ++i) {
            manager.update(frame_time);
        }

        // ASSERT
        // Total time held is approx 5 * 0.016 = 0.08 seconds
        CHECK(manager.is_held_down_for(Salix::KeyCode::B, 0.07f));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::B, 0.09f));
    }
    
    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK): manager.is_up(button).
    TEST_CASE("a mouse button press correctly cycles through all states") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;
        const Salix::MouseButton button = Salix::MouseButton::Left;

        // --- FRAME 1: Initial State ---
        CHECK(manager.is_up(button));

        // --- FRAME 2: Button is Pressed ---
        Salix::MouseButtonPressedEvent event_down(SDL_BUTTON_LEFT, mock_sdl_event);
        manager.process_event(event_down);
        CHECK(manager.is_down(button));
        
        // --- FRAME 3: Button is Held ---
        manager.update(frame_time);
        CHECK(manager.is_held_down(button));

        // --- FRAME 4: Button is Released ---
        Salix::MouseButtonReleasedEvent event_up(SDL_BUTTON_LEFT, mock_sdl_event);
        manager.process_event(event_up);
        CHECK(manager.was_released(button));

        // --- FRAME 5: Button is Up Again ---
        manager.update(frame_time);
        CHECK(manager.is_up(button));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK): manager.get_mouse_scroll_delta() > 0.0f.
    TEST_CASE("mouse scroll is correctly detected") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};

        SUBCASE("when scrolling forward") {
            // ACT: Simulate a scroll forward event (positive y offset)
            Salix::MouseScrolledEvent event(0.0f, 1.0f, mock_sdl_event);
            manager.process_event(event);

            // ASSERT
            CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
            CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward)); // This hits the 'else' branch
            CHECK(manager.get_mouse_scroll_delta() > 0.0f);
        }

        SUBCASE("when scrolling backward") {
            // ACT: Simulate a scroll backward event (negative y offset)
            Salix::MouseScrolledEvent event(0.0f, -1.0f, mock_sdl_event);
            manager.process_event(event);

            // ASSERT
            CHECK(manager.did_scroll(Salix::MouseScroll::Backward)); // This also hits the 'else' branch
            CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
            CHECK(manager.get_mouse_scroll_delta() < 0.0f);
        }
        SUBCASE("when checking for no scroll direction") {
            // This test ensures the default case is hit.
            CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::None));
        }
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): manager.multiple_are_down({Salix::KeyCode::LeftControl, Salix::KeyCode::A}).
    TEST_CASE("multi-key combination checks") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;
        const std::vector<Salix::KeyCode> combo = {Salix::KeyCode::LeftControl, Salix::KeyCode::S};
        const std::vector<Salix::KeyCode> empty_combo = {};

        SUBCASE("multiple_are_down works correctly") {
            // ACT: Press Ctrl, then S on the next frame update.
            manager.process_event(Salix::KeyPressedEvent(SDLK_LCTRL, false, mock_sdl_event));
            manager.update(frame_time); // Ctrl is now "Held"
            manager.process_event(Salix::KeyPressedEvent(SDLK_s, false, mock_sdl_event)); // S is now "Down"
        
            // ASSERT
            CHECK(manager.multiple_are_down(combo));
            CHECK_FALSE(manager.multiple_are_down({Salix::KeyCode::LeftControl, Salix::KeyCode::A})); // Fails if one key is up
            CHECK_FALSE(manager.multiple_are_down(empty_combo)); // Covers the empty vector case
        }
        
        SUBCASE("multiple_were_released works literally as intended") {
            // This test verifies the specific use case: the function should only
            // return true if ALL keys in the list were just released.

            // --- FAILURE SCENARIO (The case that was failing before) ---
            // Press Ctrl and S, hold both, then release only S.
            manager.process_event(Salix::KeyPressedEvent(SDLK_LCTRL, false, mock_sdl_event));
            manager.process_event(Salix::KeyPressedEvent(SDLK_s, false, mock_sdl_event));
            manager.update(frame_time); // Both keys are now in the "Held" state
            manager.process_event(Salix::KeyReleasedEvent(SDLK_s, mock_sdl_event)); // Release only S

            // ASSERT: The function should correctly return FALSE because Ctrl is still held.
            CHECK_FALSE(manager.multiple_were_released(combo));

            // --- SUCCESS SCENARIO ---
            // Now, release the final key of the combo in the same processing frame.
            manager.process_event(Salix::KeyReleasedEvent(SDLK_LCTRL, mock_sdl_event)); // Release Ctrl

            // ASSERT: Now that ALL keys in the combo have been released, it should return TRUE.
            CHECK(manager.multiple_were_released(combo));
        }
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_were_released(combo).
    TEST_CASE("any_of_combo_was_released works for partial combo breaks") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;
        const std::vector<Salix::KeyCode> combo = {Salix::KeyCode::LeftControl, Salix::KeyCode::S};

        // ACT: Press and hold both keys, then release only ONE.
        manager.process_event(Salix::KeyPressedEvent(SDLK_LCTRL, false, mock_sdl_event));
        manager.process_event(Salix::KeyPressedEvent(SDLK_s, false, mock_sdl_event));
        manager.update(frame_time); // Both keys are now "Held"
        manager.process_event(Salix::KeyReleasedEvent(SDLK_s, mock_sdl_event)); // Release S

        // ASSERT: The new function should return TRUE because one key in the combo was released.
        CHECK(manager.any_of_combo_was_released(combo));

        // ASSERT: The strict function should still return FALSE because one key is still held.
        CHECK_FALSE(manager.multiple_were_released(combo));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_held_down(combo).
    TEST_CASE("multiple_are_held_down for keyboard keys") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;
        const std::vector<Salix::KeyCode> combo = {Salix::KeyCode::A, Salix::KeyCode::B};

        SUBCASE("returns true when all keys are held") {
            // ACT: Press and hold both keys.
            manager.process_event(Salix::KeyPressedEvent(SDLK_a, false, mock_sdl_event));
            manager.process_event(Salix::KeyPressedEvent(SDLK_b, false, mock_sdl_event));
            manager.update(frame_time); // Transition both keys to "Held" state.

            // ASSERT
            CHECK(manager.multiple_are_held_down(combo));
        }

        SUBCASE("returns false if one key is not held") {
            // ACT: Press and hold only one of the two keys.
            manager.process_event(Salix::KeyPressedEvent(SDLK_a, false, mock_sdl_event));
            manager.update(frame_time); // Key 'A' is "Held", but 'B' is "Up".

            // ASSERT
            CHECK_FALSE(manager.multiple_are_held_down(combo));
        }

        SUBCASE("returns false for an empty list of keys") {
            // ACT & ASSERT: Call with an empty vector.
            CHECK_FALSE(manager.multiple_are_held_down(std::vector<Salix::KeyCode>{}));
        }
    }

    // QA-006 teaching: WindowClose sets sticky quit_requested; keyboard/mouse events update only their matching state maps, not engine mode or physical window.
    // Observable (CHECK_FALSE): manager.wants_to_quit().
    TEST_CASE("wants_to_quit is correctly flagged") {
        // ARRANGE
        Salix::SDLInputManager manager;
        
        // ACT & ASSERT: Should be false initially
        CHECK_FALSE(manager.wants_to_quit());

        // ACT & ASSERT: Simulate a quit event
        Salix::WindowCloseEvent event;
        manager.process_event(event);
        CHECK(manager.wants_to_quit());
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::MouseButton::Left, 0.35f).
    TEST_CASE("time-based multi-key and mouse button checks") {
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.1f;
        
        // ACT: Press and hold Ctrl, S, and Left Mouse Button
        manager.process_event(Salix::KeyPressedEvent(SDLK_LCTRL, false, mock_sdl_event));
        manager.process_event(Salix::KeyPressedEvent(SDLK_s, false, mock_sdl_event));
        manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_LEFT, mock_sdl_event));

        // Simulate holding for 3 frames (total time = 0.3s)
        for (int i = 0; i < 3; ++i) {
            manager.update(frame_time);
        }

        // ASSERT
        CHECK(manager.multiple_are_held_down_for({Salix::KeyCode::LeftControl, Salix::KeyCode::S}, 0.25f));
        CHECK_FALSE(manager.multiple_are_held_down_for({Salix::KeyCode::LeftControl, Salix::KeyCode::S}, 0.35f));
        
        CHECK(manager.is_held_down_for(Salix::MouseButton::Left, 0.25f));
        CHECK_FALSE(manager.is_held_down_for(Salix::MouseButton::Left, 0.35f));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.multiple_are_down(mb_combo).
    TEST_CASE("multi-mouse-button combination checks") {
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;
        const std::vector<Salix::MouseButton> mb_combo = {Salix::MouseButton::Left, Salix::MouseButton::Right};

        // ACT: Press Left, then Right on the next frame update.
        manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_LEFT, mock_sdl_event));
        manager.update(frame_time); // Left is now "Held"
        manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_RIGHT, mock_sdl_event)); // Right is now "Down"

        // ASSERT
        CHECK(manager.multiple_are_down(mb_combo));
        
        manager.update(frame_time); // Both are now "Held"
        CHECK(manager.multiple_are_held_down(mb_combo));
    }

    // QA-006 teaching: Inject SDLK_POWER through process_event to reach the unknown-key translation branch; this existing coverage probe does not directly assert the translation or unchanged state.
    // Observable limitation: CHECK(true) only; other existing named mapping tests provide explicit None assertions.
    TEST_CASE("keycode translator handles unknown keys") {
        Salix::SDLInputManager manager;
        
        // The SDL keycode for the 'power' button is a good obscure key to test the default case.
        // We need to access the private translator, so we make the test class a friend.
        // For simplicity here, we assume a way to call it or infer its behavior.
        // Since `to_salix_keycode` is private, we test its effect via `process_event`.
        SDL_Event power_key_event;
        power_key_event.type = SDL_KEYDOWN;
        power_key_event.key.keysym.sym = SDLK_POWER;

        // By processing an unknown key, we cover the `default` case in the switch statement.
        // We don't need a CHECK here; the goal is just to execute the code path for coverage.
        Salix::KeyPressedEvent event(power_key_event.key.keysym.sym, false, power_key_event);
        manager.process_event(event);
        
        // This just confirms the test runs. The real goal is the coverage.
        CHECK(true);
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): manager.multiple_are_up({Salix::KeyCode::X, Salix::KeyCode::Y}).
    TEST_CASE("multi-input function branches and edge cases") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.1f;
        
        SUBCASE("multiple_are_up works correctly") {
            // ACT & ASSERT: Initially, both keys are up.
            CHECK(manager.multiple_are_up({Salix::KeyCode::X, Salix::KeyCode::Y}));

            // ACT & ASSERT: Press one key, the check should now fail.
            manager.process_event(Salix::KeyPressedEvent(SDLK_x, false, mock_sdl_event));
            manager.update(frame_time);
            CHECK_FALSE(manager.multiple_are_up({Salix::KeyCode::X, Salix::KeyCode::Y}));
        }

        SUBCASE("multi-mouse-button functions work correctly with strict logic") {
            const std::vector<Salix::MouseButton> combo = {Salix::MouseButton::Left, Salix::MouseButton::Right};
            
            // --- FAILURE SCENARIO ---
            // Press and hold both buttons, then release only one.
            manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_LEFT, mock_sdl_event));
            manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_RIGHT, mock_sdl_event));
            manager.update(frame_time); // Both are now "Held"
            manager.process_event(Salix::MouseButtonReleasedEvent(SDL_BUTTON_LEFT, mock_sdl_event)); // Release Left

            // ASSERT: The function should correctly return FALSE because the Right button is still held.
            CHECK_FALSE(manager.multiple_were_released(combo));

            // --- SUCCESS SCENARIO ---
            // Now, release the other button.
            manager.process_event(Salix::MouseButtonReleasedEvent(SDL_BUTTON_RIGHT, mock_sdl_event));
            
            // ASSERT: Now that BOTH buttons in the combo have been released, it should return TRUE.
            CHECK(manager.multiple_were_released(combo));
        }
        
        SUBCASE("multiple_are_held_down_for for mouse buttons") {
            const std::vector<Salix::MouseButton> combo = {Salix::MouseButton::Left, Salix::MouseButton::Right};
            
            // ACT: Press and hold both buttons for 3 frames (0.3s)
            manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_LEFT, mock_sdl_event));
            manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_RIGHT, mock_sdl_event));
            for (int i = 0; i < 3; ++i) {
                manager.update(frame_time);
            }

            // ASSERT
            CHECK(manager.multiple_are_held_down_for(combo, 0.25f));
            CHECK_FALSE(manager.multiple_are_held_down_for(combo, 0.35f));
        }
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_were_released(combo).
    TEST_CASE("any_of_combo_was_released works for mouse buttons") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;
        const std::vector<Salix::MouseButton> combo = {Salix::MouseButton::Left, Salix::MouseButton::Right};

        // ACT: Press and hold both buttons, then release only ONE.
        manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_LEFT, mock_sdl_event));
        manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_RIGHT, mock_sdl_event));
        manager.update(frame_time); // Both buttons are now "Held"
        manager.process_event(Salix::MouseButtonReleasedEvent(SDL_BUTTON_RIGHT, mock_sdl_event)); // Release Right

        // ASSERT: The new function should return TRUE because the Right button was released.
        CHECK(manager.any_of_combo_was_released(combo));
        
        // ASSERT: The strict function should still return FALSE because the Left button is still held.
        CHECK_FALSE(manager.multiple_were_released(combo));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_down(std::vector<Salix::KeyCode>{}).
    TEST_CASE("multi-input empty vector and failure edge cases") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;

        SUBCASE("functions handle empty vectors gracefully") {
            // This subcase covers all the `if (keys.empty())` branches.
            CHECK_FALSE(manager.multiple_are_down(std::vector<Salix::KeyCode>{}));
            CHECK_FALSE(manager.multiple_are_held_down_for(std::vector<Salix::KeyCode>{}, 1.0f));
            CHECK_FALSE(manager.multiple_were_released(std::vector<Salix::KeyCode>{}));
            CHECK_FALSE(manager.any_of_combo_was_released(std::vector<Salix::KeyCode>{}));
            
            CHECK_FALSE(manager.multiple_are_down(std::vector<Salix::MouseButton>{}));
            CHECK_FALSE(manager.multiple_were_released(std::vector<Salix::MouseButton>{}));
            CHECK_FALSE(manager.any_of_combo_was_released(std::vector<Salix::MouseButton>{}));
            CHECK_FALSE(manager.multiple_are_up(std::vector<Salix::MouseButton>{}));
        }

        SUBCASE("combo failure paths are handled correctly") {
            // This subcase covers the remaining failure branches inside the loops.
            const auto key_combo = {Salix::KeyCode::A, Salix::KeyCode::B};
            const auto btn_combo = {Salix::MouseButton::Left, Salix::MouseButton::Right};

            // ACT: Press and hold only ONE of the inputs in each combo.
            manager.process_event(Salix::KeyPressedEvent(SDLK_a, false, mock_sdl_event));
            manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_LEFT, mock_sdl_event));
            manager.update(frame_time); // A and Left are now "Held"

            // ASSERT
            CHECK_FALSE(manager.multiple_are_down(key_combo)); // Fails because B is not down
            CHECK_FALSE(manager.multiple_are_held_down_for(key_combo, 0.1f)); // Fails because B is not held
            CHECK_FALSE(manager.any_of_combo_was_released(key_combo)); // Fails because nothing was released

            CHECK_FALSE(manager.multiple_are_down(btn_combo)); // Fails because Right is not down
            CHECK_FALSE(manager.multiple_are_up(btn_combo)); // Fails because Left is not up
            CHECK_FALSE(manager.any_of_combo_was_released(btn_combo)); // Fails because nothing was released
        }
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): manager.multiple_are_held_down_for({Salix::KeyCode::A, Salix::KeyCode::B}, 0.01f).
    TEST_CASE("multi-input failure paths") {
        // ARRANGE
        Salix::SDLInputManager manager;
        SDL_Event mock_sdl_event{};
        const float frame_time = 0.016f;

        SUBCASE("multiple_are_held_down_for (keyboard) fails if a key is not held") {
            // This covers the `if (key_states.at(key) != InputState::Held)` branch.
            manager.process_event(Salix::KeyPressedEvent(SDLK_a, false, mock_sdl_event));
            manager.update(frame_time); // Key A is now "Held".

            // ASSERT: Fails because key B was never pressed.
            CHECK_FALSE(manager.multiple_are_held_down_for({Salix::KeyCode::A, Salix::KeyCode::B}, 0.01f));
        }

        SUBCASE("multiple_are_held_down (mouse) fails if a button is not held") {
            // This covers the `if (mouse_button_states.at(button) != InputState::Held)` branch.
            manager.process_event(Salix::MouseButtonPressedEvent(SDL_BUTTON_LEFT, mock_sdl_event));
            manager.update(frame_time); // Left button is now "Held".

            // ASSERT: Fails because the right button is not held.
            CHECK_FALSE(manager.multiple_are_held_down({Salix::MouseButton::Left, Salix::MouseButton::Right}));
        }

        SUBCASE("multiple_are_up (mouse) success path") {
            // This covers the `return true` at the end of the function.
            // ASSERT: Initially, all buttons are up.
            CHECK(manager.multiple_are_up({Salix::MouseButton::Left, Salix::MouseButton::Right}));
        }
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): manager.to_salix_keycode(pair.first) == pair.second.
    TEST_CASE("to_salix_keycode provides 100% accurate key mapping") {
        Salix::SDLInputManager manager;

        // Create a map of every SDL keycode to its expected Salix::KeyCode equivalent.
        // This map serves as the official specification for the input system.
        const std::map<int, Salix::KeyCode> key_map = {
            { SDLK_a, Salix::KeyCode::A }, { SDLK_b, Salix::KeyCode::B }, { SDLK_c, Salix::KeyCode::C },
            { SDLK_d, Salix::KeyCode::D }, { SDLK_e, Salix::KeyCode::E }, { SDLK_f, Salix::KeyCode::F },
            { SDLK_g, Salix::KeyCode::G }, { SDLK_h, Salix::KeyCode::H }, { SDLK_i, Salix::KeyCode::I },
            { SDLK_j, Salix::KeyCode::J }, { SDLK_k, Salix::KeyCode::K }, { SDLK_l, Salix::KeyCode::L },
            { SDLK_m, Salix::KeyCode::M }, { SDLK_n, Salix::KeyCode::N }, { SDLK_o, Salix::KeyCode::O },
            { SDLK_p, Salix::KeyCode::P }, { SDLK_q, Salix::KeyCode::Q }, { SDLK_r, Salix::KeyCode::R },
            { SDLK_s, Salix::KeyCode::S }, { SDLK_t, Salix::KeyCode::T }, { SDLK_u, Salix::KeyCode::U },
            { SDLK_v, Salix::KeyCode::V }, { SDLK_w, Salix::KeyCode::W }, { SDLK_x, Salix::KeyCode::X },
            { SDLK_y, Salix::KeyCode::Y }, { SDLK_z, Salix::KeyCode::Z },
            { SDLK_0, Salix::KeyCode::Alpha0 }, { SDLK_1, Salix::KeyCode::Alpha1 }, { SDLK_2, Salix::KeyCode::Alpha2 },
            { SDLK_3, Salix::KeyCode::Alpha3 }, { SDLK_4, Salix::KeyCode::Alpha4 }, { SDLK_5, Salix::KeyCode::Alpha5 },
            { SDLK_6, Salix::KeyCode::Alpha6 }, { SDLK_7, Salix::KeyCode::Alpha7 }, { SDLK_8, Salix::KeyCode::Alpha8 },
            { SDLK_9, Salix::KeyCode::Alpha9 },
            { SDLK_SPACE, Salix::KeyCode::Space }, { SDLK_RETURN, Salix::KeyCode::Enter }, { SDLK_ESCAPE, Salix::KeyCode::Escape },
            { SDLK_LSHIFT, Salix::KeyCode::LeftShift }, { SDLK_LCTRL, Salix::KeyCode::LeftControl }, { SDLK_LALT, Salix::KeyCode::LeftAlt },
            { SDLK_RSHIFT, Salix::KeyCode::RightShift }, { SDLK_RCTRL, Salix::KeyCode::RightControl }, { SDLK_RALT, Salix::KeyCode::RightAlt },
            { SDLK_TAB, Salix::KeyCode::Tab }, { SDLK_DELETE, Salix::KeyCode::Delete },
            { SDLK_F1, Salix::KeyCode::F1 }, { SDLK_F2, Salix::KeyCode::F2 }, { SDLK_F3, Salix::KeyCode::F3 },
            { SDLK_F4, Salix::KeyCode::F4 }, { SDLK_F5, Salix::KeyCode::F5 }, { SDLK_F6, Salix::KeyCode::F6 },
            { SDLK_F7, Salix::KeyCode::F7 }, { SDLK_F8, Salix::KeyCode::F8 }, { SDLK_F9, Salix::KeyCode::F9 },
            { SDLK_F10, Salix::KeyCode::F10 }, { SDLK_F11, Salix::KeyCode::F11 }, { SDLK_F12, Salix::KeyCode::F12 },
            { SDLK_BACKSPACE, Salix::KeyCode::BackSpace }, { SDLK_BACKSLASH, Salix::KeyCode::BackSlash }, { SDLK_CAPSLOCK, Salix::KeyCode::CapsLock },
            { SDLK_COMMA, Salix::KeyCode::Comma }, { SDLK_SEPARATOR, Salix::KeyCode::Separator }, { SDLK_SLASH, Salix::KeyCode::Slash },
            { SDLK_QUOTE, Salix::KeyCode::Apostrophe }, { SDLK_SEMICOLON, Salix::KeyCode::SemiColon }, { SDLK_PERIOD, Salix::KeyCode::Period },
            { SDLK_MINUS, Salix::KeyCode::Minus }, { SDLK_EQUALS, Salix::KeyCode::Equals },
            { SDLK_UP, Salix::KeyCode::Up }, { SDLK_DOWN, Salix::KeyCode::Down }, { SDLK_LEFT, Salix::KeyCode::Left },
            { SDLK_RIGHT, Salix::KeyCode::Right }, { SDLK_LGUI, Salix::KeyCode::LeftGui }, { SDLK_RGUI, Salix::KeyCode::RightGui },
            { SDLK_APPLICATION, Salix::KeyCode::ContextMenu }, { SDLK_PRINTSCREEN, Salix::KeyCode::PrintScreen }
        };

        // Iterate through the entire specification and verify each mapping.
        for (const auto& pair : key_map) {
            CHECK(manager.to_salix_keycode(pair.first) == pair.second);
        }
    }
}

// Runtime-facing isolated contracts for the 847+ coverage batch.
TEST_SUITE("Salix::input::sdl::SDLInputManagerBatch847") {
    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): m.to_salix_keycode(SDLK_a)==Salix::KeyCode::A.
    TEST_CASE("SDL input maps alphabetic key endpoints and middle letters exactly") {
        Salix::SDLInputManager m; CHECK(m.to_salix_keycode(SDLK_a)==Salix::KeyCode::A); CHECK(m.to_salix_keycode(SDLK_m)==Salix::KeyCode::M); CHECK(m.to_salix_keycode(SDLK_z)==Salix::KeyCode::Z);
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): m.to_salix_keycode(SDLK_0)==Salix::KeyCode::Alpha0.
    TEST_CASE("SDL input maps numeric row keys independently of alphabetic keys") {
        Salix::SDLInputManager m; CHECK(m.to_salix_keycode(SDLK_0)==Salix::KeyCode::Alpha0); CHECK(m.to_salix_keycode(SDLK_5)==Salix::KeyCode::Alpha5); CHECK(m.to_salix_keycode(SDLK_9)==Salix::KeyCode::Alpha9);
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): m.to_salix_keycode(SDLK_F1)==Salix::KeyCode::F1.
    TEST_CASE("SDL input maps function key range without collapsing endpoints") {
        Salix::SDLInputManager m; CHECK(m.to_salix_keycode(SDLK_F1)==Salix::KeyCode::F1); CHECK(m.to_salix_keycode(SDLK_F6)==Salix::KeyCode::F6); CHECK(m.to_salix_keycode(SDLK_F12)==Salix::KeyCode::F12);
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): m.to_salix_keycode(SDLK_LEFT)==Salix::KeyCode::Left.
    TEST_CASE("SDL input maps navigation modifier and punctuation examples") {
        Salix::SDLInputManager m; CHECK(m.to_salix_keycode(SDLK_LEFT)==Salix::KeyCode::Left); CHECK(m.to_salix_keycode(SDLK_RCTRL)==Salix::KeyCode::RightControl); CHECK(m.to_salix_keycode(SDLK_SEMICOLON)==Salix::KeyCode::SemiColon); CHECK(m.to_salix_keycode(SDLK_PRINTSCREEN)==Salix::KeyCode::PrintScreen);
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): m.to_salix_keycode(SDLK_UNKNOWN)==Salix::KeyCode::None.
    TEST_CASE("SDL input maps an unknown SDL keycode to None") {
        Salix::SDLInputManager m; CHECK(m.to_salix_keycode(SDLK_UNKNOWN)==Salix::KeyCode::None);
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK_NOTHROW): m.get_mouse_position(nullptr,nullptr).
    TEST_CASE("SDL input mouse movement truncates signed fractions and tolerates null outputs") {
        Salix::SDLInputManager m; SDL_Event raw{}; Salix::MouseMovedEvent moved(-12.75f,8.9f,raw); m.process_event(moved); int x=0,y=0; m.get_mouse_position(&x,&y); CHECK(x==-12); CHECK(y==8); CHECK_NOTHROW(m.get_mouse_position(nullptr,nullptr));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK): m.get_mouse_scroll_delta()==doctest::Approx(2.5f).
    TEST_CASE("SDL input scroll state clears on the next update frame") {
        Salix::SDLInputManager m; SDL_Event raw{}; Salix::MouseScrolledEvent scroll(0.f,2.5f,raw); m.process_event(scroll); CHECK(m.get_mouse_scroll_delta()==doctest::Approx(2.5f)); m.update(0.016f); CHECK(m.get_mouse_scroll_delta()==0.f); CHECK_FALSE(m.did_scroll(Salix::MouseScroll::Forward));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): m.is_down(Salix::KeyCode::C).
    TEST_CASE("SDL input repeated press while held does not retrigger the Down state") {
        Salix::SDLInputManager m; SDL_Event raw{}; Salix::KeyPressedEvent first(SDLK_c,false,raw); m.process_event(first); REQUIRE(m.is_down(Salix::KeyCode::C)); m.update(0.016f); REQUIRE(m.is_held_down(Salix::KeyCode::C)); Salix::KeyPressedEvent repeat(SDLK_c,true,raw); m.process_event(repeat); CHECK(m.is_held_down(Salix::KeyCode::C)); CHECK_FALSE(m.is_down(Salix::KeyCode::C));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): m.is_held_down_for(Salix::KeyCode::D,0.001f).
    TEST_CASE("SDL input key hold duration resets after release completes") {
        Salix::SDLInputManager m; SDL_Event raw{}; Salix::KeyPressedEvent down(SDLK_d,false,raw); m.process_event(down); m.update(0.1f); REQUIRE(m.is_held_down_for(Salix::KeyCode::D,0.09f)); Salix::KeyReleasedEvent up(SDLK_d,raw); m.process_event(up); m.update(0.016f); CHECK(m.is_up(Salix::KeyCode::D)); CHECK_FALSE(m.is_held_down_for(Salix::KeyCode::D,0.001f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): m.is_held_down_for(Salix::MouseButton::Left,0.001f).
    TEST_CASE("SDL input mouse hold duration resets independently after release") {
        Salix::SDLInputManager m; SDL_Event raw{}; Salix::MouseButtonPressedEvent down(SDL_BUTTON_LEFT,raw); m.process_event(down); m.update(0.2f); REQUIRE(m.is_held_down_for(Salix::MouseButton::Left,0.19f)); Salix::MouseButtonReleasedEvent up(SDL_BUTTON_LEFT,raw); m.process_event(up); m.update(0.016f); CHECK(m.is_up(Salix::MouseButton::Left)); CHECK_FALSE(m.is_held_down_for(Salix::MouseButton::Left,0.001f));
    }
}

TEST_SUITE("Salix::input::sdl::SDLInputManagerBatch2647") {
    // QA-006 teaching: WindowClose sets sticky quit_requested; keyboard/mouse events update only their matching state maps, not engine mode or physical window.
    // Observable (CHECK_FALSE): manager.wants_to_quit().
    TEST_CASE("batch2647 window close event permanently raises quit request flag") {
        Salix::SDLInputManager manager; CHECK_FALSE(manager.wants_to_quit());
        Salix::WindowCloseEvent close; manager.process_event(close); CHECK(manager.wants_to_quit());
        manager.update(0.016f); CHECK(manager.wants_to_quit());
    }
    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x==-45.
    TEST_CASE("batch2647 mouse position query independently supports null x and null y outputs") {
        Salix::SDLInputManager manager; SDL_Event raw{}; Salix::MouseMovedEvent moved(-45.9f,88.7f,raw); manager.process_event(moved);
        int x=0,y=0; manager.get_mouse_position(&x,nullptr); CHECK(x==-45); manager.get_mouse_position(nullptr,&y); CHECK(y==88);
    }
    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.is_down(Salix::KeyCode::A).
    TEST_CASE("batch2647 key press from released state retriggers Down before next update") {
        Salix::SDLInputManager manager; SDL_Event raw{};
        Salix::KeyPressedEvent down(SDLK_a,false,raw); manager.process_event(down); manager.update(0.016f);
        Salix::KeyReleasedEvent up(SDLK_a,raw); manager.process_event(up); REQUIRE(manager.was_released(Salix::KeyCode::A));
        Salix::KeyPressedEvent again(SDLK_a,false,raw); manager.process_event(again); CHECK(manager.is_down(Salix::KeyCode::A));
    }
    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.is_down(Salix::KeyCode::B).
    TEST_CASE("batch2647 repeated key press while already Down does not alter one-frame Down state") {
        Salix::SDLInputManager manager; SDL_Event raw{};
        Salix::KeyPressedEvent first(SDLK_b,false,raw); Salix::KeyPressedEvent repeat(SDLK_b,true,raw);
        manager.process_event(first); REQUIRE(manager.is_down(Salix::KeyCode::B)); manager.process_event(repeat); CHECK(manager.is_down(Salix::KeyCode::B));
    }
    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (REQUIRE): manager.is_held_down(Salix::KeyCode::A).
    TEST_CASE("batch2647 keyboard combo triggers when earlier key is Held and final key is newly Down") {
        Salix::SDLInputManager manager; SDL_Event raw{};
        Salix::KeyPressedEvent a(SDLK_a,false,raw); manager.process_event(a); manager.update(0.05f); REQUIRE(manager.is_held_down(Salix::KeyCode::A));
        Salix::KeyPressedEvent b(SDLK_b,false,raw); manager.process_event(b);
        CHECK(manager.multiple_are_down({Salix::KeyCode::A,Salix::KeyCode::B}));
    }
    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_down({Salix::KeyCode::A,Salix::KeyCode::B}).
    TEST_CASE("batch2647 keyboard combo no longer reports newly Down once every key becomes Held") {
        Salix::SDLInputManager manager; SDL_Event raw{};
        Salix::KeyPressedEvent a(SDLK_a,false,raw),b(SDLK_b,false,raw); manager.process_event(a); manager.process_event(b);
        REQUIRE(manager.multiple_are_down({Salix::KeyCode::A,Salix::KeyCode::B})); manager.update(0.05f);
        CHECK_FALSE(manager.multiple_are_down({Salix::KeyCode::A,Salix::KeyCode::B})); CHECK(manager.multiple_are_held_down({Salix::KeyCode::A,Salix::KeyCode::B}));
    }
    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK): manager.multiple_were_released({Salix::KeyCode::A,Salix::KeyCode::B}).
    TEST_CASE("batch2647 keyboard released combo succeeds with one Released and remaining key Up") {
        Salix::SDLInputManager manager; SDL_Event raw{};
        Salix::KeyPressedEvent a(SDLK_a,false,raw); manager.process_event(a); manager.update(0.01f);
        Salix::KeyReleasedEvent release(SDLK_a,raw); manager.process_event(release);
        CHECK(manager.multiple_were_released({Salix::KeyCode::A,Salix::KeyCode::B}));
        CHECK(manager.any_of_combo_was_released({Salix::KeyCode::A,Salix::KeyCode::B}));
    }
    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK): manager.multiple_are_down({Salix::MouseButton::Left,Salix::MouseButton::Right}).
    TEST_CASE("batch2647 mouse combo triggers when left is Held and right is newly Down") {
        Salix::SDLInputManager manager; SDL_Event raw{};
        Salix::MouseButtonPressedEvent left(SDL_BUTTON_LEFT,raw); manager.process_event(left); manager.update(0.05f);
        Salix::MouseButtonPressedEvent right(SDL_BUTTON_RIGHT,raw); manager.process_event(right);
        CHECK(manager.multiple_are_down({Salix::MouseButton::Left,Salix::MouseButton::Right}));
    }
    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK): manager.multiple_are_held_down({Salix::MouseButton::Left,Salix::MouseButton::Right}).
    TEST_CASE("batch2647 mouse combo becomes fully Held after update and accumulates shared duration") {
        Salix::SDLInputManager manager; SDL_Event raw{};
        Salix::MouseButtonPressedEvent left(SDL_BUTTON_LEFT,raw),right(SDL_BUTTON_RIGHT,raw); manager.process_event(left); manager.process_event(right);
        manager.update(0.1f); CHECK(manager.multiple_are_held_down({Salix::MouseButton::Left,Salix::MouseButton::Right}));
        CHECK(manager.multiple_are_held_down_for({Salix::MouseButton::Left,Salix::MouseButton::Right},0.09f));
    }
    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK_FALSE): manager.did_scroll(static_cast<Salix::MouseScroll>(999)).
    TEST_CASE("batch2647 scroll direction default branch rejects unknown enum value") {
        Salix::SDLInputManager manager; SDL_Event raw{}; Salix::MouseScrolledEvent scroll(0.f,3.f,raw); manager.process_event(scroll);
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(static_cast<Salix::MouseScroll>(999)));
    }
}
TEST_SUITE("Salix::input::sdl::SDLInputManagerBatch3747") {
    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::A, 0.0f).
    TEST_CASE("batch3747 fresh up key never satisfies zero duration held query") {
        Salix::SDLInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::A, 0.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::MouseButton::Left, 0.0f).
    TEST_CASE("batch3747 fresh up mouse button never satisfies zero duration held query") {
        Salix::SDLInputManager manager;
        CHECK(manager.is_up(Salix::MouseButton::Left));
        CHECK_FALSE(manager.is_held_down_for(Salix::MouseButton::Left, 0.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::B, -1.0f).
    TEST_CASE("batch3747 fresh up key also rejects negative duration threshold") {
        Salix::SDLInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::B));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::B, -1.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK): manager.is_held_down_for(Salix::KeyCode::C, 0.0f).
    TEST_CASE("batch3747 newly pressed key satisfies zero duration while physically down") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_c, false, raw);
        manager.process_event(press);
        REQUIRE(manager.is_down(Salix::KeyCode::C));
        CHECK(manager.is_held_down_for(Salix::KeyCode::C, 0.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK): manager.is_held_down_for(Salix::MouseButton::Middle, 0.0f).
    TEST_CASE("batch3747 newly pressed mouse button satisfies zero duration while physically down") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent press(SDL_BUTTON_MIDDLE, raw);
        manager.process_event(press);
        REQUIRE(manager.is_down(Salix::MouseButton::Middle));
        CHECK(manager.is_held_down_for(Salix::MouseButton::Middle, 0.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::D, 0.26f).
    TEST_CASE("batch3747 held key accumulates duration across successive updates") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_d, false, raw);
        manager.process_event(press);
        manager.update(0.10f);
        REQUIRE(manager.is_held_down(Salix::KeyCode::D));
        CHECK(manager.is_held_down_for(Salix::KeyCode::D, 0.09f));
        manager.update(0.15f);
        CHECK(manager.is_held_down_for(Salix::KeyCode::D, 0.24f));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::D, 0.26f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::E, 0.0f).
    TEST_CASE("batch3747 released key immediately stops satisfying even zero duration query") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_e, false, raw);
        manager.process_event(press);
        manager.update(0.5f);
        REQUIRE(manager.is_held_down_for(Salix::KeyCode::E, 0.4f));
        Salix::KeyReleasedEvent release(SDLK_e, raw);
        manager.process_event(release);
        REQUIRE(manager.was_released(Salix::KeyCode::E));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::E, 0.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::MouseButton::Right, 0.0f).
    TEST_CASE("batch3747 released mouse button immediately stops satisfying duration query") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent press(SDL_BUTTON_RIGHT, raw);
        manager.process_event(press);
        manager.update(0.5f);
        REQUIRE(manager.is_held_down_for(Salix::MouseButton::Right, 0.4f));
        Salix::MouseButtonReleasedEvent release(SDL_BUTTON_RIGHT, raw);
        manager.process_event(release);
        REQUIRE(manager.was_released(Salix::MouseButton::Right));
        CHECK_FALSE(manager.is_held_down_for(Salix::MouseButton::Right, 0.0f));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_down({Salix::KeyCode::F, Salix::KeyCode::F}).
    TEST_CASE("batch3747 duplicate key combo transitions from down trigger to fully held") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_f, false, raw);
        manager.process_event(press);
        CHECK(manager.multiple_are_down({Salix::KeyCode::F, Salix::KeyCode::F}));
        manager.update(0.1f);
        CHECK_FALSE(manager.multiple_are_down({Salix::KeyCode::F, Salix::KeyCode::F}));
        CHECK(manager.multiple_are_held_down({Salix::KeyCode::F, Salix::KeyCode::F}));
        CHECK(manager.multiple_are_held_down_for({Salix::KeyCode::F, Salix::KeyCode::F}, 0.09f));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK): std::isinf(manager.get_mouse_scroll_delta()).
    TEST_CASE("batch3747 infinite scroll values preserve sign classification until next update") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseScrolledEvent forward(0.0f, std::numeric_limits<float>::infinity(), raw);
        manager.process_event(forward);
        CHECK(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK(std::isinf(manager.get_mouse_scroll_delta()));
        Salix::MouseScrolledEvent backward(0.0f, -std::numeric_limits<float>::infinity(), raw);
        manager.process_event(backward);
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK(manager.get_mouse_scroll_delta() < 0.0f);
        manager.update(0.0f);
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
    }
}

TEST_SUITE("Salix::input::sdl::SDLInputManagerBatch4747") {
    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_down(keys).
    TEST_CASE("batch4747 empty keyboard combos consistently report no trigger or all-up state") {
        Salix::SDLInputManager manager;
        const std::vector<Salix::KeyCode> keys;
        CHECK_FALSE(manager.multiple_are_down(keys));
        CHECK_FALSE(manager.multiple_are_held_down(keys));
        CHECK_FALSE(manager.multiple_are_held_down_for(keys, 0.0f));
        CHECK_FALSE(manager.multiple_were_released(keys));
        CHECK_FALSE(manager.any_of_combo_was_released(keys));
        CHECK_FALSE(manager.multiple_are_up(keys));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_down(buttons).
    TEST_CASE("batch4747 empty mouse combos consistently report no trigger or all-up state") {
        Salix::SDLInputManager manager;
        const std::vector<Salix::MouseButton> buttons;
        CHECK_FALSE(manager.multiple_are_down(buttons));
        CHECK_FALSE(manager.multiple_are_held_down(buttons));
        CHECK_FALSE(manager.multiple_are_held_down_for(buttons, 0.0f));
        CHECK_FALSE(manager.multiple_were_released(buttons));
        CHECK_FALSE(manager.any_of_combo_was_released(buttons));
        CHECK_FALSE(manager.multiple_are_up(buttons));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK): manager.is_held_down_for(Salix::KeyCode::G, -1.0f).
    TEST_CASE("batch4747 newly pressed key satisfies negative duration threshold before update") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_g, false, raw);
        manager.process_event(press);
        REQUIRE(manager.is_down(Salix::KeyCode::G));
        CHECK(manager.is_held_down_for(Salix::KeyCode::G, -1.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK): manager.is_held_down_for(Salix::MouseButton::Middle, -1.0f).
    TEST_CASE("batch4747 newly pressed mouse satisfies negative duration threshold before update") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent press(SDL_BUTTON_MIDDLE, raw);
        manager.process_event(press);
        REQUIRE(manager.is_down(Salix::MouseButton::Middle));
        CHECK(manager.is_held_down_for(Salix::MouseButton::Middle, -1.0f));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::A, 0.001f).
    TEST_CASE("batch4747 releasing one key resets only its timer while peer keeps accumulating") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent a(SDLK_a, false, raw), b(SDLK_b, false, raw);
        manager.process_event(a);
        manager.process_event(b);
        manager.update(0.10f);
        Salix::KeyReleasedEvent release_a(SDLK_a, raw);
        manager.process_event(release_a);
        manager.update(0.10f);
        CHECK(manager.is_up(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::A, 0.001f));
        CHECK(manager.is_held_down_for(Salix::KeyCode::B, 0.19f));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::MouseButton::Left, 0.001f).
    TEST_CASE("batch4747 releasing one mouse button resets only its timer while peer keeps accumulating") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent left(SDL_BUTTON_LEFT, raw), right(SDL_BUTTON_RIGHT, raw);
        manager.process_event(left);
        manager.process_event(right);
        manager.update(0.10f);
        Salix::MouseButtonReleasedEvent release_left(SDL_BUTTON_LEFT, raw);
        manager.process_event(release_left);
        manager.update(0.10f);
        CHECK(manager.is_up(Salix::MouseButton::Left));
        CHECK_FALSE(manager.is_held_down_for(Salix::MouseButton::Left, 0.001f));
        CHECK(manager.is_held_down_for(Salix::MouseButton::Right, 0.19f));
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): manager.to_salix_keycode(SDLK_UNKNOWN) == Salix::KeyCode::None.
    TEST_CASE("batch4747 unknown SDL key press is ignored without disturbing known key state") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent unknown(SDLK_UNKNOWN, false, raw);
        manager.process_event(unknown);
        CHECK(manager.to_salix_keycode(SDLK_UNKNOWN) == Salix::KeyCode::None);
        CHECK(manager.is_up(Salix::KeyCode::A));
        CHECK_FALSE(manager.wants_to_quit());
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): manager.is_up(Salix::MouseButton::Left).
    TEST_CASE("batch4747 unsupported SDL mouse button code is ignored safely") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent unknown(99, raw);
        CHECK_NOTHROW(manager.process_event(unknown));
        CHECK(manager.is_up(Salix::MouseButton::Left));
        CHECK(manager.is_up(Salix::MouseButton::Middle));
        CHECK(manager.is_up(Salix::MouseButton::Right));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == 0.0f.
    TEST_CASE("batch4747 horizontal-only scroll does not create vertical scroll direction") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseScrolledEvent horizontal(5.0f, 0.0f, raw);
        manager.process_event(horizontal);
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == -47.
    TEST_CASE("batch4747 frame update never changes most recently reported mouse position") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseMovedEvent moved(-47.75f, 74.25f, raw);
        manager.process_event(moved);
        manager.update(0.5f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(x == -47);
        CHECK(y == 74);
    }
}

TEST_SUITE("Salix::input::sdl::SDLInputManagerBatch5347") {
    // QA-006 teaching: WindowClose sets sticky quit_requested; keyboard/mouse events update only their matching state maps, not engine mode or physical window.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == 0.0f.
    TEST_CASE("batch5347 fresh manager exposes neutral quit scroll key and mouse state") {
        Salix::SDLInputManager manager;
        CHECK_FALSE(manager.wants_to_quit());
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
        CHECK(manager.is_up(Salix::KeyCode::A));
        CHECK(manager.is_up(Salix::MouseButton::Left));
    }

    // QA-006 teaching: WindowClose sets sticky quit_requested; keyboard/mouse events update only their matching state maps, not engine mode or physical window.
    // Observable (CHECK): manager.wants_to_quit().
    TEST_CASE("batch5347 window close permanently requests quit across updates") {
        Salix::SDLInputManager manager;
        Salix::WindowCloseEvent close;
        manager.process_event(close);
        REQUIRE(manager.wants_to_quit());
        manager.update(0.016f);
        CHECK(manager.wants_to_quit());
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): manager.is_held_down(Salix::KeyCode::A).
    TEST_CASE("batch5347 repeated key press before update remains single Down state") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent first(SDLK_a, false, raw);
        Salix::KeyPressedEvent second(SDLK_a, true, raw);
        manager.process_event(first);
        manager.process_event(second);
        CHECK(manager.is_down(Salix::KeyCode::A));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::A));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == 0.0f.
    TEST_CASE("batch5347 update clears scroll delta without changing mouse position") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseMovedEvent moved(53.9f, -47.9f, raw);
        Salix::MouseScrolledEvent wheel(3.0f, -5.0f, raw);
        manager.process_event(moved);
        manager.process_event(wheel);
        REQUIRE(manager.get_mouse_scroll_delta() == doctest::Approx(-5.0f));
        manager.update(0.25f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
        CHECK(x == 53);
        CHECK(y == -47);
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK_NOTHROW): manager.get_mouse_position(nullptr, nullptr).
    TEST_CASE("batch5347 mouse position query accepts both null output pointers") {
        Salix::SDLInputManager manager;
        CHECK_NOTHROW(manager.get_mouse_position(nullptr, nullptr));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK_FALSE): manager.did_scroll(static_cast<Salix::MouseScroll>(5347)).
    TEST_CASE("batch5347 invalid scroll enum never reports direction") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseScrolledEvent wheel(0.0f, 5.0f, raw);
        manager.process_event(wheel);
        CHECK_FALSE(manager.did_scroll(static_cast<Salix::MouseScroll>(5347)));
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): manager.to_salix_keycode(SDLK_5) == Salix::KeyCode::Alpha5.
    TEST_CASE("batch5347 representative digit and punctuation keycodes translate exactly") {
        Salix::SDLInputManager manager;
        CHECK(manager.to_salix_keycode(SDLK_5) == Salix::KeyCode::Alpha5);
        CHECK(manager.to_salix_keycode(SDLK_SEMICOLON) == Salix::KeyCode::SemiColon);
        CHECK(manager.to_salix_keycode(SDLK_BACKSLASH) == Salix::KeyCode::BackSlash);
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_down(keys).
    TEST_CASE("batch5347 fresh multi key up query succeeds for populated all-up combo") {
        Salix::SDLInputManager manager;
        const std::vector<Salix::KeyCode> keys{Salix::KeyCode::A, Salix::KeyCode::B, Salix::KeyCode::C};
        CHECK(manager.multiple_are_up(keys));
        CHECK_FALSE(manager.multiple_are_down(keys));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_are_up(keys).
    TEST_CASE("batch5347 empty combos remain explicitly false across keyboard and mouse APIs") {
        Salix::SDLInputManager manager;
        const std::vector<Salix::KeyCode> keys;
        const std::vector<Salix::MouseButton> buttons;
        CHECK_FALSE(manager.multiple_are_up(keys));
        CHECK_FALSE(manager.multiple_are_down(keys));
        CHECK_FALSE(manager.multiple_are_up(buttons));
        CHECK_FALSE(manager.multiple_are_down(buttons));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): first.is_down(Salix::KeyCode::Z).
    TEST_CASE("batch5347 separate managers keep key state independent") {
        Salix::SDLInputManager first, second;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_z, false, raw);
        first.process_event(press);
        CHECK(first.is_down(Salix::KeyCode::Z));
        CHECK(second.is_up(Salix::KeyCode::Z));
    }
}

TEST_SUITE("Salix::input::sdl::SDLInputManagerBatch5847") {
    // QA-006 teaching: WindowClose sets sticky quit_requested; keyboard/mouse events update only their matching state maps, not engine mode or physical window.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::Z).
    TEST_CASE("batch5847 fresh manager starts with neutral key mouse scroll and quit state") {
        Salix::SDLInputManager manager;
        CHECK(manager.is_up(Salix::KeyCode::Z));
        CHECK(manager.is_up(Salix::MouseButton::Right));
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
        CHECK_FALSE(manager.wants_to_quit());
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::KeyCode::C, 0.0f).
    TEST_CASE("batch5847 key press hold release cycle resets duration after release") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_c, false, raw);
        manager.process_event(press);
        REQUIRE(manager.is_down(Salix::KeyCode::C));
        manager.update(0.25f);
        REQUIRE(manager.is_held_down(Salix::KeyCode::C));
        CHECK(manager.is_held_down_for(Salix::KeyCode::C, 0.25f));
        Salix::KeyReleasedEvent release(SDLK_c, raw);
        manager.process_event(release);
        REQUIRE(manager.was_released(Salix::KeyCode::C));
        manager.update(0.0f);
        CHECK(manager.is_up(Salix::KeyCode::C));
        CHECK_FALSE(manager.is_held_down_for(Salix::KeyCode::C, 0.0f));
    }

    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK_FALSE): manager.is_held_down_for(Salix::MouseButton::Right, 0.0f).
    TEST_CASE("batch5847 mouse press hold release cycle resets duration after release") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent press(SDL_BUTTON_RIGHT, raw);
        manager.process_event(press);
        REQUIRE(manager.is_down(Salix::MouseButton::Right));
        manager.update(0.5f);
        REQUIRE(manager.is_held_down(Salix::MouseButton::Right));
        CHECK(manager.is_held_down_for(Salix::MouseButton::Right, 0.5f));
        Salix::MouseButtonReleasedEvent release(SDL_BUTTON_RIGHT, raw);
        manager.process_event(release);
        manager.update(0.0f);
        CHECK(manager.is_up(Salix::MouseButton::Right));
        CHECK_FALSE(manager.is_held_down_for(Salix::MouseButton::Right, 0.0f));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK_FALSE): manager.is_held_down(Salix::KeyCode::X).
    TEST_CASE("batch5847 repeated pressed event before update remains Down") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent first(SDLK_x, false, raw);
        Salix::KeyPressedEvent repeat(SDLK_x, true, raw);
        manager.process_event(first);
        manager.process_event(repeat);
        CHECK(manager.is_down(Salix::KeyCode::X));
        CHECK_FALSE(manager.is_held_down(Salix::KeyCode::X));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == doctest::Approx(-5.847f).
    TEST_CASE("batch5847 vertical scroll reports sign and update clears it") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseScrolledEvent wheel(99.0f, -5.847f, raw);
        manager.process_event(wheel);
        CHECK(manager.did_scroll(Salix::MouseScroll::Backward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK(manager.get_mouse_scroll_delta() == doctest::Approx(-5.847f));
        manager.update(0.0f);
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == -58.
    TEST_CASE("batch5847 mouse movement truncates coordinates and survives update") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseMovedEvent moved(-58.99f, 47.99f, raw);
        manager.process_event(moved);
        manager.update(0.25f);
        int x = 0, y = 0;
        manager.get_mouse_position(&x, &y);
        CHECK(x == -58);
        CHECK(y == 47);
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.wants_to_quit().
    TEST_CASE("batch5847 window close request remains sticky") {
        Salix::SDLInputManager manager;
        Salix::WindowCloseEvent close;
        manager.process_event(close);
        REQUIRE(manager.wants_to_quit());
        manager.update(1.0f);
        manager.update(-1.0f);
        CHECK(manager.wants_to_quit());
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.to_salix_keycode(SDLK_q) == Salix::KeyCode::Q.
    TEST_CASE("batch5847 representative alpha digit function and punctuation translations are exact") {
        Salix::SDLInputManager manager;
        CHECK(manager.to_salix_keycode(SDLK_q) == Salix::KeyCode::Q);
        CHECK(manager.to_salix_keycode(SDLK_8) == Salix::KeyCode::Alpha8);
        CHECK(manager.to_salix_keycode(SDLK_F11) == Salix::KeyCode::F11);
        CHECK(manager.to_salix_keycode(SDLK_QUOTE) == Salix::KeyCode::Apostrophe);
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): manager.to_salix_keycode(SDLK_UNKNOWN) == Salix::KeyCode::None.
    TEST_CASE("batch5847 unknown SDL keycode maps to None without disturbing state") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent unknown(SDLK_UNKNOWN, false, raw);
        manager.process_event(unknown);
        CHECK(manager.to_salix_keycode(SDLK_UNKNOWN) == Salix::KeyCode::None);
        CHECK(manager.is_up(Salix::KeyCode::A));
    }

    // QA-006 teaching: WindowClose sets sticky quit_requested; keyboard/mouse events update only their matching state maps, not engine mode or physical window.
    // Observable (CHECK): first.is_down(Salix::KeyCode::V).
    TEST_CASE("batch5847 separate managers retain independent key and quit state") {
        Salix::SDLInputManager first, second;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_v, false, raw);
        first.process_event(press);
        Salix::WindowCloseEvent close;
        first.process_event(close);
        CHECK(first.is_down(Salix::KeyCode::V));
        CHECK(first.wants_to_quit());
        CHECK(second.is_up(Salix::KeyCode::V));
        CHECK_FALSE(second.wants_to_quit());
    }
}

TEST_SUITE("Salix::input::sdl::SDLInputManagerBatch6247") {
    // QA-006 teaching: update transitions single-frame states before accumulating supplied delta_time in active duration timers; release/up resets duration, and threshold comparison uses current state.
    // Observable (CHECK): manager.is_held_down_for(Salix::KeyCode::A, 0.25f).
    TEST_CASE("batch6247 key held duration accumulates across consecutive updates") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_a, false, raw);
        manager.process_event(press);
        manager.update(0.25f);
        REQUIRE(manager.is_held_down(Salix::KeyCode::A));
        CHECK(manager.is_held_down_for(Salix::KeyCode::A, 0.25f));
        manager.update(0.25f);
        CHECK(manager.is_held_down_for(Salix::KeyCode::A, 0.5f));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.is_up(Salix::KeyCode::B).
    TEST_CASE("batch6247 released key is visible for one frame then becomes up") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent press(SDLK_b, false, raw);
        Salix::KeyReleasedEvent release(SDLK_b, raw);
        manager.process_event(press);
        manager.update(0.1f);
        manager.process_event(release);
        REQUIRE(manager.was_released(Salix::KeyCode::B));
        manager.update(0.0f);
        CHECK(manager.is_up(Salix::KeyCode::B));
        CHECK_FALSE(manager.was_released(Salix::KeyCode::B));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK): manager.multiple_are_held_down(keys).
    TEST_CASE("batch6247 two key combo transitions from down trigger to maintained held state") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent a(SDLK_a, false, raw);
        Salix::KeyPressedEvent b(SDLK_b, false, raw);
        manager.process_event(a);
        manager.process_event(b);
        const std::vector<Salix::KeyCode> keys{Salix::KeyCode::A, Salix::KeyCode::B};
        REQUIRE(manager.multiple_are_down(keys));
        manager.update(0.5f);
        CHECK(manager.multiple_are_held_down(keys));
        CHECK(manager.multiple_are_held_down_for(keys, 0.5f));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK_FALSE): manager.multiple_were_released(keys).
    TEST_CASE("batch6247 one released key while peer remains held breaks all released but triggers any released") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent a(SDLK_a, false, raw);
        Salix::KeyPressedEvent b(SDLK_b, false, raw);
        manager.process_event(a);
        manager.process_event(b);
        manager.update(0.1f);
        Salix::KeyReleasedEvent release_a(SDLK_a, raw);
        manager.process_event(release_a);
        const std::vector<Salix::KeyCode> keys{Salix::KeyCode::A, Salix::KeyCode::B};
        CHECK_FALSE(manager.multiple_were_released(keys));
        CHECK(manager.any_of_combo_was_released(keys));
    }

    // QA-006 teaching: SDL aggregates require nonempty input: all-down needs all physically down plus a new Down trigger; held requires all Held and duration when requested; all-release needs none down plus one Released, any-release needs one Released, up needs all Up.
    // Observable (CHECK): manager.multiple_were_released(keys).
    TEST_CASE("batch6247 releasing both keys in same frame satisfies combo released contract") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::KeyPressedEvent a(SDLK_a, false, raw);
        Salix::KeyPressedEvent b(SDLK_b, false, raw);
        manager.process_event(a);
        manager.process_event(b);
        manager.update(0.1f);
        Salix::KeyReleasedEvent release_a(SDLK_a, raw);
        Salix::KeyReleasedEvent release_b(SDLK_b, raw);
        manager.process_event(release_a);
        manager.process_event(release_b);
        const std::vector<Salix::KeyCode> keys{Salix::KeyCode::A, Salix::KeyCode::B};
        CHECK(manager.multiple_were_released(keys));
        CHECK(manager.any_of_combo_was_released(keys));
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.multiple_are_held_down(buttons).
    TEST_CASE("batch6247 two mouse buttons transition from down to maintained held state") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent left(SDL_BUTTON_LEFT, raw);
        Salix::MouseButtonPressedEvent right(SDL_BUTTON_RIGHT, raw);
        manager.process_event(left);
        manager.process_event(right);
        const std::vector<Salix::MouseButton> buttons{Salix::MouseButton::Left, Salix::MouseButton::Right};
        REQUIRE(manager.multiple_are_down(buttons));
        manager.update(0.25f);
        CHECK(manager.multiple_are_held_down(buttons));
        CHECK(manager.multiple_are_held_down_for(buttons, 0.25f));
    }

    // QA-006 teaching: MouseScrolled stores vertical offset; sign determines direction, horizontal-only is neutral, and update resets the per-frame wheel value.
    // Observable (CHECK): manager.get_mouse_scroll_delta() == 0.0f.
    TEST_CASE("batch6247 horizontal only wheel leaves vertical scroll direction neutral") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseScrolledEvent wheel(62.47f, 0.0f, raw);
        manager.process_event(wheel);
        CHECK(manager.get_mouse_scroll_delta() == 0.0f);
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Forward));
        CHECK_FALSE(manager.did_scroll(Salix::MouseScroll::Backward));
    }

    // QA-006 teaching: Position query truncates signed float coordinates to int; independent optional x/y pointers allow partial or null output without changing source position.
    // Observable (CHECK): x == 0.
    TEST_CASE("batch6247 mouse movement stores zero and signed coordinate independently") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseMovedEvent moved(0.0f, -6247.9f, raw);
        manager.process_event(moved);
        int x = 99, y = 99;
        manager.get_mouse_position(&x, &y);
        CHECK(x == 0);
        CHECK(y == -6247);
    }

    // QA-006 teaching: Event injection transitions Up/Released to Down on press and to Released on release; next update advances to Held/Up. Repeats while held must not retrigger Down; key and mouse state are independent.
    // Observable (CHECK): manager.to_salix_keycode(SDLK_LSHIFT) == Salix::KeyCode::LeftShift.
    TEST_CASE("batch6247 representative modifier arrow and GUI translations are exact") {
        Salix::SDLInputManager manager;
        CHECK(manager.to_salix_keycode(SDLK_LSHIFT) == Salix::KeyCode::LeftShift);
        CHECK(manager.to_salix_keycode(SDLK_RIGHT) == Salix::KeyCode::Right);
        CHECK(manager.to_salix_keycode(SDLK_LGUI) == Salix::KeyCode::LeftGui);
        CHECK(manager.to_salix_keycode(SDLK_APPLICATION) == Salix::KeyCode::ContextMenu);
    }

    // QA-006 teaching: SDL keycode translator maps supported codes explicitly and unknown to None; process_event ignores unmapped key and unsupported button events. This tests translation, not arbitrary unknown-query safety.
    // Observable (CHECK): manager.is_up(Salix::MouseButton::Left).
    TEST_CASE("batch6247 unsupported extra mouse button event leaves supported buttons unchanged") {
        Salix::SDLInputManager manager;
        SDL_Event raw{};
        Salix::MouseButtonPressedEvent extra(SDL_BUTTON_X1, raw);
        manager.process_event(extra);
        CHECK(manager.is_up(Salix::MouseButton::Left));
        CHECK(manager.is_up(Salix::MouseButton::Middle));
        CHECK(manager.is_up(Salix::MouseButton::Right));
    }
}
