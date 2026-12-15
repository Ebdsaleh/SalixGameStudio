// QA-006: EditorDataMode is a strongly typed two-value switch (Live ECS versus authored YAML), not an editor state machine or test of YAML parsing.
// Enum identity/underlying representation matters at data-mode dispatch boundaries; tests of containers and copies deliberately do not activate editor systems.
#include <doctest.h>
#include <Salix/reflection/EditorDataMode.h>
#include <array>
#include <map>
#include <set>
#include <string>
#include <type_traits>

TEST_SUITE("Salix::reflection::EditorDataModeBatch1647") {
    // QA-006 teaching: Value initialization chooses Live, avoiding accidental YAML mode when callers declare a default.
    TEST_CASE("value initialized editor data mode selects Live") {
        Salix::EditorDataMode mode{};
        CHECK(mode == Salix::EditorDataMode::Live);
    }

    // QA-006 teaching: Live and Yaml are disjoint modes; treating both as interchangeable could direct edits to the wrong storage.
    TEST_CASE("live and YAML editor data modes remain distinct") {
        CHECK(Salix::EditorDataMode::Live != Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: The current enum defines two unique choices and should not silently alias their identities.
    TEST_CASE("editor data mode defines exactly two unique current modes") {
        const std::array<Salix::EditorDataMode, 2> modes{
            Salix::EditorDataMode::Live,
            Salix::EditorDataMode::Yaml
        };
        std::set<Salix::EditorDataMode> unique(modes.begin(), modes.end());
        CHECK(unique.size() == modes.size());
    }

    // QA-006 teaching: Scoped enum prevents implicit integer conversion, keeping editor data-source selection type safe.
    TEST_CASE("editor data mode is a strongly typed enum") {
        CHECK((std::is_enum_v<Salix::EditorDataMode>));
        CHECK_FALSE((std::is_convertible_v<Salix::EditorDataMode, int>));
    }

    // QA-006 teaching: Integral underlying representation supports deliberate explicit persistence conversions when validated.
    TEST_CASE("editor data mode uses an integral underlying representation") {
        CHECK((std::is_integral_v<std::underlying_type_t<Salix::EditorDataMode>>));
    }

    // QA-006 teaching: Copying a Live enum retains Live value without shared mutable state.
    TEST_CASE("editor data mode copy construction preserves Live") {
        const Salix::EditorDataMode source = Salix::EditorDataMode::Live;
        const Salix::EditorDataMode copy = source;
        CHECK(copy == Salix::EditorDataMode::Live);
    }

    // QA-006 teaching: Copying a Yaml enum similarly preserves the authored-data selection.
    TEST_CASE("editor data mode copy construction preserves YAML") {
        const Salix::EditorDataMode source = Salix::EditorDataMode::Yaml;
        const Salix::EditorDataMode copy = source;
        CHECK(copy == Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: Assignment can explicitly switch to YAML and back; no hidden transition callback is implied.
    TEST_CASE("editor data mode assignment switches between live and YAML") {
        Salix::EditorDataMode mode = Salix::EditorDataMode::Live;
        mode = Salix::EditorDataMode::Yaml;
        CHECK(mode == Salix::EditorDataMode::Yaml);
        mode = Salix::EditorDataMode::Live;
        CHECK(mode == Salix::EditorDataMode::Live);
    }

    // QA-006 teaching: An ordered map can key separate display descriptions by exact editor data mode.
    TEST_CASE("editor data mode can be used as an ordered configuration key") {
        std::map<Salix::EditorDataMode, std::string> labels;
        labels[Salix::EditorDataMode::Live] = "Live";
        labels[Salix::EditorDataMode::Yaml] = "Yaml";
        CHECK(labels.size() == 2);
        CHECK(labels.at(Salix::EditorDataMode::Live) == "Live");
        CHECK(labels.at(Salix::EditorDataMode::Yaml) == "Yaml");
    }

    // QA-006 teaching: Switch dispatch has a distinct branch for each declared mode, avoiding a default-only implementation.
    TEST_CASE("switching on editor data mode reaches one and only one current branch") {
        auto label_for = [](Salix::EditorDataMode mode) {
            switch (mode) {
                case Salix::EditorDataMode::Live: return std::string("live");
                case Salix::EditorDataMode::Yaml: return std::string("yaml");
            }
            return std::string("unknown");
        };
        CHECK(label_for(Salix::EditorDataMode::Live) == "live");
        CHECK(label_for(Salix::EditorDataMode::Yaml) == "yaml");
    }
}


TEST_SUITE("Salix::reflection::EditorDataModeBatch2047") {
    // QA-006 teaching: Explicit underlying-type conversion of Live must return the original value.
    TEST_CASE("Live survives conversion through the enum underlying type") {
        using U = std::underlying_type_t<Salix::EditorDataMode>; const auto mode = Salix::EditorDataMode::Live;
        CHECK(static_cast<Salix::EditorDataMode>(static_cast<U>(mode)) == mode);
    }
    // QA-006 teaching: Explicit underlying-type conversion of Yaml must return the original value.
    TEST_CASE("Yaml survives conversion through the enum underlying type") {
        using U = std::underlying_type_t<Salix::EditorDataMode>; const auto mode = Salix::EditorDataMode::Yaml;
        CHECK(static_cast<Salix::EditorDataMode>(static_cast<U>(mode)) == mode);
    }
    // QA-006 teaching: A value-initialized Live variable can later be assigned Yaml without changing its type.
    TEST_CASE("value initialized mode may be reassigned from Live to Yaml") {
        Salix::EditorDataMode mode{}; REQUIRE(mode == Salix::EditorDataMode::Live); mode = Salix::EditorDataMode::Yaml; CHECK(mode == Salix::EditorDataMode::Yaml);
    }
    // QA-006 teaching: Const copying must preserve the selected enum even if source cannot be mutated.
    TEST_CASE("const copy preserves selected mode") {
        const Salix::EditorDataMode source = Salix::EditorDataMode::Yaml; const Salix::EditorDataMode copy(source); CHECK(copy == Salix::EditorDataMode::Yaml);
    }
    // QA-006 teaching: Assigning from source replaces destination while leaving source unchanged.
    TEST_CASE("copy assignment replaces destination without modifying source") {
        Salix::EditorDataMode source = Salix::EditorDataMode::Yaml; Salix::EditorDataMode destination = Salix::EditorDataMode::Live;
        destination = source; CHECK(destination == Salix::EditorDataMode::Yaml); CHECK(source == Salix::EditorDataMode::Yaml);
    }
    // QA-006 teaching: Array copying preserves repeated Live/Yaml order instead of deduplicating entries.
    TEST_CASE("array storage preserves explicit Live Yaml Live ordering") {
        const std::array<Salix::EditorDataMode, 3> modes{Salix::EditorDataMode::Live, Salix::EditorDataMode::Yaml, Salix::EditorDataMode::Live};
        CHECK(modes[0] == Salix::EditorDataMode::Live); CHECK(modes[1] == Salix::EditorDataMode::Yaml); CHECK(modes[2] == Salix::EditorDataMode::Live);
    }
    // QA-006 teaching: An ordered set deduplicates equal mode values, not distinct Live versus YAML semantics.
    TEST_CASE("ordered set collapses duplicate modes by value") {
        std::set<Salix::EditorDataMode> modes; modes.insert(Salix::EditorDataMode::Live); modes.insert(Salix::EditorDataMode::Yaml); modes.insert(Salix::EditorDataMode::Live);
        CHECK(modes.size() == 2);
    }
    // QA-006 teaching: Changing the Live map entry must not rewrite the Yaml entry.
    TEST_CASE("map update for Live leaves Yaml entry untouched") {
        std::map<Salix::EditorDataMode, std::string> labels; labels[Salix::EditorDataMode::Live] = "old-live"; labels[Salix::EditorDataMode::Yaml] = "yaml";
        labels[Salix::EditorDataMode::Live] = "live"; CHECK(labels.at(Salix::EditorDataMode::Live) == "live"); CHECK(labels.at(Salix::EditorDataMode::Yaml) == "yaml");
    }
    // QA-006 teaching: The enum's two underlying values differ so serialization can distinguish them.
    TEST_CASE("underlying values for the two declared modes remain distinct") {
        using U = std::underlying_type_t<Salix::EditorDataMode>;
        CHECK(static_cast<U>(Salix::EditorDataMode::Live) != static_cast<U>(Salix::EditorDataMode::Yaml));
    }
    // QA-006 teaching: Passing and returning EditorDataMode by value preserves identity across function boundaries.
    TEST_CASE("identity function preserves editor data mode across pass and return") {
        const auto identity = [](Salix::EditorDataMode mode) { return mode; };
        CHECK(identity(Salix::EditorDataMode::Live) == Salix::EditorDataMode::Live); CHECK(identity(Salix::EditorDataMode::Yaml) == Salix::EditorDataMode::Yaml);
    }
}

TEST_SUITE("Salix::reflection::EditorDataModeBatch6347") {
    // QA-006 teaching: The currently declared Live underlying code is zero; this is a wire-level compatibility probe, not a policy default.
    TEST_CASE("batch6347 Live underlying value remains zero") {
        CHECK(static_cast<int>(Salix::EditorDataMode::Live) == 0);
    }

    // QA-006 teaching: Yaml's currently declared underlying code is one, separate from Live's code.
    TEST_CASE("batch6347 Yaml underlying value remains one") {
        CHECK(static_cast<int>(Salix::EditorDataMode::Yaml) == 1);
    }

    // QA-006 teaching: Declared modes are precisely two distinct ordered values in this enumeration.
    TEST_CASE("batch6347 modes remain exactly two distinct ordered values") {
        const std::array<Salix::EditorDataMode, 2> modes{
            Salix::EditorDataMode::Live, Salix::EditorDataMode::Yaml
        };
        std::set<Salix::EditorDataMode> unique(modes.begin(), modes.end());
        CHECK(unique.size() == 2);
        CHECK(static_cast<int>(modes[0]) < static_cast<int>(modes[1]));
    }

    // QA-006 teaching: Repeated Live assignment remains idempotent.
    TEST_CASE("batch6347 repeated Live assignment remains Live") {
        Salix::EditorDataMode mode = Salix::EditorDataMode::Live;
        mode = Salix::EditorDataMode::Live;
        CHECK(mode == Salix::EditorDataMode::Live);
    }

    // QA-006 teaching: Repeated Yaml assignment remains idempotent.
    TEST_CASE("batch6347 repeated Yaml assignment remains Yaml") {
        Salix::EditorDataMode mode = Salix::EditorDataMode::Yaml;
        mode = Salix::EditorDataMode::Yaml;
        CHECK(mode == Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: Alternating fixed-size arrays preserve values at every index, including repeated modes.
    TEST_CASE("batch6347 alternating array preserves explicit ordering") {
        const std::array<Salix::EditorDataMode, 4> modes{
            Salix::EditorDataMode::Live, Salix::EditorDataMode::Yaml,
            Salix::EditorDataMode::Live, Salix::EditorDataMode::Yaml
        };
        CHECK(modes[0] == modes[2]);
        CHECK(modes[1] == modes[3]);
        CHECK(modes[0] != modes[1]);
    }

    // QA-006 teaching: Set insertion collapses repeated occurrences but retains both distinct modes.
    TEST_CASE("batch6347 set insertion collapses repeated Live and Yaml values") {
        std::set<Salix::EditorDataMode> modes;
        modes.insert(Salix::EditorDataMode::Live);
        modes.insert(Salix::EditorDataMode::Yaml);
        modes.insert(Salix::EditorDataMode::Yaml);
        modes.insert(Salix::EditorDataMode::Live);
        CHECK(modes.size() == 2);
    }

    // QA-006 teaching: Replacing a Yaml mapping leaves Live's key/value association intact.
    TEST_CASE("batch6347 map replacement for Yaml leaves Live mapping untouched") {
        std::map<Salix::EditorDataMode, std::string> labels;
        labels[Salix::EditorDataMode::Live] = "live";
        labels[Salix::EditorDataMode::Yaml] = "old";
        labels[Salix::EditorDataMode::Yaml] = "yaml";
        CHECK(labels.at(Salix::EditorDataMode::Live) == "live");
        CHECK(labels.at(Salix::EditorDataMode::Yaml) == "yaml");
    }

    // QA-006 teaching: Roundtrip through integral underlying type retains both declared values exactly.
    TEST_CASE("batch6347 roundtrip through underlying type preserves both modes") {
        using U = std::underlying_type_t<Salix::EditorDataMode>;
        CHECK(static_cast<Salix::EditorDataMode>(
            static_cast<U>(Salix::EditorDataMode::Live)) == Salix::EditorDataMode::Live);
        CHECK(static_cast<Salix::EditorDataMode>(
            static_cast<U>(Salix::EditorDataMode::Yaml)) == Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: Switch dispatch distinguishes Live and Yaml without accidentally executing both branches.
    TEST_CASE("batch6347 switch dispatch distinguishes both declared modes") {
        const auto label = [](Salix::EditorDataMode mode) {
            switch (mode) {
                case Salix::EditorDataMode::Live: return std::string("live6347");
                case Salix::EditorDataMode::Yaml: return std::string("yaml6347");
            }
            return std::string("unknown6347");
        };
        CHECK(label(Salix::EditorDataMode::Live) == "live6347");
        CHECK(label(Salix::EditorDataMode::Yaml) == "yaml6347");
    }
}

TEST_SUITE("Salix::reflection::EditorDataModeBatch6847") {
    // QA-006 teaching: Default value and explicitly selected Live compare equal.
    TEST_CASE("batch6847 value initialization remains equivalent to explicit Live") {
        const Salix::EditorDataMode initialized{};
        const Salix::EditorDataMode explicit_live = Salix::EditorDataMode::Live;
        CHECK(initialized == explicit_live);
    }

    // QA-006 teaching: The currently encoded Live value precedes Yaml in ordered comparisons and map iteration.
    TEST_CASE("batch6847 Live remains ordered before Yaml by underlying value") {
        using U = std::underlying_type_t<Salix::EditorDataMode>;
        CHECK(static_cast<U>(Salix::EditorDataMode::Live) <
              static_cast<U>(Salix::EditorDataMode::Yaml));
    }

    // QA-006 teaching: Converting integral zero to enum yields the declared Live choice in this version.
    TEST_CASE("batch6847 converting zero underlying value produces Live") {
        using U = std::underlying_type_t<Salix::EditorDataMode>;
        CHECK(static_cast<Salix::EditorDataMode>(static_cast<U>(0)) ==
              Salix::EditorDataMode::Live);
    }

    // QA-006 teaching: Converting integral one yields the declared Yaml choice in this version.
    TEST_CASE("batch6847 converting one underlying value produces Yaml") {
        using U = std::underlying_type_t<Salix::EditorDataMode>;
        CHECK(static_cast<Salix::EditorDataMode>(static_cast<U>(1)) ==
              Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: Repeated mode assignments leave the last explicitly selected value, not the first.
    TEST_CASE("batch6847 repeated alternating assignments end in final explicit mode") {
        Salix::EditorDataMode mode = Salix::EditorDataMode::Live;
        mode = Salix::EditorDataMode::Yaml;
        mode = Salix::EditorDataMode::Live;
        mode = Salix::EditorDataMode::Yaml;
        CHECK(mode == Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: A copied Live value does not change if its source is later switched to Yaml.
    TEST_CASE("batch6847 copied Live remains independent after source mutation") {
        Salix::EditorDataMode source = Salix::EditorDataMode::Live;
        const Salix::EditorDataMode copy = source;
        source = Salix::EditorDataMode::Yaml;
        CHECK(copy == Salix::EditorDataMode::Live);
        CHECK(source == Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: A copied Yaml value does not change if its source later becomes Live.
    TEST_CASE("batch6847 copied Yaml remains independent after source mutation") {
        Salix::EditorDataMode source = Salix::EditorDataMode::Yaml;
        const Salix::EditorDataMode copy = source;
        source = Salix::EditorDataMode::Live;
        CHECK(copy == Salix::EditorDataMode::Yaml);
        CHECK(source == Salix::EditorDataMode::Live);
    }

    // QA-006 teaching: Ordered map iteration sorts Live then Yaml by underlying identity, not insertion order.
    TEST_CASE("batch6847 ordered map iteration follows Live then Yaml") {
        std::map<Salix::EditorDataMode, std::string> labels{
            {Salix::EditorDataMode::Yaml, "yaml"},
            {Salix::EditorDataMode::Live, "live"}
        };
        auto it = labels.begin();
        REQUIRE(it != labels.end());
        CHECK(it->first == Salix::EditorDataMode::Live);
        ++it;
        REQUIRE(it != labels.end());
        CHECK(it->first == Salix::EditorDataMode::Yaml);
    }

    // QA-006 teaching: Set membership can query each declared mode independently.
    TEST_CASE("batch6847 set lookup distinguishes both declared values") {
        const std::set<Salix::EditorDataMode> modes{
            Salix::EditorDataMode::Live, Salix::EditorDataMode::Yaml
        };
        CHECK(modes.count(Salix::EditorDataMode::Live) == 1);
        CHECK(modes.count(Salix::EditorDataMode::Yaml) == 1);
    }

    // QA-006 teaching: Pass-by-value mutation of an enum parameter cannot change the caller's variable.
    TEST_CASE("batch6847 pass by value never mutates caller mode") {
        Salix::EditorDataMode mode = Salix::EditorDataMode::Live;
        const auto mutate_copy = [](Salix::EditorDataMode value) {
            value = Salix::EditorDataMode::Yaml;
            return value;
        };
        CHECK(mutate_copy(mode) == Salix::EditorDataMode::Yaml);
        CHECK(mode == Salix::EditorDataMode::Live);
    }
}
