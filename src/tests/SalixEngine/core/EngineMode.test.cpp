#include <doctest.h>
#include <Salix/core/EngineMode.h>
#include <array>
#include <set>
#include <type_traits>

// Test contract: This suite fixes the public EngineMode value contract used by engine-state selection. It tests the type and stored values without creating an Engine or performing state transitions.
TEST_SUITE("Salix::core::EngineModeBatch1647") {
    // Why: Value-initialization is the safe neutral state: code can default-construct an enum before choosing a subsystem, without accidentally entering Launch or Game.
    TEST_CASE("value initialized engine mode is None") {
        Salix::EngineMode mode{};
        CHECK(mode == Salix::EngineMode::None);
    }

    // Why: A std::set over every declared mode must retain six entries; aliased enum values could silently send requests to the wrong application mode.
    TEST_CASE("all current engine modes are distinct") {
        const std::array<Salix::EngineMode, 6> modes{
            Salix::EngineMode::None,
            Salix::EngineMode::Launch,
            Salix::EngineMode::Editor,
            Salix::EngineMode::Game,
            Salix::EngineMode::Options,
            Salix::EngineMode::Debug
        };
        std::set<Salix::EngineMode> unique(modes.begin(), modes.end());
        CHECK(unique.size() == modes.size());
    }

    // Why: Launch is an intentional UI state, not an alias for the Editor or Game state selected later by the engine.
    TEST_CASE("launch mode remains distinct from editor and game") {
        CHECK(Salix::EngineMode::Launch != Salix::EngineMode::Editor);
        CHECK(Salix::EngineMode::Launch != Salix::EngineMode::Game);
    }

    // Why: A variable may be reassigned from Editor to Game; the enum itself stores selection rather than enacting a transition.
    TEST_CASE("editor and game modes remain independently assignable") {
        Salix::EngineMode mode = Salix::EngineMode::Editor;
        CHECK(mode == Salix::EngineMode::Editor);
        mode = Salix::EngineMode::Game;
        CHECK(mode == Salix::EngineMode::Game);
    }

    // Why: Options and Debug remain different policy choices even when no Engine instance is present to consume them.
    TEST_CASE("options and debug modes remain independently assignable") {
        Salix::EngineMode mode = Salix::EngineMode::Options;
        CHECK(mode == Salix::EngineMode::Options);
        mode = Salix::EngineMode::Debug;
        CHECK(mode == Salix::EngineMode::Debug);
    }

    // Why: Strong enum typing prevents implicit integer conversion at call sites; callers must explicitly opt into numeric serialization.
    TEST_CASE("engine mode is strongly typed and not implicitly convertible to int") {
        CHECK_FALSE((std::is_convertible_v<Salix::EngineMode, int>));
        CHECK((std::is_enum_v<Salix::EngineMode>));
    }

    // Why: An integral underlying type supports explicit storage and round-trip checks without assuming a particular implementation-size.
    TEST_CASE("engine mode underlying representation is integral") {
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::EngineMode>>));
    }

    // Why: Copy construction duplicates the selected value without changing the source; useful when passing launch configuration snapshots.
    TEST_CASE("engine mode copy construction preserves exact selected mode") {
        const Salix::EngineMode source = Salix::EngineMode::Debug;
        const Salix::EngineMode copy = source;
        CHECK(copy == source);
    }

    // Why: Assignment replaces the destination's previous selection, ensuring reused configuration slots do not retain stale state.
    TEST_CASE("engine mode copy assignment replaces previous mode") {
        Salix::EngineMode destination = Salix::EngineMode::Launch;
        destination = Salix::EngineMode::Options;
        CHECK(destination == Salix::EngineMode::Options);
    }

    // Why: Ordered containers must distinguish stored modes: compare Game and Editor keys without relying on their display names.
    TEST_CASE("engine mode can be used as an ordered set key without aliasing values") {
        std::set<Salix::EngineMode> modes;
        modes.insert(Salix::EngineMode::Game);
        modes.insert(Salix::EngineMode::Game);
        modes.insert(Salix::EngineMode::Editor);
        CHECK(modes.size() == 2);
        CHECK(modes.count(Salix::EngineMode::Game) == 1);
        CHECK(modes.count(Salix::EngineMode::Editor) == 1);
    }
}

TEST_SUITE("Salix::core::EngineModeBatch6347") {
    // Why: None is explicitly encoded as zero, so zero-initialized mode fields do not unexpectedly request work.
    TEST_CASE("batch6347 None underlying value remains zero") {
        CHECK(static_cast<int>(Salix::EngineMode::None) == 0);
    }

    // Why: Launch retains numeric value one; preserve externally observed enum ordering and saved configuration assumptions.
    TEST_CASE("batch6347 Launch underlying value follows None") {
        CHECK(static_cast<int>(Salix::EngineMode::Launch) == 1);
    }

    // Why: Editor retains numeric value two; numeric state conversions must not reinterpret existing Editor selections.
    TEST_CASE("batch6347 Editor underlying value remains two") {
        CHECK(static_cast<int>(Salix::EngineMode::Editor) == 2);
    }

    // Why: Game retains numeric value three; Game dispatch cannot silently switch meaning after an enum reorder.
    TEST_CASE("batch6347 Game underlying value remains three") {
        CHECK(static_cast<int>(Salix::EngineMode::Game) == 3);
    }

    // Why: Options retains numeric value four; changing the ordinal would break any numeric config or debug traces.
    TEST_CASE("batch6347 Options underlying value remains four") {
        CHECK(static_cast<int>(Salix::EngineMode::Options) == 4);
    }

    // Why: Debug retains numeric value five; maintain exact persisted numeric identity for diagnostic workflows.
    TEST_CASE("batch6347 Debug underlying value remains five") {
        CHECK(static_cast<int>(Salix::EngineMode::Debug) == 5);
    }

    // Why: Looping the complete declared array checks contiguous zero-based encodings, not merely uniqueness of selected members.
    TEST_CASE("batch6347 declared modes remain a contiguous zero based sequence") {
        const std::array<Salix::EngineMode, 6> modes{
            Salix::EngineMode::None, Salix::EngineMode::Launch, Salix::EngineMode::Editor,
            Salix::EngineMode::Game, Salix::EngineMode::Options, Salix::EngineMode::Debug
        };
        for (std::size_t i = 0; i < modes.size(); ++i) {
            CHECK(static_cast<std::size_t>(modes[i]) == i);
        }
    }

    // Why: Putting all modes into std::set is an independent ordered-container check for numeric collisions.
    TEST_CASE("batch6347 ordered set stores all declared modes exactly once") {
        const std::set<Salix::EngineMode> modes{
            Salix::EngineMode::None, Salix::EngineMode::Launch, Salix::EngineMode::Editor,
            Salix::EngineMode::Game, Salix::EngineMode::Options, Salix::EngineMode::Debug
        };
        CHECK(modes.size() == 6);
    }

    // Why: Explicit cast to the underlying type and back must preserve each declared mode, including None and Debug.
    TEST_CASE("batch6347 roundtrip through underlying type preserves every mode") {
        using U = std::underlying_type_t<Salix::EngineMode>;
        const std::array<Salix::EngineMode, 6> modes{
            Salix::EngineMode::None, Salix::EngineMode::Launch, Salix::EngineMode::Editor,
            Salix::EngineMode::Game, Salix::EngineMode::Options, Salix::EngineMode::Debug
        };
        for (const auto mode : modes) {
            CHECK(static_cast<Salix::EngineMode>(static_cast<U>(mode)) == mode);
        }
    }

    // Why: Pass-by-value of the scoped enum leaves the caller's selection unchanged and returns exactly the provided value.
    TEST_CASE("batch6347 pass by value preserves selected mode independently") {
        const auto identity = [](Salix::EngineMode mode) { return mode; };
        CHECK(identity(Salix::EngineMode::Debug) == Salix::EngineMode::Debug);
        CHECK(identity(Salix::EngineMode::None) == Salix::EngineMode::None);
    }
}
