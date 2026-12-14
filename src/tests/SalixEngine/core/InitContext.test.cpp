#include <doctest.h>
#include <Salix/core/InitContext.h>
#include <Tests/SalixEngine/mocking/core/MockEngineInterface.h>
#include <string>
#include <cmath>
#include <limits>
#include <utility>

// Test contract: InitContext is a borrowed-service transport for subsystem initialization, not an owning service container. The tests distinguish raw pointer identity, owned path-string copies, independent startup enum selections and diagnostic numeric values.
TEST_SUITE("Salix::core::InitContextBatch1247") {
    // Why: Brace initialization leaves renderer, GUI and engine mode neutral until a launcher chooses each service.
    TEST_CASE("value initialized context starts with neutral renderer GUI and engine modes") {
        Salix::InitContext context{};
        CHECK(context.renderer_type == Salix::RendererType::None);
        CHECK(context.gui_type == Salix::GuiType::None);
        CHECK(context.engine_mode == Salix::EngineMode::None);
    }

    // Why: TimerType uses SDL as its numeric zero default, unlike service selectors that use None.
    TEST_CASE("value initialized context uses SDL as TimerType zero value") {
        Salix::InitContext context{};
        CHECK(context.timer_type == Salix::TimerType::SDL);
    }

    // Why: All service pointers initialize null so an absent dependency can be rejected explicitly before dereference.
    TEST_CASE("value initialized context nulls all optional service pointers") {
        Salix::InitContext context{};
        CHECK(context.app_config == nullptr);
        CHECK(context.gui == nullptr);
        CHECK(context.timer == nullptr);
        CHECK(context.engine == nullptr);
        CHECK(context.asset_manager == nullptr);
        CHECK(context.input_manager == nullptr);
        CHECK(context.renderer == nullptr);
        CHECK(context.window == nullptr);
        CHECK(context.event_poller == nullptr);
        CHECK(context.event_manager == nullptr);
        CHECK(context.project_manager == nullptr);
        CHECK(context.theme_manager == nullptr);
        CHECK(context.font_manager == nullptr);
        CHECK(context.icon_manager == nullptr);
    }

    // Why: An empty DLL path and zero DPI scale identify unconfigured startup data without constructing engine services.
    TEST_CASE("value initialized context starts with empty project DLL path and zero DPI scale") {
        Salix::InitContext context{};
        CHECK(context.project_dll_path.empty());
        CHECK(context.dpi_scale == doctest::Approx(0.0f));
    }

    // Why: Populate renderer/GUI/timer/mode independently; modifying one choice must not unexpectedly rewrite another.
    TEST_CASE("context retains renderer GUI timer and engine mode selections independently") {
        Salix::InitContext context{};
        context.renderer_type = Salix::RendererType::OpenGL;
        context.gui_type = Salix::GuiType::ImGui;
        context.timer_type = Salix::TimerType::Chrono;
        context.engine_mode = Salix::EngineMode::Editor;
        CHECK(context.renderer_type == Salix::RendererType::OpenGL);
        CHECK(context.gui_type == Salix::GuiType::ImGui);
        CHECK(context.timer_type == Salix::TimerType::Chrono);
        CHECK(context.engine_mode == Salix::EngineMode::Editor);
    }

    // Why: The context borrows the EngineInterface address rather than constructing or owning the engine; pointer identity matters.
    TEST_CASE("context transports exact engine interface pointer without ownership") {
        Salix::InitContext context{};
        MockEngineInterface engine;
        context.engine = &engine;
        CHECK(context.engine == &engine);
        context.engine->set_mode(Salix::EngineMode::Debug);
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
    }

    // Why: Transport a DLL path containing spaces and nested directories as an owned std::string, preserving exact characters.
    TEST_CASE("context preserves project DLL path including nested directories") {
        Salix::InitContext context{};
        context.project_dll_path = "C:/Projects/My Game/bin/Game.dll";
        CHECK(context.project_dll_path == "C:/Projects/My Game/bin/Game.dll");
    }

    // Why: Fractional and large DPI scales survive assignment; this carrier does not clamp a user's display policy.
    TEST_CASE("context DPI scale accepts fractional and large logical scale values") {
        Salix::InitContext context{};
        context.dpi_scale = 1.25f;
        CHECK(context.dpi_scale == doctest::Approx(1.25f));
        context.dpi_scale = 3.0f;
        CHECK(context.dpi_scale == doctest::Approx(3.0f));
    }

    // Why: Copy construction copies scalar choices but leaves borrowed pointers pointing at the same external services.
    TEST_CASE("context copy construction preserves service identity and scalar state") {
        Salix::InitContext source{};
        MockEngineInterface engine;
        source.engine = &engine;
        source.renderer_type = Salix::RendererType::OpenGL;
        source.engine_mode = Salix::EngineMode::Game;
        source.project_dll_path = "Game.dll";
        source.dpi_scale = 2.0f;

        Salix::InitContext copy(source);
        CHECK(copy.engine == &engine);
        CHECK(copy.renderer_type == Salix::RendererType::OpenGL);
        CHECK(copy.engine_mode == Salix::EngineMode::Game);
        CHECK(copy.project_dll_path == "Game.dll");
        CHECK(copy.dpi_scale == doctest::Approx(2.0f));
    }

    // Why: Mutating a copied DLL path must not rewrite the source context while both still reference the same engine.
    TEST_CASE("context copies own independent project path storage while preserving nonowning pointers") {
        Salix::InitContext source{};
        MockEngineInterface engine;
        source.engine = &engine;
        source.project_dll_path = "Original.dll";

        Salix::InitContext copy = source;
        copy.project_dll_path = "Copy.dll";

        CHECK(source.engine == &engine);
        CHECK(copy.engine == &engine);
        CHECK(source.project_dll_path == "Original.dll");
        CHECK(copy.project_dll_path == "Copy.dll");
    }
}

TEST_SUITE("Salix::core::InitContextBatch1847") {
    // Why: std::string can hold an embedded NUL byte: transport length and bytes rather than assuming C-string termination.
    TEST_CASE("project DLL path preserves embedded NUL bytes as owned string data") {
        Salix::InitContext context{};
        context.project_dll_path = std::string("Game\0Debug.dll", 14);
        CHECK(context.project_dll_path.size() == 14);
        CHECK(context.project_dll_path[4] == '\0');
        CHECK(context.project_dll_path.substr(5) == "Debug.dll");
    }

    // Why: Negative DPI is preserved as diagnostic input; actual display validation belongs to consuming components.
    TEST_CASE("DPI scale preserves negative diagnostic values without normalization") {
        Salix::InitContext context{};
        context.dpi_scale = -2.5f;
        CHECK(context.dpi_scale == doctest::Approx(-2.5f));
    }

    // Why: Positive infinity survives a direct assignment, allowing downstream validation tests to detect invalid scales.
    TEST_CASE("DPI scale can transport positive infinity unchanged") {
        Salix::InitContext context{};
        context.dpi_scale = std::numeric_limits<float>::infinity();
        CHECK(std::isinf(context.dpi_scale));
        CHECK(context.dpi_scale > 0.0f);
    }

    // Why: Loop through every renderer enum to check that InitContext is a passive carrier and not an implicit backend factory.
    TEST_CASE("renderer selection roundtrips every declared renderer mode") {
        Salix::InitContext context{};
        const Salix::RendererType modes[] = {Salix::RendererType::None, Salix::RendererType::SDL,
            Salix::RendererType::OpenGL, Salix::RendererType::Vulkan, Salix::RendererType::DirectX};
        for (auto mode : modes) { context.renderer_type = mode; CHECK(context.renderer_type == mode); }
    }

    // Why: Switch GUI None to ImGui and back without altering renderer selection, which is controlled separately.
    TEST_CASE("GUI selection can move from none to ImGui and back independently") {
        Salix::InitContext context{};
        context.gui_type = Salix::GuiType::ImGui;
        CHECK(context.gui_type == Salix::GuiType::ImGui);
        CHECK(context.renderer_type == Salix::RendererType::None);
        context.gui_type = Salix::GuiType::None;
        CHECK(context.gui_type == Salix::GuiType::None);
    }

    // Why: Switch timer SDL/Chrono while retaining the existing engine mode; changing the clock does not change the app state.
    TEST_CASE("timer selection toggles between SDL and Chrono without touching engine mode") {
        Salix::InitContext context{};
        context.engine_mode = Salix::EngineMode::Debug;
        context.timer_type = Salix::TimerType::Chrono;
        CHECK(context.timer_type == Salix::TimerType::Chrono);
        context.timer_type = Salix::TimerType::SDL;
        CHECK(context.timer_type == Salix::TimerType::SDL);
        CHECK(context.engine_mode == Salix::EngineMode::Debug);
    }

    // Why: Store each EngineMode value as configuration data without invoking switch_state or firing lifecycle events.
    TEST_CASE("engine mode field transports every declared mode without hidden transitions") {
        Salix::InitContext context{};
        const Salix::EngineMode modes[] = {Salix::EngineMode::None, Salix::EngineMode::Launch,
            Salix::EngineMode::Editor, Salix::EngineMode::Game, Salix::EngineMode::Options, Salix::EngineMode::Debug};
        for (auto mode : modes) { context.engine_mode = mode; CHECK(context.engine_mode == mode); }
    }

    // Why: Copy assignment replaces all scalar state and owns an independent path value, while raw service pointers remain borrowed.
    TEST_CASE("copy assignment replaces scalar configuration and keeps independent path storage") {
        Salix::InitContext source{};
        source.renderer_type = Salix::RendererType::DirectX;
        source.gui_type = Salix::GuiType::ImGui;
        source.timer_type = Salix::TimerType::Chrono;
        source.engine_mode = Salix::EngineMode::Options;
        source.project_dll_path = "Configured.dll";
        source.dpi_scale = 1.75f;
        Salix::InitContext copy{};
        copy = source;
        copy.project_dll_path = "Copy.dll";
        CHECK(copy.renderer_type == Salix::RendererType::DirectX);
        CHECK(copy.gui_type == Salix::GuiType::ImGui);
        CHECK(copy.timer_type == Salix::TimerType::Chrono);
        CHECK(copy.engine_mode == Salix::EngineMode::Options);
        CHECK(source.project_dll_path == "Configured.dll");
        CHECK(copy.dpi_scale == doctest::Approx(1.75f));
    }

    // Why: Move construction transfers the configured path and preserves the nonowning EngineInterface pointer.
    TEST_CASE("move construction transfers configured value and nonowning engine pointer") {
        MockEngineInterface engine;
        Salix::InitContext source{};
        source.engine = &engine;
        source.project_dll_path = "Moved.dll";
        source.engine_mode = Salix::EngineMode::Game;
        source.dpi_scale = 2.25f;
        Salix::InitContext moved(std::move(source));
        CHECK(moved.engine == &engine);
        CHECK(moved.project_dll_path == "Moved.dll");
        CHECK(moved.engine_mode == Salix::EngineMode::Game);
        CHECK(moved.dpi_scale == doctest::Approx(2.25f));
    }

    // Why: Self assignment must not invalidate the path string or borrowed service addresses.
    TEST_CASE("self assignment preserves configured context state") {
        Salix::InitContext context{};
        MockEngineInterface engine;
        context.engine = &engine;
        context.renderer_type = Salix::RendererType::OpenGL;
        context.project_dll_path = "Self.dll";
        context.dpi_scale = 1.5f;
        context = context;
        CHECK(context.engine == &engine);
        CHECK(context.renderer_type == Salix::RendererType::OpenGL);
        CHECK(context.project_dll_path == "Self.dll");
        CHECK(context.dpi_scale == doctest::Approx(1.5f));
    }
}

TEST_SUITE("Salix::core::InitContextBatch6447") {
    // Why: Default-constructed contexts begin with an empty DLL path, avoiding accidental plugin loading.
    TEST_CASE("batch6447 value initialized context begins with empty project DLL path") {
        Salix::InitContext context{};
        CHECK(context.project_dll_path.empty());
    }

    // Why: Default DPI is zero, not an inferred monitor scale; consumers determine their own configured fallback.
    TEST_CASE("batch6447 value initialized context begins with zero DPI scale") {
        Salix::InitContext context{};
        CHECK(context.dpi_scale == doctest::Approx(0.0f));
    }

    // Why: Assign and retrieve the exact borrowed engine address; InitContext does not clone an EngineInterface.
    TEST_CASE("batch6447 engine pointer assignment roundtrips exact nonowning address") {
        Salix::InitContext context{};
        MockEngineInterface engine;
        context.engine = &engine;
        CHECK(context.engine == &engine);
    }

    // Why: A borrowed service pointer may be cleared to null explicitly when its lifecycle ends.
    TEST_CASE("batch6447 engine pointer may be assigned then cleared") {
        Salix::InitContext context{};
        MockEngineInterface engine;
        context.engine = &engine;
        REQUIRE(context.engine == &engine);
        context.engine = nullptr;
        CHECK(context.engine == nullptr);
    }

    // Why: Paths with spaces and punctuation are data, not command fragments to parse or normalize automatically.
    TEST_CASE("batch6447 project DLL path preserves spaces and punctuation") {
        Salix::InitContext context{};
        context.project_dll_path = "Build Output/Game #6447.dll";
        CHECK(context.project_dll_path == "Build Output/Game #6447.dll");
    }

    // Why: A negative diagnostic DPI remains unchanged even when GuiType is ImGui, so rejection can occur at the consumer boundary.
    TEST_CASE("batch6447 negative DPI scale is stored without changing GUI selection") {
        Salix::InitContext context{};
        context.gui_type = Salix::GuiType::ImGui;
        context.dpi_scale = -6.447f;
        CHECK(context.dpi_scale == doctest::Approx(-6.447f));
        CHECK(context.gui_type == Salix::GuiType::ImGui);
    }

    // Why: Renderer and engine mode are orthogonal: OpenGL selection does not silently request the Debug state.
    TEST_CASE("batch6447 renderer and engine modes remain independently assignable") {
        Salix::InitContext context{};
        context.renderer_type = Salix::RendererType::OpenGL;
        context.engine_mode = Salix::EngineMode::Debug;
        CHECK(context.renderer_type == Salix::RendererType::OpenGL);
        CHECK(context.engine_mode == Salix::EngineMode::Debug);
    }

    // Why: Timer and GUI choices are orthogonal; Chrono does not imply ImGui or vice versa.
    TEST_CASE("batch6447 timer and GUI types remain independently assignable") {
        Salix::InitContext context{};
        context.timer_type = Salix::TimerType::Chrono;
        context.gui_type = Salix::GuiType::None;
        CHECK(context.timer_type == Salix::TimerType::Chrono);
        CHECK(context.gui_type == Salix::GuiType::None);
    }

    // Why: Copy a populated context and inspect both enum state and engine pointer identity; this is a shallow pointer copy.
    TEST_CASE("batch6447 copy preserves configured value and engine pointer") {
        Salix::InitContext source{};
        MockEngineInterface engine;
        source.engine = &engine;
        source.engine_mode = Salix::EngineMode::Game;
        source.project_dll_path = "Copy6447.dll";
        source.dpi_scale = 1.75f;
        const Salix::InitContext copy = source;
        CHECK(copy.engine == &engine);
        CHECK(copy.engine_mode == Salix::EngineMode::Game);
        CHECK(copy.project_dll_path == "Copy6447.dll");
        CHECK(copy.dpi_scale == doctest::Approx(1.75f));
    }

    // Why: Change a copied DLL path and verify the source string is independent, avoiding shared mutable configuration storage.
    TEST_CASE("batch6447 copied string storage remains independent after mutation") {
        Salix::InitContext source{};
        source.project_dll_path = "Source6447.dll";
        Salix::InitContext copy = source;
        copy.project_dll_path = "Copy6447.dll";
        CHECK(source.project_dll_path == "Source6447.dll");
        CHECK(copy.project_dll_path == "Copy6447.dll");
    }
}
