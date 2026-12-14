#include <doctest.h>
#include <Salix/core/InitEnums.h>
#include <array>
#include <set>
#include <type_traits>

// Test contract: Startup enums encode separate renderer, timer, GUI and application-state decisions. These tests establish zero defaults, type isolation and stable numeric mappings; they do not initialize hardware backends.
TEST_SUITE("Salix::core::InitEnumsBatch1547") {
    // Why: RendererType::None is zero: aggregate/default startup state must not silently choose SDL or OpenGL before configuration.
    TEST_CASE("renderer type neutral value is zero for value initialized startup state") {
        CHECK(static_cast<int>(Salix::RendererType::None) == 0);
    }

    // Why: Construct a five-value renderer array and check a set of ordinals; duplicate IDs would select the wrong graphics backend.
    TEST_CASE("renderer type defines five unique startup backend selections") {
        const std::array<Salix::RendererType, 5> values{
            Salix::RendererType::None,
            Salix::RendererType::SDL,
            Salix::RendererType::OpenGL,
            Salix::RendererType::Vulkan,
            Salix::RendererType::DirectX
        };
        std::set<int> unique;
        for (auto value : values) unique.insert(static_cast<int>(value));
        CHECK(unique.size() == values.size());
    }

    // Why: TimerType's zero default is SDL while Chrono is a separate policy; a default context must never accidentally switch timers.
    TEST_CASE("timer type SDL remains zero default and Chrono remains distinct") {
        CHECK(static_cast<int>(Salix::TimerType::SDL) == 0);
        CHECK(Salix::TimerType::SDL != Salix::TimerType::Chrono);
    }

    // Why: GUI None is a neutral zero value, distinct from an explicit ImGui request at initialization.
    TEST_CASE("GUI type neutral startup mode is zero and ImGui is distinct") {
        CHECK(static_cast<int>(Salix::GuiType::None) == 0);
        CHECK(Salix::GuiType::None != Salix::GuiType::ImGui);
    }

    // Why: AppStateType None is a sentinel, preventing an uninitialized startup field from requesting Launch or Game.
    TEST_CASE("application state neutral value is zero for unselected state") {
        CHECK(static_cast<int>(Salix::AppStateType::None) == 0);
    }

    // Why: Five application destinations must remain distinct to avoid dispatching a state transition to the wrong target.
    TEST_CASE("application state defines five unique lifecycle destinations") {
        const std::array<Salix::AppStateType, 5> values{
            Salix::AppStateType::None,
            Salix::AppStateType::Launch,
            Salix::AppStateType::Editor,
            Salix::AppStateType::Game,
            Salix::AppStateType::Options
        };
        std::set<int> unique;
        for (auto value : values) unique.insert(static_cast<int>(value));
        CHECK(unique.size() == values.size());
    }

    // Why: Type traits forbid mixing renderer, timer, GUI and app-state enum domains without an explicit conversion.
    TEST_CASE("renderer timer GUI and app state remain distinct enum types") {
        CHECK_FALSE((std::is_same_v<Salix::RendererType, Salix::TimerType>));
        CHECK_FALSE((std::is_same_v<Salix::RendererType, Salix::GuiType>));
        CHECK_FALSE((std::is_same_v<Salix::GuiType, Salix::AppStateType>));
    }

    // Why: Renderer values compare within their own enum domain; a selected OpenGL value must not match SDL.
    TEST_CASE("renderer selections compare only inside renderer domain") {
        Salix::RendererType renderer = Salix::RendererType::OpenGL;
        CHECK(renderer == Salix::RendererType::OpenGL);
        CHECK(renderer != Salix::RendererType::SDL);
        renderer = Salix::RendererType::Vulkan;
        CHECK(renderer == Salix::RendererType::Vulkan);
    }

    // Why: App-state assignment can carry each transition target; storing an enum value does not itself switch the engine.
    TEST_CASE("application state assignment can represent every current transition target") {
        Salix::AppStateType state = Salix::AppStateType::Launch;
        CHECK(state == Salix::AppStateType::Launch);
        state = Salix::AppStateType::Editor;
        CHECK(state == Salix::AppStateType::Editor);
        state = Salix::AppStateType::Game;
        CHECK(state == Salix::AppStateType::Game);
        state = Salix::AppStateType::Options;
        CHECK(state == Salix::AppStateType::Options);
    }

    // Why: Integral underlying types allow explicit serialization while preserving compile-time separation of the four domains.
    TEST_CASE("all initialization enums use integral underlying representations") {
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::RendererType>>));
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::TimerType>>));
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::GuiType>>));
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::AppStateType>>));
    }
}


TEST_SUITE("Salix::core::InitEnumsBatch2047") {
    // Why: Value-initialization must produce RendererType::None, not a real backend; startup can choose deliberately later.
    TEST_CASE("value initialized renderer type selects None") { Salix::RendererType value{}; CHECK(value == Salix::RendererType::None); }
    // Why: Value-initialized TimerType selects SDL by definition, unlike other enums whose zero is None.
    TEST_CASE("value initialized timer type selects SDL") { Salix::TimerType value{}; CHECK(value == Salix::TimerType::SDL); }
    // Why: Value-initialization must keep GUI disabled until an explicit ImGui selection is made.
    TEST_CASE("value initialized GUI type selects None") { Salix::GuiType value{}; CHECK(value == Salix::GuiType::None); }
    // Why: Value-initialized AppStateType is None, so callers cannot accidentally enter a runtime state.
    TEST_CASE("value initialized application state selects None") { Salix::AppStateType value{}; CHECK(value == Salix::AppStateType::None); }
    // Why: Every renderer choice survives a cast to the underlying type and back, guarding numeric boundary conversions.
    TEST_CASE("renderer values survive conversion through their underlying type") {
        using U = std::underlying_type_t<Salix::RendererType>;
        const std::array<Salix::RendererType, 5> values{Salix::RendererType::None, Salix::RendererType::SDL, Salix::RendererType::OpenGL, Salix::RendererType::Vulkan, Salix::RendererType::DirectX};
        for (auto value : values) CHECK(static_cast<Salix::RendererType>(static_cast<U>(value)) == value);
    }
    // Why: Both SDL and Chrono timer choices round-trip through their numeric representation without ambiguity.
    TEST_CASE("timer values survive conversion through their underlying type") {
        using U = std::underlying_type_t<Salix::TimerType>; const std::array<Salix::TimerType, 2> values{Salix::TimerType::SDL, Salix::TimerType::Chrono};
        for (auto value : values) CHECK(static_cast<Salix::TimerType>(static_cast<U>(value)) == value);
    }
    // Why: GUI None and ImGui survive deliberate numeric storage and reconstruction.
    TEST_CASE("GUI values survive conversion through their underlying type") {
        using U = std::underlying_type_t<Salix::GuiType>; const std::array<Salix::GuiType, 2> values{Salix::GuiType::None, Salix::GuiType::ImGui};
        for (auto value : values) CHECK(static_cast<Salix::GuiType>(static_cast<U>(value)) == value);
    }
    // Why: Application states survive ordinal conversion independently of the renderer or timer that happens to be selected.
    TEST_CASE("application state values survive conversion through their underlying type") {
        using U = std::underlying_type_t<Salix::AppStateType>;
        const std::array<Salix::AppStateType, 5> values{Salix::AppStateType::None, Salix::AppStateType::Launch, Salix::AppStateType::Editor, Salix::AppStateType::Game, Salix::AppStateType::Options};
        for (auto value : values) CHECK(static_cast<Salix::AppStateType>(static_cast<U>(value)) == value);
    }
    // Why: Copying renderer and timer arrays preserves both sequences without coercing values between separate enum types.
    TEST_CASE("copying renderer and timer arrays preserves every selection") {
        const std::array<Salix::RendererType, 3> renderers{Salix::RendererType::SDL, Salix::RendererType::OpenGL, Salix::RendererType::DirectX};
        const auto renderer_copy = renderers; CHECK(renderer_copy == renderers);
        const std::array<Salix::TimerType, 2> timers{Salix::TimerType::SDL, Salix::TimerType::Chrono};
        const auto timer_copy = timers; CHECK(timer_copy == timers);
    }
    // Why: App-state assignment changes the destination variable but does not mutate the source or request engine work.
    TEST_CASE("assignment between application states changes only the assigned value") {
        Salix::AppStateType first = Salix::AppStateType::Editor; Salix::AppStateType second = Salix::AppStateType::Game;
        first = second; CHECK(first == Salix::AppStateType::Game); CHECK(second == Salix::AppStateType::Game);
    }
}

TEST_SUITE("Salix::core::InitEnumsBatch6347") {
    // Why: Renderer ordinals zero through four are an explicit compatibility contract, not an incidental ordering of names.
    TEST_CASE("batch6347 renderer underlying sequence remains zero through four") {
        CHECK(static_cast<int>(Salix::RendererType::None) == 0);
        CHECK(static_cast<int>(Salix::RendererType::SDL) == 1);
        CHECK(static_cast<int>(Salix::RendererType::OpenGL) == 2);
        CHECK(static_cast<int>(Salix::RendererType::Vulkan) == 3);
        CHECK(static_cast<int>(Salix::RendererType::DirectX) == 4);
    }

    // Why: SDL=0 and Chrono=1 preserve the default timer encoding expected by initialization contexts.
    TEST_CASE("batch6347 timer underlying sequence remains SDL zero Chrono one") {
        CHECK(static_cast<int>(Salix::TimerType::SDL) == 0);
        CHECK(static_cast<int>(Salix::TimerType::Chrono) == 1);
    }

    // Why: GUI None=0 and ImGui=1 retain a stable representation across configuration snapshots.
    TEST_CASE("batch6347 GUI underlying sequence remains None zero ImGui one") {
        CHECK(static_cast<int>(Salix::GuiType::None) == 0);
        CHECK(static_cast<int>(Salix::GuiType::ImGui) == 1);
    }

    // Why: Application state ordinals zero through four must keep their meanings for state-selection diagnostics.
    TEST_CASE("batch6347 application state sequence remains zero through four") {
        CHECK(static_cast<int>(Salix::AppStateType::None) == 0);
        CHECK(static_cast<int>(Salix::AppStateType::Launch) == 1);
        CHECK(static_cast<int>(Salix::AppStateType::Editor) == 2);
        CHECK(static_cast<int>(Salix::AppStateType::Game) == 3);
        CHECK(static_cast<int>(Salix::AppStateType::Options) == 4);
    }

    // Why: RendererType is a scoped enum; the compiler should reject unintended numeric substitutions.
    TEST_CASE("batch6347 renderer enum remains strongly typed") {
        CHECK((std::is_enum_v<Salix::RendererType>));
        CHECK_FALSE((std::is_convertible_v<Salix::RendererType, int>));
    }

    // Why: TimerType remains an enum rather than an untyped integer flag at the API boundary.
    TEST_CASE("batch6347 timer enum remains strongly typed") {
        CHECK((std::is_enum_v<Salix::TimerType>));
        CHECK_FALSE((std::is_convertible_v<Salix::TimerType, int>));
    }

    // Why: GuiType's scoped enum identity prevents accidental assignment from a renderer choice.
    TEST_CASE("batch6347 GUI enum remains strongly typed") {
        CHECK((std::is_enum_v<Salix::GuiType>));
        CHECK_FALSE((std::is_convertible_v<Salix::GuiType, int>));
    }

    // Why: AppStateType remains a separate enum to reject accidental cross-domain state selection.
    TEST_CASE("batch6347 application state enum remains strongly typed") {
        CHECK((std::is_enum_v<Salix::AppStateType>));
        CHECK_FALSE((std::is_convertible_v<Salix::AppStateType, int>));
    }

    // Why: A set containing all backend values tests uniqueness after numeric conversion, protecting backend dispatch tables.
    TEST_CASE("batch6347 renderer set preserves every current backend selection") {
        const std::set<Salix::RendererType> values{
            Salix::RendererType::None, Salix::RendererType::SDL, Salix::RendererType::OpenGL,
            Salix::RendererType::Vulkan, Salix::RendererType::DirectX
        };
        CHECK(values.size() == 5);
    }

    // Why: Copying the application-state array must preserve transition order so iteration-dependent fixtures remain deterministic.
    TEST_CASE("batch6347 app state array copy preserves transition ordering") {
        const std::array<Salix::AppStateType, 5> states{
            Salix::AppStateType::None, Salix::AppStateType::Launch, Salix::AppStateType::Editor,
            Salix::AppStateType::Game, Salix::AppStateType::Options
        };
        const auto copy = states;
        CHECK(copy == states);
    }
}
