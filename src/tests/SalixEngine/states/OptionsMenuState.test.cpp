// QA-006: OptionsMenuState is an Engine-controlled ImGui menu with a Back-to-Launcher action; rendering and file dialogs are placeholders, not implemented options.
// Batch7247OptionsFrame creates an isolated headless Dear ImGui context and restores the previous context/input binding on destruction.
// activate_button primes a named window and invokes Dear ImGui's item-activation path, not physical SDL mouse hit-testing or GPU pixels. MockEngineInterface only counts transitions.
#define IMGUI_DEFINE_MATH_OPERATORS
#include <doctest.h>
#include <Salix/states/OptionsMenuState.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineMode.h>
#include <Salix/input/ImGuiInputManager.h>
#include <Tests/SalixEngine/mocking/core/MockEngineInterface.h>
#include <Tests/SalixEngine/mocking/gui/MockIGui.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <imgui.h>
#include <imgui_internal.h>

namespace {

struct Batch7247OptionsFrame {
    ImGuiContext* previous = ImGui::GetCurrentContext();
    ImGuiContext* previous_engine = Salix::ImGuiInputManager::get_context_for_testing();
    ImGuiContext* owned = ImGui::CreateContext();

    Batch7247OptionsFrame() {
        ImGui::SetCurrentContext(owned);
        Salix::ImGuiInputManager::set_context_for_testing(owned);
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2(1280.0f, 720.0f);
        io.DeltaTime = 1.0f / 60.0f;
        if (io.Fonts->Fonts.empty()) {
            io.Fonts->AddFontDefault();
        }
        io.Fonts->Build();
    }

    ~Batch7247OptionsFrame() {
        ImGui::SetCurrentContext(owned);
        Salix::ImGuiInputManager::set_context_for_testing(previous_engine);
        ImGui::DestroyContext(owned);
        ImGui::SetCurrentContext(previous);
    }

    template<typename Fn>
    void run(Fn&& fn) {
        ImGui::SetCurrentContext(owned);
        ImGui::NewFrame();
        fn();
        ImGui::EndFrame();
    }

    template<typename Fn>
    bool activate_button(const char* window_name, const char* label, Fn&& fn) {
        // Prime the real state UI once so the named ImGui window exists.
        run(fn);

        ImGui::SetCurrentContext(owned);
        ImGuiWindow* window = ImGui::FindWindowByName(window_name);
        if (!window) {
            return false;
        }

        const ImGuiID id = window->GetID(label);
        if (id == 0) {
            return false;
        }

        // State tests own the response to ImGui::Button(), not SDL/backend
        // hit-testing. Use Dear ImGui's programmatic activation path to make
        // the real button report pressed on the next frame.
        ImGui::ActivateItemByID(id);
        ImGui::NewFrame();
        fn();
        ImGui::EndFrame();
        return true;
    }
};

Salix::InitContext batch7247_options_context(
    MockEngineInterface& engine,
    Salix::IGui* gui = nullptr) {
    Salix::InitContext context{};
    context.engine = &engine;
    context.gui = gui;
    return context;
}

} // namespace

TEST_SUITE("Salix::states::OptionsMenuStateBatch7247") {
    // QA-006 teaching: Constructing and destroying a fresh state is safe before any Engine, ImGui or renderer enters its lifecycle.
    TEST_CASE("batch7247 options state construction and destruction are safe") {
        Salix::OptionsMenuState state;
        CHECK(true);
    }

    // QA-006 teaching: on_enter tells the injected EngineInterface to select Options mode exactly once.
    TEST_CASE("batch7247 options on enter sets options engine mode") {
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        CHECK(engine.current_mode == Salix::EngineMode::Options);
        CHECK(engine.set_mode_calls == 1);
    }

    // QA-006 teaching: Missing GUI is permitted for entry-mode bookkeeping even though no options window can be drawn.
    TEST_CASE("batch7247 options on enter works with null GUI") {
        MockEngineInterface engine;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine));
        CHECK(engine.current_mode == Salix::EngineMode::Options);
    }

    // QA-006 teaching: Two explicit on_enter calls each record mode selection; no automatic deduplication is promised.
    TEST_CASE("batch7247 repeated options on enter repeats explicit mode selection") {
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        const auto context = batch7247_options_context(engine, &gui);
        state.on_enter(context);
        state.on_enter(context);
        CHECK(engine.set_mode_calls == 2);
        CHECK(engine.current_mode == Salix::EngineMode::Options);
    }

    // QA-006 teaching: on_exit remains safe after entry and does not require a rendered GUI frame.
    TEST_CASE("batch7247 options on exit is safe after entry") {
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        CHECK_NOTHROW(state.on_exit());
    }

    // QA-006 teaching: render(nullptr) is a valid no-op in this placeholder state, not proof of an implemented options renderer.
    TEST_CASE("batch7247 options render is safe with null renderer") {
        Salix::OptionsMenuState state;
        CHECK_NOTHROW(state.render(nullptr));
    }

    // QA-006 teaching: A mock renderer should receive no begin/end frame calls from the inert OptionsMenuState render path.
    TEST_CASE("batch7247 options render is safe with mock renderer") {
        Salix::OptionsMenuState state;
        MockIRenderer renderer;
        CHECK_NOTHROW(state.render(&renderer));
        CHECK(renderer.begin_frame_calls == 0);
        CHECK(renderer.end_frame_calls == 0);
    }

    // QA-006 teaching: With no GUI, update skips ImGui construction and does not request a launcher state transition.
    TEST_CASE("batch7247 null GUI update safely skips menu construction") {
        MockEngineInterface engine;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine));
        CHECK_NOTHROW(state.update(0.0f));
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Repeated updates without GUI stay inert even for unusual signed delta values.
    TEST_CASE("batch7247 repeated null GUI updates remain inert") {
        MockEngineInterface engine;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine));
        state.update(-1.0f);
        state.update(7247.0f);
        CHECK(engine.switch_state_calls == 0);
        CHECK(engine.current_mode == Salix::EngineMode::Options);
    }

    // QA-006 teaching: An idle headless ImGui frame builds Options UI but must not switch Engine state without pressing Back.
    TEST_CASE("batch7247 idle options frame does not switch state") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Negative delta is ignored by the current placeholder update and cannot implicitly quit or transition.
    TEST_CASE("batch7247 negative delta options frame remains stable") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(-7247.0f); });
        CHECK(engine.switch_state_calls == 0);
        CHECK(engine.running);
    }

    // QA-006 teaching: Very large delta is equally ignored and must not alter Options engine mode.
    TEST_CASE("batch7247 large delta options frame remains stable") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(7247.0f); });
        CHECK(engine.switch_state_calls == 0);
        CHECK(engine.current_mode == Salix::EngineMode::Options);
    }

    // QA-006 teaching: OptionsMenuState builds an ImGui window with the exact Back button identity needed for activation.
    TEST_CASE("batch7247 options UI registers Back button in named ImGui window") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });

        ImGui::SetCurrentContext(frame.owned);
        ImGuiWindow* window = ImGui::FindWindowByName("Options Menu");
        REQUIRE(window != nullptr);
        CHECK(window->GetID("Back to Launcher") != 0);
    }

    // QA-006 teaching: An idle options window preserves engine running state without fake user input.
    TEST_CASE("batch7247 options UI leaves engine running without input") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.running);
    }

    // QA-006 teaching: Options updates draw through the current ImGui context rather than calling the separate GUI interface's render hook.
    TEST_CASE("batch7247 options UI does not delegate rendering through GUI interface") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(gui.render_calls == 0);
        CHECK(gui.platform_window_calls == 0);
    }

    // QA-006 teaching: Options UI does not register a file dialog; only the Back button is part of current behavior.
    TEST_CASE("batch7247 options UI does not display file dialogs") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(gui.display_dialog_calls == 0);
        CHECK(gui.create_dialog_calls == 0);
    }

    // QA-006 teaching: Programmatic activation of the Back button requests the Engine to switch to Launch.
    TEST_CASE("batch7247 back button click switches to launcher") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        REQUIRE(frame.activate_button("Options Menu", "Back to Launcher", [&] { state.update(0.0f); }));
        CHECK(engine.current_state == Salix::AppStateType::Launch);
    }

    // QA-006 teaching: Back button activation must cause one switch request on the handled release frame, not multiple per click.
    TEST_CASE("batch7247 back button click performs one switch during release frame") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        REQUIRE(frame.activate_button("Options Menu", "Back to Launcher", [&] { state.update(0.0f); }));
        CHECK(engine.switch_state_calls == 1);
    }

    // QA-006 teaching: Returning to Launcher is a state transition, not a quit command; Engine running remains true.
    TEST_CASE("batch7247 back button transition does not stop engine") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        REQUIRE(frame.activate_button("Options Menu", "Back to Launcher", [&] { state.update(0.0f); }));
        CHECK(engine.running);
    }

    // QA-006 teaching: The requested Launch state is separate from Engine mode until the Engine executes the transition.
    TEST_CASE("batch7247 back button transition preserves options mode until engine changes state") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        REQUIRE(frame.activate_button("Options Menu", "Back to Launcher", [&] { state.update(0.0f); }));
        CHECK(engine.current_mode == Salix::EngineMode::Options);
        CHECK(engine.current_state == Salix::AppStateType::Launch);
    }

    // QA-006 teaching: Ordinary idle frame after entry must preserve Options mode.
    TEST_CASE("batch7247 idle frame after entry keeps options mode") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.current_mode == Salix::EngineMode::Options);
    }

    // QA-006 teaching: Two consecutive idle GUI frames must not manufacture an unrequested switch.
    TEST_CASE("batch7247 two idle frames produce no transition") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.switch_state_calls == 0);
    }

    // QA-006 teaching: Options update currently does not implement a time-scale slider, so it cannot mutate Engine time scale.
    TEST_CASE("batch7247 options update does not mutate engine time scale") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        engine.set_time_scale(7.247f);
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(0.0f); });
        CHECK(engine.get_time_scale() == doctest::Approx(7.247f));
    }

    // QA-006 teaching: Options render remains no-op even when a mock renderer exists; it does not modify its state.
    TEST_CASE("batch7247 options render leaves mock renderer state untouched") {
        MockIRenderer renderer;
        Salix::OptionsMenuState state;
        state.render(&renderer);
        CHECK_FALSE(renderer.initialized);
        CHECK(renderer.clear_calls == 0);
        CHECK(renderer.draw_sprite_call_count == 0);
    }

    // QA-006 teaching: A complete entry/update/exit lifecycle remains safe with isolated mocks and no native renderer.
    TEST_CASE("batch7247 options lifecycle enter update exit remains safe") {
        Batch7247OptionsFrame frame;
        MockEngineInterface engine;
        MockIGui gui;
        Salix::OptionsMenuState state;
        state.on_enter(batch7247_options_context(engine, &gui));
        frame.run([&] { state.update(1.0f / 60.0f); });
        state.on_exit();
        CHECK(engine.current_mode == Salix::EngineMode::Options);
        CHECK(engine.switch_state_calls == 0);
    }
}
