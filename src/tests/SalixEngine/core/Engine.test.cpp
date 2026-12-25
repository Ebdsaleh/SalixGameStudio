// QA-006 suite contract: Engine owns runtime services, configuration and current state; public context pointers borrow those objects. Native initialization and injected failure paths have distinct prerequisites. A session shutdown lease defers a stop; a pending authorized Launcher return is committed after presentation only if lease, running Editor state, no active project and drained events remain valid. Metadata setters and legacy no-op stack functions do not create runtime services. DLL loading probes are not gameplay scripting acceptance.
#include <Salix/rendering/IRenderer3D.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Salix/rendering/IRenderTargetProvider.h>
#include <doctest.h>
#include <Salix/core/ApplicationConfig.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <SDL.h>
#include <filesystem>
#include <cstdlib>
#include <string>
#include <Salix/core/InitContext.h>
#include <Salix/core/Engine.h>
#include <Salix/core/EngineMode.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <chrono>
#include <Salix/events/EventManager.h>
#include <Salix/events/sdl/SDLEvent.h>
#include <Salix/gui/IThemeManager.h>
#include <Salix/gui/IFontManager.h>
#include <memory>

TEST_SUITE("Salix::core::EngineBatch1647") {
    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("fresh engine begins stopped") {
        Salix::Engine engine;
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::None.
    TEST_CASE("fresh engine begins in neutral engine mode") {
        Salix::Engine engine;
        CHECK(engine.get_mode() == Salix::EngineMode::None);
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_time_scale() == doctest::Approx(1.0f).
    TEST_CASE("fresh engine begins with unit time scale") {
        Salix::Engine engine;
        CHECK(engine.get_time_scale() == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("preinitialized engine exposes null owned subsystem pointers") {
        Salix::Engine engine;
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine.is_running(false).
    TEST_CASE("engine running setter toggles stopped and running states explicitly") {
        Salix::Engine engine;
        CHECK(engine.is_running(true));
        CHECK(engine.is_running());
        CHECK_FALSE(engine.is_running(false));
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == mode.
    TEST_CASE("engine mode setter roundtrips launch editor game options and debug") {
        Salix::Engine engine;
        const Salix::EngineMode modes[] = {
            Salix::EngineMode::Launch,
            Salix::EngineMode::Editor,
            Salix::EngineMode::Game,
            Salix::EngineMode::Options,
            Salix::EngineMode::Debug
        };
        for (auto mode : modes) {
            engine.set_mode(mode);
            CHECK(engine.get_mode() == mode);
        }
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_time_scale() == doctest::Approx(0.25f).
    TEST_CASE("engine time scale preserves fractional zero and negative assignments") {
        Salix::Engine engine;
        engine.set_time_scale(0.25f);
        CHECK(engine.get_time_scale() == doctest::Approx(0.25f));
        engine.set_time_scale(0.0f);
        CHECK(engine.get_time_scale() == doctest::Approx(0.0f));
        engine.set_time_scale(-2.0f);
        CHECK(engine.get_time_scale() == doctest::Approx(-2.0f));
    }

    // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("engine no-op state stack methods preserve preinitialization state") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Debug);
        engine.set_time_scale(0.5f);
        engine.push_state(nullptr);
        engine.pop_state();
        engine.change_state(nullptr);
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
        CHECK(engine.get_time_scale() == doctest::Approx(0.5f));
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK_FALSE): second.is_running().
    TEST_CASE("separate engine instances keep independent running mode and time scale state") {
        Salix::Engine first;
        Salix::Engine second;
        first.is_running(true);
        first.set_mode(Salix::EngineMode::Game);
        first.set_time_scale(2.0f);
        CHECK(first.is_running());
        CHECK(first.get_mode() == Salix::EngineMode::Game);
        CHECK(first.get_time_scale() == doctest::Approx(2.0f));
        CHECK_FALSE(second.is_running());
        CHECK(second.get_mode() == Salix::EngineMode::None);
        CHECK(second.get_time_scale() == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK_FALSE): engine->is_running().
    TEST_CASE("engine supports polymorphic ownership through EngineInterface") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        REQUIRE(engine != nullptr);
        CHECK_FALSE(engine->is_running());
        engine->set_mode(Salix::EngineMode::Editor);
        engine->set_time_scale(1.5f);
        CHECK(engine->get_mode() == Salix::EngineMode::Editor);
        CHECK(engine->get_time_scale() == doctest::Approx(1.5f));
    }
}

#include <limits>
#include <cmath>

TEST_SUITE("Salix::core::EngineBatch2447") {
    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK): engine.is_running(true).
    TEST_CASE("batch2447 running true setter is idempotent") {
        Salix::Engine engine;
        CHECK(engine.is_running(true));
        CHECK(engine.is_running(true));
        CHECK(engine.is_running());
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine.is_running(false).
    TEST_CASE("batch2447 running false setter is idempotent") {
        Salix::Engine engine;
        CHECK_FALSE(engine.is_running(false));
        CHECK_FALSE(engine.is_running(false));
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::None.
    TEST_CASE("batch2447 mode can return to neutral after several transitions") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_mode(Salix::EngineMode::Editor);
        engine.set_mode(Salix::EngineMode::None);
        CHECK(engine.get_mode() == Salix::EngineMode::None);
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch2447 mode changes never alter running state") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Launch);
        engine.set_mode(Salix::EngineMode::Debug);
        CHECK(engine.is_running());
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_time_scale() == doctest::Approx(3.25f).
    TEST_CASE("batch2447 mode changes never alter time scale") {
        Salix::Engine engine;
        engine.set_time_scale(3.25f);
        engine.set_mode(Salix::EngineMode::Options);
        engine.set_mode(Salix::EngineMode::Game);
        CHECK(engine.get_time_scale() == doctest::Approx(3.25f));
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Editor.
    TEST_CASE("batch2447 time scale changes never alter selected mode") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Editor);
        engine.set_time_scale(0.0f);
        engine.set_time_scale(-9.5f);
        CHECK(engine.get_mode() == Salix::EngineMode::Editor);
    }

    // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch2447 no-op state stack operations preserve all uninitialized subsystem pointers") {
        Salix::Engine engine;
        engine.push_state(nullptr);
        engine.pop_state();
        engine.change_state(nullptr);
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine->is_running(false).
    TEST_CASE("batch2447 EngineInterface dispatch toggles running state through virtual API") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        CHECK(engine->is_running(true));
        CHECK(engine->is_running());
        CHECK_FALSE(engine->is_running(false));
        CHECK_FALSE(engine->is_running());
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): std::isinf(engine.get_time_scale()).
    TEST_CASE("batch2447 time scale preserves positive infinity exactly") {
        Salix::Engine engine;
        engine.set_time_scale(std::numeric_limits<float>::infinity());
        CHECK(std::isinf(engine.get_time_scale()));
        CHECK(engine.get_time_scale() > 0.0f);
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): std::isnan(engine.get_time_scale()).
    TEST_CASE("batch2447 time scale preserves NaN diagnostic values") {
        Salix::Engine engine;
        engine.set_time_scale(std::numeric_limits<float>::quiet_NaN());
        CHECK(std::isnan(engine.get_time_scale()));
    }
}

TEST_SUITE("Salix::core::EngineBatch2847") {
    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch2847 running state survives mode and time-scale changes") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_time_scale(2.5f);
        CHECK(engine.is_running());
    }
    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_mode()==Salix::EngineMode::Editor.
    TEST_CASE("batch2847 stopping engine preserves mode and time scale") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Editor);
        engine.set_time_scale(0.75f);
        engine.is_running(false);
        CHECK(engine.get_mode()==Salix::EngineMode::Editor);
        CHECK(engine.get_time_scale()==doctest::Approx(0.75f));
    }
    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode()==Salix::EngineMode::None.
    TEST_CASE("batch2847 repeated neutral mode assignment is idempotent") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::None);
        engine.set_mode(Salix::EngineMode::None);
        CHECK(engine.get_mode()==Salix::EngineMode::None);
    }
    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): std::isinf(engine.get_time_scale()).
    TEST_CASE("batch2847 time scale accepts negative infinity without touching mode") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Debug);
        engine.set_time_scale(-std::numeric_limits<float>::infinity());
        CHECK(std::isinf(engine.get_time_scale()));
        CHECK(engine.get_time_scale()<0.0f);
        CHECK(engine.get_mode()==Salix::EngineMode::Debug);
    }
    // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
    // Observable (CHECK): engine.get_renderer()==nullptr.
    TEST_CASE("batch2847 subsystem getters remain null after state-stack no-op calls") {
        Salix::Engine engine;
        engine.push_state(nullptr);
        engine.change_state(nullptr);
        engine.pop_state();
        CHECK(engine.get_renderer()==nullptr);
        CHECK(engine.get_asset_manager()==nullptr);
        CHECK(engine.get_input_manager()==nullptr);
        CHECK(engine.get_event_manager()==nullptr);
    }
    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): second.is_running().
    TEST_CASE("batch2847 two engines can hold opposite running states independently") {
        Salix::Engine first,second;
        first.is_running(true);
        second.is_running(false);
        CHECK(first.is_running());
        CHECK_FALSE(second.is_running());
    }
    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): first.get_mode()==Salix::EngineMode::Launch.
    TEST_CASE("batch2847 two engines can hold different modes independently") {
        Salix::Engine first,second;
        first.set_mode(Salix::EngineMode::Launch);
        second.set_mode(Salix::EngineMode::Options);
        CHECK(first.get_mode()==Salix::EngineMode::Launch);
        CHECK(second.get_mode()==Salix::EngineMode::Options);
    }
    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): first.get_time_scale()==doctest::Approx(0.25f).
    TEST_CASE("batch2847 two engines can hold different time scales independently") {
        Salix::Engine first,second;
        first.set_time_scale(0.25f);
        second.set_time_scale(4.0f);
        CHECK(first.get_time_scale()==doctest::Approx(0.25f));
        CHECK(second.get_time_scale()==doctest::Approx(4.0f));
    }
    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine->get_mode()==Salix::EngineMode::Debug.
    TEST_CASE("batch2847 EngineInterface dispatch preserves selected debug mode") {
        std::unique_ptr<Salix::EngineInterface> engine=std::make_unique<Salix::Engine>();
        engine->set_mode(Salix::EngineMode::Debug);
        CHECK(engine->get_mode()==Salix::EngineMode::Debug);
    }
    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine->get_time_scale()==doctest::Approx(-3.0f).
    TEST_CASE("batch2847 EngineInterface dispatch preserves negative time scale") {
        std::unique_ptr<Salix::EngineInterface> engine=std::make_unique<Salix::Engine>();
        engine->set_time_scale(-3.0f);
        CHECK(engine->get_time_scale()==doctest::Approx(-3.0f));
    }
}

TEST_SUITE("Salix::core::EngineBatch3247") {
 // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
 // Observable (CHECK_FALSE): e.is_running().
 TEST_CASE("batch3247 fresh engine combines stopped neutral unit-scale defaults") { Salix::Engine e; CHECK_FALSE(e.is_running()); CHECK(e.get_mode()==Salix::EngineMode::None); CHECK(e.get_time_scale()==doctest::Approx(1.f)); }
 // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
 // Observable (CHECK): e.is_running(true).
 TEST_CASE("batch3247 starting engine never changes mode or time scale") { Salix::Engine e; e.set_mode(Salix::EngineMode::Debug); e.set_time_scale(2.25f); CHECK(e.is_running(true)); CHECK(e.get_mode()==Salix::EngineMode::Debug); CHECK(e.get_time_scale()==doctest::Approx(2.25f)); }
 // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
 // Observable (CHECK_FALSE): e.is_running(false).
 TEST_CASE("batch3247 stopping engine never changes mode or time scale") { Salix::Engine e; e.is_running(true); e.set_mode(Salix::EngineMode::Game); e.set_time_scale(0.5f); CHECK_FALSE(e.is_running(false)); CHECK(e.get_mode()==Salix::EngineMode::Game); CHECK(e.get_time_scale()==doctest::Approx(0.5f)); }
 // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
 // Observable (CHECK): e.is_running().
 TEST_CASE("batch3247 full mode traversal leaves running state untouched") { Salix::Engine e; e.is_running(true); for(auto m:{Salix::EngineMode::Launch,Salix::EngineMode::Editor,Salix::EngineMode::Game,Salix::EngineMode::Options,Salix::EngineMode::Debug,Salix::EngineMode::None}) e.set_mode(m); CHECK(e.is_running()); CHECK(e.get_mode()==Salix::EngineMode::None); }
 // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
 // Observable (CHECK): e.get_time_scale()==0.0f.
 TEST_CASE("batch3247 negative zero time scale preserves sign bit") { Salix::Engine e; e.set_time_scale(-0.0f); CHECK(e.get_time_scale()==0.0f); CHECK(std::signbit(e.get_time_scale())); }
 // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
 // Observable (CHECK): e.get_time_scale()==(std::numeric_limits<float>::max)().
 TEST_CASE("batch3247 maximum finite time scale is stored verbatim") { Salix::Engine e; e.set_time_scale((std::numeric_limits<float>::max)()); CHECK(e.get_time_scale()==(std::numeric_limits<float>::max)()); }
 // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
 // Observable (CHECK): e.get_time_scale()==(std::numeric_limits<float>::lowest)().
 TEST_CASE("batch3247 lowest finite time scale is stored verbatim") { Salix::Engine e; e.set_time_scale((std::numeric_limits<float>::lowest)()); CHECK(e.get_time_scale()==(std::numeric_limits<float>::lowest)()); }
 // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
 // Observable (CHECK): e.is_running().
 TEST_CASE("batch3247 no-op state stack calls preserve a running configured engine") { Salix::Engine e; e.is_running(true); e.set_mode(Salix::EngineMode::Editor); e.set_time_scale(3.f); e.push_state(nullptr); e.change_state(nullptr); e.pop_state(); CHECK(e.is_running()); CHECK(e.get_mode()==Salix::EngineMode::Editor); CHECK(e.get_time_scale()==doctest::Approx(3.f)); }
 // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
 // Observable (CHECK): e->is_running(true).
 TEST_CASE("batch3247 EngineInterface can configure running mode and scale together") { std::unique_ptr<Salix::EngineInterface> e=std::make_unique<Salix::Engine>(); CHECK(e->is_running(true)); e->set_mode(Salix::EngineMode::Options); e->set_time_scale(-1.25f); CHECK(e->is_running()); CHECK(e->get_mode()==Salix::EngineMode::Options); CHECK(e->get_time_scale()==doctest::Approx(-1.25f)); }
 // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
 // Observable (CHECK_FALSE): b.is_running().
 TEST_CASE("batch3247 mutating one engine never changes a fresh peer") { Salix::Engine a,b; a.is_running(true); a.set_mode(Salix::EngineMode::Debug); a.set_time_scale(99.f); CHECK_FALSE(b.is_running()); CHECK(b.get_mode()==Salix::EngineMode::None); CHECK(b.get_time_scale()==doctest::Approx(1.f)); }
}

TEST_SUITE("Salix::core::EngineBatch4047") {
    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch4047 fresh engine combines null subsystems with scalar defaults") {
        Salix::Engine engine;
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK_FALSE(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::None);
        CHECK(engine.get_time_scale() == doctest::Approx(1.0f));
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK): engine.is_running(true) == engine.is_running().
    TEST_CASE("batch4047 running setter return value always matches stored state") {
        Salix::Engine engine;
        CHECK(engine.is_running(true) == engine.is_running());
        CHECK(engine.is_running(false) == engine.is_running());
        CHECK(engine.is_running(true) == engine.is_running());
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine.is_running(false).
    TEST_CASE("batch4047 repeated identical running assignments are idempotent") {
        Salix::Engine engine;
        CHECK(engine.is_running(true));
        CHECK(engine.is_running(true));
        CHECK(engine.is_running());
        CHECK_FALSE(engine.is_running(false));
        CHECK_FALSE(engine.is_running(false));
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Debug.
    TEST_CASE("batch4047 mode overwrite retains only final requested mode") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Launch);
        engine.set_mode(Salix::EngineMode::Editor);
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_mode(Salix::EngineMode::Options);
        engine.set_mode(Salix::EngineMode::Debug);
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_time_scale() == doctest::Approx(-4.5f).
    TEST_CASE("batch4047 time scale overwrite retains exact final finite value") {
        Salix::Engine engine;
        engine.set_time_scale(0.25f);
        engine.set_time_scale(8.0f);
        engine.set_time_scale(-4.5f);
        CHECK(engine.get_time_scale() == doctest::Approx(-4.5f));
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Options.
    TEST_CASE("batch4047 changing running state never rewrites configured mode or scale") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Options);
        engine.set_time_scale(3.75f);
        engine.is_running(true);
        engine.is_running(false);
        CHECK(engine.get_mode() == Salix::EngineMode::Options);
        CHECK(engine.get_time_scale() == doctest::Approx(3.75f));
    }

    // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch4047 null state stack calls preserve complete configured scalar state") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_time_scale(0.125f);
        engine.push_state(nullptr);
        engine.change_state(nullptr);
        engine.pop_state();
        CHECK(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::Game);
        CHECK(engine.get_time_scale() == doctest::Approx(0.125f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK_FALSE): second.is_running().
    TEST_CASE("batch4047 separate engines remain independent after alternating mutations") {
        Salix::Engine first, second;
        first.is_running(true);
        second.set_mode(Salix::EngineMode::Debug);
        first.set_time_scale(2.0f);
        second.set_time_scale(-2.0f);
        CHECK(first.is_running());
        CHECK_FALSE(second.is_running());
        CHECK(first.get_mode() == Salix::EngineMode::None);
        CHECK(second.get_mode() == Salix::EngineMode::Debug);
        CHECK(first.get_time_scale() == doctest::Approx(2.0f));
        CHECK(second.get_time_scale() == doctest::Approx(-2.0f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine->is_running(true).
    TEST_CASE("batch4047 EngineInterface virtual API preserves combined configuration") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        CHECK(engine->is_running(true));
        engine->set_mode(Salix::EngineMode::Editor);
        engine->set_time_scale(1.5f);
        CHECK(engine->is_running());
        CHECK(engine->get_mode() == Salix::EngineMode::Editor);
        CHECK(engine->get_time_scale() == doctest::Approx(1.5f));
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine == nullptr.
    TEST_CASE("batch4047 explicit destruction through EngineInterface remains safe before initialization") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        engine->set_mode(Salix::EngineMode::Launch);
        engine->set_time_scale(0.5f);
        CHECK_NOTHROW(engine.reset());
        CHECK(engine == nullptr);
    }
}

TEST_SUITE("Salix::core::EngineBatch4847") {
    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch4847 invalid engine mode value roundtrips without altering scalar defaults") {
        Salix::Engine engine;
        const auto invalid = static_cast<Salix::EngineMode>(4847);
        engine.set_mode(invalid);
        CHECK(engine.get_mode() == invalid);
        CHECK_FALSE(engine.is_running());
        CHECK(engine.get_time_scale() == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch4847 smallest positive finite time scale is preserved verbatim") {
        Salix::Engine engine;
        const float value = (std::numeric_limits<float>::denorm_min)();
        engine.set_time_scale(value);
        CHECK(engine.get_time_scale() == value);
        CHECK(engine.get_mode() == Salix::EngineMode::None);
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_time_scale() == value.
    TEST_CASE("batch4847 smallest negative finite time scale is preserved verbatim") {
        Salix::Engine engine;
        const float value = -(std::numeric_limits<float>::denorm_min)();
        engine.set_time_scale(value);
        CHECK(engine.get_time_scale() == value);
        CHECK(std::signbit(engine.get_time_scale()));
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch4847 running toggles leave all preinitialization subsystem getters null") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.is_running(false);
        engine.is_running(true);
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch4847 null state stack operations preserve invalid mode and diagnostic scale") {
        Salix::Engine engine;
        const auto invalid = static_cast<Salix::EngineMode>(-4847);
        engine.set_mode(invalid);
        engine.set_time_scale(-48.47f);
        engine.push_state(nullptr);
        engine.change_state(nullptr);
        engine.pop_state();
        CHECK(engine.get_mode() == invalid);
        CHECK(engine.get_time_scale() == doctest::Approx(-48.47f));
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch4847 alternating mode and time scale writes retain latest value in each channel") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Launch);
        engine.set_time_scale(4.0f);
        engine.set_mode(Salix::EngineMode::Debug);
        engine.set_time_scale(-8.0f);
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_time_scale(0.4847f);
        CHECK(engine.get_mode() == Salix::EngineMode::Game);
        CHECK(engine.get_time_scale() == doctest::Approx(0.4847f));
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK_FALSE): b.is_running().
    TEST_CASE("batch4847 three engines retain independent running mode and scale combinations") {
        Salix::Engine a, b, c;
        a.is_running(true);
        a.set_mode(Salix::EngineMode::Launch);
        a.set_time_scale(1.25f);
        b.set_mode(Salix::EngineMode::Editor);
        b.set_time_scale(-2.5f);
        c.is_running(true);
        c.set_mode(Salix::EngineMode::Debug);
        c.set_time_scale(5.0f);
        CHECK(a.is_running()); CHECK(a.get_mode() == Salix::EngineMode::Launch); CHECK(a.get_time_scale() == doctest::Approx(1.25f));
        CHECK_FALSE(b.is_running()); CHECK(b.get_mode() == Salix::EngineMode::Editor); CHECK(b.get_time_scale() == doctest::Approx(-2.5f));
        CHECK(c.is_running()); CHECK(c.get_mode() == Salix::EngineMode::Debug); CHECK(c.get_time_scale() == doctest::Approx(5.0f));
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine->is_running(false).
    TEST_CASE("batch4847 EngineInterface repeated running writes return the newly stored value") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        CHECK_FALSE(engine->is_running(false));
        CHECK(engine->is_running(true));
        CHECK(engine->is_running(true));
        CHECK_FALSE(engine->is_running(false));
        CHECK_FALSE(engine->is_running());
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine->get_mode() == invalid.
    TEST_CASE("batch4847 EngineInterface arbitrary mode write does not affect configured time scale") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        engine->set_time_scale(48.47f);
        const auto invalid = static_cast<Salix::EngineMode>(484700);
        engine->set_mode(invalid);
        CHECK(engine->get_mode() == invalid);
        CHECK(engine->get_time_scale() == doctest::Approx(48.47f));
    }

    // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch4847 scalar configuration remains valid after no op stack calls in every order") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Options);
        engine.set_time_scale(-0.25f);
        engine.pop_state();
        engine.push_state(nullptr);
        engine.pop_state();
        engine.change_state(nullptr);
        engine.push_state(nullptr);
        CHECK(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::Options);
        CHECK(engine.get_time_scale() == doctest::Approx(-0.25f));
    }
}

TEST_SUITE("Salix::core::EngineBatch5247") {
    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch5247 fresh engine exposes complete scalar and subsystem defaults together") {
        Salix::Engine engine;
        CHECK_FALSE(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::None);
        CHECK(engine.get_time_scale() == doctest::Approx(1.0f));
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Game.
    TEST_CASE("batch5247 running transitions preserve configured mode and time scale") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_time_scale(5.247f);
        engine.is_running(true);
        engine.is_running(false);
        CHECK(engine.get_mode() == Salix::EngineMode::Game);
        CHECK(engine.get_time_scale() == doctest::Approx(5.247f));
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch5247 mode transitions preserve running state and diagnostic scale") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_time_scale(-5.247f);
        engine.set_mode(Salix::EngineMode::Launch);
        engine.set_mode(Salix::EngineMode::Editor);
        engine.set_mode(Salix::EngineMode::Debug);
        CHECK(engine.is_running());
        CHECK(engine.get_time_scale() == doctest::Approx(-5.247f));
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch5247 time scale replacements preserve running state and selected mode") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Options);
        engine.set_time_scale(10.0f);
        engine.set_time_scale(0.0f);
        engine.set_time_scale(-2.5f);
        CHECK(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::Options);
        CHECK(engine.get_time_scale() == doctest::Approx(-2.5f));
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == invalid.
    TEST_CASE("batch5247 invalid engine mode value is stored without altering other scalar channels") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_time_scale(2.0f);
        const auto invalid = static_cast<Salix::EngineMode>(5247);
        engine.set_mode(invalid);
        CHECK(engine.get_mode() == invalid);
        CHECK(engine.is_running());
        CHECK(engine.get_time_scale() == doctest::Approx(2.0f));
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): std::signbit(engine.get_time_scale()).
    TEST_CASE("batch5247 negative zero time scale preserves sign and mode") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Debug);
        engine.set_time_scale(-0.0f);
        CHECK(std::signbit(engine.get_time_scale()));
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch5247 null state operations preserve running configured engine") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_time_scale(0.5247f);
        engine.push_state(nullptr);
        engine.change_state(nullptr);
        engine.pop_state();
        CHECK(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::Game);
        CHECK(engine.get_time_scale() == doctest::Approx(0.5247f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch5247 scalar mutations never materialize preinitialized subsystems") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Editor);
        engine.set_time_scale(3.0f);
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine->is_running(true).
    TEST_CASE("batch5247 EngineInterface dispatch preserves independent scalar channels") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        engine->set_mode(Salix::EngineMode::Launch);
        engine->set_time_scale(7.25f);
        CHECK(engine->is_running(true));
        CHECK(engine->get_mode() == Salix::EngineMode::Launch);
        CHECK(engine->get_time_scale() == doctest::Approx(7.25f));
        CHECK(engine->is_running());
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK_FALSE): second.is_running().
    TEST_CASE("batch5247 two fresh engines remain independent after mutating only one") {
        Salix::Engine first, second;
        first.is_running(true);
        first.set_mode(Salix::EngineMode::Debug);
        first.set_time_scale(-7.0f);
        CHECK(first.is_running());
        CHECK(first.get_mode() == Salix::EngineMode::Debug);
        CHECK(first.get_time_scale() == doctest::Approx(-7.0f));
        CHECK_FALSE(second.is_running());
        CHECK(second.get_mode() == Salix::EngineMode::None);
        CHECK(second.get_time_scale() == doctest::Approx(1.0f));
    }
}

TEST_SUITE("Salix::core::EngineBatch5747") {
    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch5747 fresh engine exposes stopped neutral unit scale state") {
        Salix::Engine engine;
        CHECK_FALSE(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::None);
        CHECK(engine.get_time_scale() == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch5747 preinitialized subsystem getters remain null") {
        Salix::Engine engine;
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): engine.is_running(false).
    TEST_CASE("batch5747 running state follows repeated explicit writes") {
        Salix::Engine engine;
        CHECK(engine.is_running(true));
        CHECK(engine.is_running(true));
        CHECK_FALSE(engine.is_running(false));
        CHECK(engine.is_running(true));
        CHECK(engine.is_running());
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::None.
    TEST_CASE("batch5747 mode transitions can return to neutral") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Launch);
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_mode(Salix::EngineMode::Debug);
        engine.set_mode(Salix::EngineMode::None);
        CHECK(engine.get_mode() == Salix::EngineMode::None);
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch5747 mode transitions preserve running state and time scale") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_time_scale(-5.747f);
        engine.set_mode(Salix::EngineMode::Options);
        engine.set_mode(Salix::EngineMode::Editor);
        CHECK(engine.is_running());
        CHECK(engine.get_time_scale() == doctest::Approx(-5.747f));
    }

    // QA-006 teaching: Time scale is separately stored as a float; fractional, negative and nonfinite diagnostic inputs are retained by this setter. A stored value does not demonstrate simulation timing or renderer behavior.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Debug.
    TEST_CASE("batch5747 time scale replacements preserve selected mode") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Debug);
        engine.set_time_scale(0.0f);
        engine.set_time_scale(0.5747f);
        engine.set_time_scale(-57.47f);
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
        CHECK(engine.get_time_scale() == doctest::Approx(-57.47f));
    }

    // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch5747 state stack no ops preserve preinitialized scalar state") {
        Salix::Engine engine;
        engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Game);
        engine.set_time_scale(5.747f);
        engine.push_state(nullptr);
        engine.change_state(nullptr);
        engine.pop_state();
        CHECK(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::Game);
        CHECK(engine.get_time_scale() == doctest::Approx(5.747f));
    }

    // QA-006 teaching: Legacy push_state/pop_state/change_state are intentional no-ops; verify retained preinitialization state rather than infer a working stack implementation.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch5747 state stack no ops never materialize core subsystems") {
        Salix::Engine engine;
        engine.push_state(nullptr);
        engine.pop_state();
        engine.change_state(nullptr);
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK_FALSE): second.is_running().
    TEST_CASE("batch5747 separate engines retain independent scalar state") {
        Salix::Engine first, second;
        first.is_running(true);
        first.set_mode(Salix::EngineMode::Launch);
        first.set_time_scale(2.0f);
        second.set_mode(Salix::EngineMode::Options);
        second.set_time_scale(-3.0f);
        CHECK(first.is_running());
        CHECK(first.get_mode() == Salix::EngineMode::Launch);
        CHECK(first.get_time_scale() == doctest::Approx(2.0f));
        CHECK_FALSE(second.is_running());
        CHECK(second.get_mode() == Salix::EngineMode::Options);
        CHECK(second.get_time_scale() == doctest::Approx(-3.0f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine->is_running().
    TEST_CASE("batch5747 EngineInterface dispatch preserves scalar independence") {
        std::unique_ptr<Salix::EngineInterface> engine = std::make_unique<Salix::Engine>();
        REQUIRE(engine != nullptr);
        engine->is_running(true);
        engine->set_mode(Salix::EngineMode::Editor);
        engine->set_time_scale(1.5747f);
        CHECK(engine->is_running());
        CHECK(engine->get_mode() == Salix::EngineMode::Editor);
        CHECK(engine->get_time_scale() == doctest::Approx(1.5747f));
    }
}

#include <Salix/core/ApplicationConfig.h>
#include <SDL.h>
#include <cstdlib>
#include <string>

namespace {
struct Batch7147InvalidRendererRun {
    Salix::Engine engine;
    Salix::ApplicationConfig config;
    bool initialized = true;

    explicit Batch7147InvalidRendererRun(Salix::RendererType type) {
        config.renderer_type = type;
        config.gui_type = Salix::GuiType::None;
        initialized = engine.initialize(config);
    }

    ~Batch7147InvalidRendererRun() {
        engine.shutdown();
    }
};

struct Batch7147VideoDriverGuard {
    bool had_old = false;
    std::string old_value;

    Batch7147VideoDriverGuard() {
        if (const char* existing = SDL_getenv("SDL_VIDEODRIVER")) {
            had_old = true;
            old_value = existing;
        }
        SDL_Quit();
        SDL_setenv("SDL_VIDEODRIVER", "__batch7147_invalid_driver__", 1);
    }

    ~Batch7147VideoDriverGuard() {
        SDL_Quit();
        if (had_old) {
            SDL_setenv("SDL_VIDEODRIVER", old_value.c_str(), 1);
        } else {
            _putenv_s("SDL_VIDEODRIVER", "");
        }
    }
};
}

TEST_SUITE("Salix::core::EngineBatch7147") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7147 renderer None reaches unsupported renderer initialization failure") {
        Batch7147InvalidRendererRun run(Salix::RendererType::None);
        CHECK_FALSE(run.initialized);
        CHECK_FALSE(run.engine.is_running());
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_renderer() == nullptr.
    TEST_CASE("batch7147 Vulkan renderer reaches unsupported renderer initialization failure") {
        Batch7147InvalidRendererRun run(Salix::RendererType::Vulkan);
        CHECK_FALSE(run.initialized);
        CHECK(run.engine.get_renderer() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_asset_manager() == nullptr.
    TEST_CASE("batch7147 DirectX renderer reaches unsupported renderer initialization failure") {
        Batch7147InvalidRendererRun run(Salix::RendererType::DirectX);
        CHECK_FALSE(run.initialized);
        CHECK(run.engine.get_asset_manager() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_event_manager() == nullptr.
    TEST_CASE("batch7147 arbitrary renderer value reaches unsupported renderer failure") {
        Batch7147InvalidRendererRun run(static_cast<Salix::RendererType>(7147));
        CHECK_FALSE(run.initialized);
        CHECK(run.engine.get_event_manager() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_input_manager() == nullptr.
    TEST_CASE("batch7147 unsupported renderer never materializes the input manager") {
        Batch7147InvalidRendererRun run(Salix::RendererType::None);
        CHECK_FALSE(run.initialized);
        CHECK(run.engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7147 unsupported renderer leaves engine stopped after failed initialize") {
        Batch7147InvalidRendererRun run(Salix::RendererType::Vulkan);
        CHECK_FALSE(run.initialized);
        CHECK_FALSE(run.engine.is_running());
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.config.renderer_type == Salix::RendererType::DirectX.
    TEST_CASE("batch7147 unsupported renderer preserves caller renderer selection") {
        Batch7147InvalidRendererRun run(Salix::RendererType::DirectX);
        CHECK(run.config.renderer_type == Salix::RendererType::DirectX);
        CHECK_FALSE(run.initialized);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_renderer() == nullptr.
    TEST_CASE("batch7147 failed unsupported renderer initialization supports explicit shutdown") {
        Batch7147InvalidRendererRun run(Salix::RendererType::None);
        REQUIRE_FALSE(run.initialized);
        CHECK_NOTHROW(run.engine.shutdown());
        CHECK(run.engine.get_renderer() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_time_scale() == doctest::Approx(7.147f).
    TEST_CASE("batch7147 failed unsupported renderer initialization preserves preconfigured time scale") {
        Salix::Engine engine;
        engine.set_time_scale(7.147f);
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::None;
        REQUIRE_FALSE(engine.initialize(config));
        CHECK(engine.get_time_scale() == doctest::Approx(7.147f));
        engine.shutdown();
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Debug.
    TEST_CASE("batch7147 failed unsupported renderer initialization preserves preconfigured engine mode") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Debug);
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::None;
        REQUIRE_FALSE(engine.initialize(config));
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
        engine.shutdown();
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch7147 invalid SDL video driver reaches SDL initialization failure") {
        Batch7147VideoDriverGuard driver;
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::None;
        CHECK_FALSE(engine.initialize(config));
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch7147 invalid SDL video driver leaves renderer null") {
        Batch7147VideoDriverGuard driver;
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::None;
        REQUIRE_FALSE(engine.initialize(config));
        CHECK(engine.get_renderer() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_asset_manager() == nullptr.
    TEST_CASE("batch7147 invalid SDL video driver leaves asset manager null") {
        Batch7147VideoDriverGuard driver;
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::None;
        REQUIRE_FALSE(engine.initialize(config));
        CHECK(engine.get_asset_manager() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_event_manager() == nullptr.
    TEST_CASE("batch7147 invalid SDL video driver leaves event manager null") {
        Batch7147VideoDriverGuard driver;
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::None;
        REQUIRE_FALSE(engine.initialize(config));
        CHECK(engine.get_event_manager() == nullptr);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Options.
    TEST_CASE("batch7147 invalid SDL video driver preserves scalar engine state") {
        Batch7147VideoDriverGuard driver;
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Options);
        engine.set_time_scale(-7.147f);
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::None;
        REQUIRE_FALSE(engine.initialize(config));
        CHECK(engine.get_mode() == Salix::EngineMode::Options);
        CHECK(engine.get_time_scale() == doctest::Approx(-7.147f));
    }

    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Debug.
    TEST_CASE("batch7147 no factory switch with None state fails creation without changing mode") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Debug);
        CHECK_NOTHROW(engine.switch_state(Salix::AppStateType::None));
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
    }

    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch7147 no factory switch with Game state fails creation safely before initialization") {
        Salix::Engine engine;
        CHECK_NOTHROW(engine.switch_state(Salix::AppStateType::Game));
        CHECK(engine.get_mode() == Salix::EngineMode::None);
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::None.
    TEST_CASE("batch7147 arbitrary app state takes no factory default branch safely") {
        Salix::Engine engine;
        const auto invalid = static_cast<Salix::AppStateType>(7147);
        CHECK_NOTHROW(engine.switch_state(invalid));
        CHECK(engine.get_mode() == Salix::EngineMode::None);
    }

    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): engine.get_time_scale() == doctest::Approx(71.47f).
    TEST_CASE("batch7147 no factory state switch preserves configured time scale") {
        Salix::Engine engine;
        engine.set_time_scale(71.47f);
        engine.switch_state(Salix::AppStateType::Game);
        CHECK(engine.get_time_scale() == doctest::Approx(71.47f));
    }

    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch7147 repeated no factory state switches remain safe") {
        Salix::Engine engine;
        engine.switch_state(Salix::AppStateType::None);
        engine.switch_state(Salix::AppStateType::Game);
        engine.switch_state(static_cast<Salix::AppStateType>(-7147));
        CHECK_FALSE(engine.is_running());
        CHECK(engine.get_mode() == Salix::EngineMode::None);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch7147 shutdown is safe before initialization") {
        Salix::Engine engine;
        CHECK_NOTHROW(engine.shutdown());
        CHECK_FALSE(engine.is_running());
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch7147 repeated shutdown remains safe before initialization") {
        Salix::Engine engine;
        CHECK_NOTHROW(engine.shutdown());
        CHECK_NOTHROW(engine.shutdown());
        CHECK(engine.get_renderer() == nullptr);
    }

    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): engine.get_mode() == Salix::EngineMode::Debug.
    TEST_CASE("batch7147 preinitialization shutdown preserves diagnostic mode and scale") {
        Salix::Engine engine;
        engine.set_mode(Salix::EngineMode::Debug);
        engine.set_time_scale(0.7147f);
        engine.shutdown();
        CHECK(engine.get_mode() == Salix::EngineMode::Debug);
        CHECK(engine.get_time_scale() == doctest::Approx(0.7147f));
    }

    // QA-006 teaching: Fresh instances keep independent metadata and null runtime services before initialization. The case checks ownership/interface state rather than a completed engine frame.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch7147 preinitialization shutdown leaves all exposed subsystems null") {
        Salix::Engine engine;
        engine.shutdown();
        CHECK(engine.get_renderer() == nullptr);
        CHECK(engine.get_asset_manager() == nullptr);
        CHECK(engine.get_event_manager() == nullptr);
        CHECK(engine.get_input_manager() == nullptr);
    }

    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch7147 no factory switch remains safe after preinitialization shutdown") {
        Salix::Engine engine;
        engine.shutdown();
        CHECK_NOTHROW(engine.switch_state(Salix::AppStateType::Game));
        CHECK(engine.get_mode() == Salix::EngineMode::None);
        CHECK_FALSE(engine.is_running());
    }
}

namespace {
struct Batch7478DummyVideoDriverGuard {
    bool had_video = false;
    bool had_render = false;
    std::string old_video;
    std::string old_render;

    Batch7478DummyVideoDriverGuard() {
        if (const char* value = SDL_getenv("SDL_VIDEODRIVER")) { had_video = true; old_video = value; }
        if (const char* value = SDL_getenv("SDL_RENDER_DRIVER")) { had_render = true; old_render = value; }
        SDL_Quit();
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
        SDL_setenv("SDL_RENDER_DRIVER", "software", 1);
    }

    ~Batch7478DummyVideoDriverGuard() {
        SDL_Quit();
        if (had_video) SDL_setenv("SDL_VIDEODRIVER", old_video.c_str(), 1); else _putenv_s("SDL_VIDEODRIVER", "");
        if (had_render) SDL_setenv("SDL_RENDER_DRIVER", old_render.c_str(), 1); else _putenv_s("SDL_RENDER_DRIVER", "");
    }
};

void batch7478_engine_renderer_attempt(
    Salix::RendererType renderer, int width, int height,
    const std::string& title, Salix::TimerType timer, int target_fps) {
    Batch7478DummyVideoDriverGuard driver;
    Salix::Engine engine;
    Salix::ApplicationConfig config;
    config.renderer_type = renderer;
    config.gui_type = Salix::GuiType::None;
    config.initial_state = Salix::AppStateType::None;
    config.timer_type = timer;
    config.target_fps = target_fps;
    config.window_config.width = width;
    config.window_config.height = height;
    config.window_config.title = title;
    const bool initialized = engine.initialize(config);
    CHECK_FALSE(initialized);
    CHECK(engine.get_renderer() != nullptr);
    CHECK_FALSE(engine.is_running());
    CHECK_NOTHROW(engine.shutdown());
}
}

TEST_SUITE("Salix::core::EngineBatch7478") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 SDL renderer attempt with default sized dummy window remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::SDL,1280,720,"Batch7478 SDL A",Salix::TimerType::SDL,60); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 SDL renderer attempt with tiny dummy window remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::SDL,1,1,"Batch7478 SDL B",Salix::TimerType::SDL,60); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 SDL renderer attempt with zero sized dummy window remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::SDL,0,0,"Batch7478 SDL C",Salix::TimerType::SDL,0); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 SDL renderer attempt with empty title remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::SDL,640,480,"",Salix::TimerType::Chrono,30); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 SDL renderer attempt preserves negative target fps failure safety") { batch7478_engine_renderer_attempt(Salix::RendererType::SDL,320,240,"Batch7478 SDL E",Salix::TimerType::Chrono,-1); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 OpenGL renderer attempt with default sized dummy window remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::OpenGL,1280,720,"Batch7478 GL A",Salix::TimerType::SDL,60); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 OpenGL renderer attempt with tiny dummy window remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::OpenGL,1,1,"Batch7478 GL B",Salix::TimerType::Chrono,120); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 OpenGL renderer attempt with zero width remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::OpenGL,0,480,"Batch7478 GL C",Salix::TimerType::SDL,60); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 OpenGL renderer attempt with zero height remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::OpenGL,640,0,"Batch7478 GL D",Salix::TimerType::Chrono,60); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (helper or smoke boundary): Shared dummy-video helper expects initialize false for the supplied config, renderer allocation retained for cleanup, running false and nonthrowing shutdown.
    TEST_CASE("batch7478 OpenGL renderer attempt with empty title and uncapped fps remains controlled") { batch7478_engine_renderer_attempt(Salix::RendererType::OpenGL,640,480,"",Salix::TimerType::Chrono,0); }
}

namespace {
struct Batch7578EngineDummyRun {
    Batch7478DummyVideoDriverGuard driver;
    Salix::Engine engine;
    bool initialized = true;

    Batch7578EngineDummyRun(Salix::RendererType renderer_type, int width = 640, int height = 480) {
        Salix::ApplicationConfig config;
        config.renderer_type = renderer_type;
        config.gui_type = Salix::GuiType::None;
        config.initial_state = Salix::AppStateType::None;
        config.window_config.width = width;
        config.window_config.height = height;
        config.window_config.title = "Batch7578";
        initialized = engine.initialize(config);
    }
    ~Batch7578EngineDummyRun() { engine.shutdown(); }
};
}

TEST_SUITE("Salix::core::EngineBatch7578") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_renderer()->get_window() == nullptr.
    TEST_CASE("batch7578 failed SDL renderer exposes null owned window") {
        Batch7578EngineDummyRun run(Salix::RendererType::SDL);
        REQUIRE_FALSE(run.initialized); REQUIRE(run.engine.get_renderer() != nullptr);
        CHECK(run.engine.get_renderer()->get_window() == nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): sdl->get_sdl_renderer() == nullptr.
    TEST_CASE("batch7578 failed SDL renderer exposes null native handle") {
        Batch7578EngineDummyRun run(Salix::RendererType::SDL);
        REQUIRE(run.engine.get_renderer() != nullptr);
        auto* sdl = dynamic_cast<Salix::ISDLRendererAccess*>(run.engine.get_renderer()); REQUIRE(sdl);
        CHECK(sdl->get_sdl_renderer() == nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): dynamic_cast<Salix::OpenGLRenderer*>(run.engine.get_renderer()) == nullptr.
    TEST_CASE("batch7578 failed SDL renderer is not an OpenGL renderer") {
        Batch7578EngineDummyRun run(Salix::RendererType::SDL);
        REQUIRE(run.engine.get_renderer() != nullptr);
        CHECK(dynamic_cast<Salix::OpenGLRenderer*>(run.engine.get_renderer()) == nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): sdl->get_sdl_window() == nullptr.
    TEST_CASE("batch7578 failed SDL renderer exposes null SDL window") {
        Batch7578EngineDummyRun run(Salix::RendererType::SDL);
        REQUIRE(run.engine.get_renderer() != nullptr);
        auto* sdl = dynamic_cast<Salix::SDLRenderer*>(run.engine.get_renderer()); REQUIRE(sdl);
        CHECK(sdl->get_sdl_window() == nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (REQUIRE): run.engine.get_renderer() != nullptr.
    TEST_CASE("batch7578 failed SDL renderer clear color remains readable") {
        Batch7578EngineDummyRun run(Salix::RendererType::SDL);
        REQUIRE(run.engine.get_renderer() != nullptr);
        const auto color = run.engine.get_renderer()->get_clear_color();
        CHECK(std::isfinite(color.r));
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_renderer()->get_window() != nullptr.
    TEST_CASE("batch7578 failed OpenGL renderer retains failed window wrapper") {
        Batch7578EngineDummyRun run(Salix::RendererType::OpenGL, 757, 578);
        REQUIRE_FALSE(run.initialized); REQUIRE(run.engine.get_renderer() != nullptr);
        CHECK(run.engine.get_renderer()->get_window() != nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): window->get_width() == 757.
    TEST_CASE("batch7578 failed OpenGL window retains requested width") {
        Batch7578EngineDummyRun run(Salix::RendererType::OpenGL, 757, 578);
        auto* window = run.engine.get_renderer()->get_window(); REQUIRE(window != nullptr);
        CHECK(window->get_width() == 757);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): window->get_height() == 578.
    TEST_CASE("batch7578 failed OpenGL window retains requested height") {
        Batch7578EngineDummyRun run(Salix::RendererType::OpenGL, 757, 578);
        auto* window = run.engine.get_renderer()->get_window(); REQUIRE(window != nullptr);
        CHECK(window->get_height() == 578);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): width == 0.
    TEST_CASE("batch7578 failed OpenGL window query reports no native dimensions") {
        Batch7578EngineDummyRun run(Salix::RendererType::OpenGL, 757, 578);
        auto* window = run.engine.get_renderer()->get_window(); REQUIRE(window != nullptr);
        int width = -1, height = -1; window->query_dimensions(width, height);
        CHECK(width == 0); CHECK(height == 0);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): window->get_dpi_scale() == doctest::Approx(1.0f).
    TEST_CASE("batch7578 failed OpenGL window reports unit DPI scale") {
        Batch7578EngineDummyRun run(Salix::RendererType::OpenGL, 757, 578);
        auto* window = run.engine.get_renderer()->get_window(); REQUIRE(window != nullptr);
        CHECK(window->get_dpi_scale() == doctest::Approx(1.0f));
    }
}

namespace {
struct Batch7678WindowsVideoGuard {
    bool had_video = false;
    bool had_render = false;
    std::string old_video;
    std::string old_render;

    Batch7678WindowsVideoGuard() {
        if (const char* value = SDL_getenv("SDL_VIDEODRIVER")) { had_video = true; old_video = value; }
        if (const char* value = SDL_getenv("SDL_RENDER_DRIVER")) { had_render = true; old_render = value; }
        SDL_Quit();
        SDL_setenv("SDL_VIDEODRIVER", "windows", 1);
        _putenv_s("SDL_RENDER_DRIVER", "");
    }

    ~Batch7678WindowsVideoGuard() {
        SDL_Quit();
        if (had_video) SDL_setenv("SDL_VIDEODRIVER", old_video.c_str(), 1); else _putenv_s("SDL_VIDEODRIVER", "");
        if (had_render) SDL_setenv("SDL_RENDER_DRIVER", old_render.c_str(), 1); else _putenv_s("SDL_RENDER_DRIVER", "");
    }
};

struct Batch7678NativeEngineRun {
    Batch7678WindowsVideoGuard driver;
    Salix::Engine engine;
    Salix::ApplicationConfig config;
    bool initialized = false;

    Batch7678NativeEngineRun(
        Salix::AppStateType state = Salix::AppStateType::Launch,
        Salix::TimerType timer = Salix::TimerType::SDL,
        Salix::GuiType gui = Salix::GuiType::None) {
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = gui;
        config.initial_state = state;
        config.timer_type = timer;
        config.target_fps = 60;
        config.window_config.title = "Batch7678 Native SDL";
        config.window_config.width = 96;
        config.window_config.height = 64;
        initialized = engine.initialize(config);
    }

    ~Batch7678NativeEngineRun() { engine.shutdown(); }
};
}

TEST_SUITE("Salix::core::EngineBatch7678") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.is_running().
    TEST_CASE("batch7678 native SDL launch initialization reaches running engine") {
        Batch7678NativeEngineRun run;
        REQUIRE(run.initialized);
        CHECK(run.engine.is_running());
        CHECK(run.engine.get_mode() == Salix::EngineMode::Launch);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_renderer() != nullptr.
    TEST_CASE("batch7678 native SDL initialization materializes core subsystems") {
        Batch7678NativeEngineRun run;
        REQUIRE(run.initialized);
        CHECK(run.engine.get_renderer() != nullptr);
        CHECK(run.engine.get_asset_manager() != nullptr);
        CHECK(run.engine.get_event_manager() != nullptr);
        CHECK(run.engine.get_input_manager() != nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_mode() == Salix::EngineMode::Launch.
    TEST_CASE("batch7678 native SDL chrono timer initialization reaches launch state") {
        Batch7678NativeEngineRun run(Salix::AppStateType::Launch, Salix::TimerType::Chrono);
        REQUIRE(run.initialized);
        CHECK(run.engine.get_mode() == Salix::EngineMode::Launch);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_mode() == Salix::EngineMode::Options.
    TEST_CASE("batch7678 native SDL options initialization reaches options mode") {
        Batch7678NativeEngineRun run(Salix::AppStateType::Options, Salix::TimerType::SDL);
        REQUIRE(run.initialized);
        CHECK(run.engine.get_mode() == Salix::EngineMode::Options);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): context.engine == &run.engine.
    TEST_CASE("batch7678 native SDL make context exposes initialized renderer and window") {
        Batch7678NativeEngineRun run;
        REQUIRE(run.initialized);
        const Salix::InitContext context = run.engine.make_context();
        CHECK(context.engine == &run.engine);
        CHECK(context.renderer != nullptr);
        CHECK(context.window != nullptr);
        CHECK(context.event_manager != nullptr);
        CHECK(context.project_manager != nullptr);
    }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): run.engine.get_mode() == Salix::EngineMode::Options.
    TEST_CASE("batch7678 native SDL state switch from launch to options remains live") {
        Batch7678NativeEngineRun run;
        REQUIRE(run.initialized);
        run.engine.switch_state(Salix::AppStateType::Options);
        CHECK(run.engine.get_mode() == Salix::EngineMode::Options);
        CHECK(run.engine.is_running());
    }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): run.engine.get_mode() == Salix::EngineMode::Launch.
    TEST_CASE("batch7678 native SDL state switch back to launch remains live") {
        Batch7678NativeEngineRun run(Salix::AppStateType::Options);
        REQUIRE(run.initialized);
        run.engine.switch_state(Salix::AppStateType::Launch);
        CHECK(run.engine.get_mode() == Salix::EngineMode::Launch);
        CHECK(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_renderer() != nullptr.
    TEST_CASE("batch7678 native SDL invalid timer reaches post renderer timer rejection") {
        Batch7678WindowsVideoGuard driver;
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = Salix::GuiType::None;
        config.initial_state = Salix::AppStateType::Launch;
        config.timer_type = static_cast<Salix::TimerType>(7678);
        config.window_config.width = 96;
        config.window_config.height = 64;
        CHECK_FALSE(engine.initialize(config));
        CHECK(engine.get_renderer() != nullptr);
        engine.shutdown();
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_renderer() != nullptr.
    TEST_CASE("batch7678 native SDL unsupported GUI reaches post DLL GUI rejection") {
        Batch7678WindowsVideoGuard driver;
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = static_cast<Salix::GuiType>(7678);
        config.initial_state = Salix::AppStateType::Launch;
        config.window_config.width = 96;
        config.window_config.height = 64;
        CHECK_FALSE(engine.initialize(config));
        CHECK(engine.get_renderer() != nullptr);
        engine.shutdown();
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("batch7678 native SDL None initial state reaches final state creation rejection") {
        Batch7678WindowsVideoGuard driver;
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = Salix::GuiType::None;
        config.initial_state = Salix::AppStateType::None;
        config.window_config.width = 96;
        config.window_config.height = 64;
        CHECK_FALSE(engine.initialize(config));
        CHECK_FALSE(engine.is_running());
        CHECK(engine.get_renderer() != nullptr);
        engine.shutdown();
    }
}

namespace {
struct Batch7778EngineRepoGuard {
    std::filesystem::path previous = std::filesystem::current_path();
    std::filesystem::path root;
    Batch7778EngineRepoGuard() {
        auto probe = std::filesystem::absolute(std::filesystem::path(__FILE__)).parent_path();
        while (probe.has_parent_path() && !std::filesystem::exists(probe / "Assets" / "Shaders")) probe = probe.parent_path();
        root = probe;
        if (std::filesystem::exists(root / "Assets" / "Shaders")) std::filesystem::current_path(root);
    }
    ~Batch7778EngineRepoGuard() { std::error_code ec; std::filesystem::current_path(previous, ec); }
};
struct Batch7778EngineVideoGuard {
    bool had_video=false; std::string old_video;
    Batch7778EngineVideoGuard() {
        if(const char* v=SDL_getenv("SDL_VIDEODRIVER")){had_video=true;old_video=v;}
        SDL_Quit(); SDL_setenv("SDL_VIDEODRIVER","windows",1);
    }
    ~Batch7778EngineVideoGuard() {
        SDL_Quit();
        if(had_video) SDL_setenv("SDL_VIDEODRIVER",old_video.c_str(),1); else _putenv_s("SDL_VIDEODRIVER","");
    }
};
struct Batch7778OpenGLEngine {
    Batch7778EngineRepoGuard cwd;
    Batch7778EngineVideoGuard video;
    Salix::Engine engine;
    bool initialized=false;
    explicit Batch7778OpenGLEngine(Salix::AppStateType state=Salix::AppStateType::Launch, Salix::TimerType timer=Salix::TimerType::SDL) {
        Salix::ApplicationConfig config;
        config.renderer_type=Salix::RendererType::OpenGL;
        config.gui_type=Salix::GuiType::None;
        config.initial_state=state;
        config.timer_type=timer;
        config.window_config.title="Batch7778 OpenGL Engine";
        config.window_config.width=128;
        config.window_config.height=96;
        initialized=engine.initialize(config);
    }
    ~Batch7778OpenGLEngine(){ engine.shutdown(); }
};
}

TEST_SUITE("Salix::core::EngineBatch7778") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.is_running().
    TEST_CASE("batch7778 native OpenGL engine initializes launch state") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); CHECK(run.engine.is_running()); CHECK(run.engine.get_mode()==Salix::EngineMode::Launch);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): gl->get_sdl_gl_context()!=nullptr.
    TEST_CASE("batch7778 native OpenGL engine exposes real OpenGL renderer") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); REQUIRE(run.engine.get_renderer()!=nullptr);
        auto* gl = dynamic_cast<Salix::OpenGLRenderer*>(run.engine.get_renderer()); REQUIRE(gl); CHECK(gl->get_sdl_gl_context()!=nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): r->get_window()!=nullptr.
    TEST_CASE("batch7778 native OpenGL engine exposes window and GL context") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); auto* r=run.engine.get_renderer(); REQUIRE(r!=nullptr);
        auto* gl = dynamic_cast<Salix::OpenGLRenderer*>(r); REQUIRE(gl);
        CHECK(r->get_window()!=nullptr); CHECK(gl->get_sdl_window()!=nullptr); CHECK(gl->get_sdl_gl_context()!=nullptr);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.is_running().
    TEST_CASE("batch7778 native OpenGL chrono engine initializes") {
        Batch7778OpenGLEngine run(Salix::AppStateType::Launch,Salix::TimerType::Chrono); REQUIRE(run.initialized); CHECK(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_mode()==Salix::EngineMode::Options.
    TEST_CASE("batch7778 native OpenGL options engine enters options mode") {
        Batch7778OpenGLEngine run(Salix::AppStateType::Options); REQUIRE(run.initialized); CHECK(run.engine.get_mode()==Salix::EngineMode::Options);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): context.engine==&run.engine.
    TEST_CASE("batch7778 native OpenGL context exposes renderer through make context") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); auto context=run.engine.make_context();
        CHECK(context.engine==&run.engine); CHECK(context.renderer==run.engine.get_renderer()); CHECK(context.window==run.engine.get_renderer()->get_window());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (REQUIRE): r!=nullptr.
    TEST_CASE("batch7778 native OpenGL renderer can begin and end frame through engine") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); auto* r=run.engine.get_renderer(); REQUIRE(r!=nullptr);
        CHECK_NOTHROW(r->begin_frame()); CHECK_NOTHROW(r->end_frame());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): spatial->get_active_camera()==&camera.
    TEST_CASE("batch7778 native OpenGL renderer accepts active camera through engine") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); MockICamera camera; auto* r=run.engine.get_renderer(); REQUIRE(r!=nullptr);
        auto* spatial=dynamic_cast<Salix::IRenderer3D*>(r); REQUIRE(spatial!=nullptr);
        spatial->set_active_camera(&camera); CHECK(spatial->get_active_camera()==&camera);
    }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): run.engine.get_mode()==Salix::EngineMode::Options.
    TEST_CASE("batch7778 native OpenGL engine switches launch to options") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); run.engine.switch_state(Salix::AppStateType::Options);
        CHECK(run.engine.get_mode()==Salix::EngineMode::Options); CHECK(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): targets->get_framebuffer_texture_id(id)!=static_cast<ImTextureID>(0).
    TEST_CASE("batch7778 native OpenGL engine creates and deletes framebuffer through renderer") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); auto* r=run.engine.get_renderer(); REQUIRE(r!=nullptr);
        auto* targets=dynamic_cast<Salix::IRenderTargetProvider*>(r); REQUIRE(targets!=nullptr);
        const auto id=targets->create_framebuffer(32,24); REQUIRE(id!=0u); CHECK(targets->get_framebuffer_texture_id(id)!=static_cast<ImTextureID>(0)); targets->delete_framebuffer(id);
    }
}

namespace {
void batch7878_push_quit() {
    SDL_Event event{}; event.type = SDL_QUIT; REQUIRE(SDL_PushEvent(&event) == 1);
}
}

TEST_SUITE("Salix::core::EngineBatch7878") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7878 OpenGL launch run consumes queued quit and stops") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); batch7878_push_quit(); run.engine.run(); CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7878 OpenGL options run consumes queued quit and stops") {
        Batch7778OpenGLEngine run(Salix::AppStateType::Options); REQUIRE(run.initialized); batch7878_push_quit(); run.engine.run(); CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7878 OpenGL chrono run consumes queued quit and stops") {
        Batch7778OpenGLEngine run(Salix::AppStateType::Launch,Salix::TimerType::Chrono); REQUIRE(run.initialized); batch7878_push_quit(); run.engine.run(); CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_time_scale()==doctest::Approx(0.5f).
    TEST_CASE("batch7878 OpenGL scaled run preserves configured time scale after quit") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); run.engine.set_time_scale(0.5f); batch7878_push_quit(); run.engine.run(); CHECK(run.engine.get_time_scale()==doctest::Approx(0.5f));
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_mode()==Salix::EngineMode::Editor.
    TEST_CASE("batch7878 GUI-less OpenGL engine reaches guarded editor factory state") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); REQUIRE(run.engine.get_mode()==Salix::EngineMode::Launch);
        run.engine.switch_state(Salix::AppStateType::Editor);
        CHECK(run.engine.get_mode()==Salix::EngineMode::Editor); CHECK(run.engine.is_running());
    }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): run.engine.get_mode()==Salix::EngineMode::Game.
    TEST_CASE("batch7878 OpenGL engine switches to game factory state") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); run.engine.switch_state(Salix::AppStateType::Game); CHECK(run.engine.get_mode()==Salix::EngineMode::Game); CHECK(run.engine.is_running());
    }
    // QA-006 teaching: Engine mode is an independent metadata field; assigning it does not itself construct, enter or exit a state. The checked value must not alter unrelated running/time-scale state.
    // Observable (CHECK): after!=nullptr.
    TEST_CASE("batch7878 game mode selects game input manager") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); auto* before=run.engine.get_input_manager(); run.engine.switch_state(Salix::AppStateType::Game); auto* after=run.engine.get_input_manager(); CHECK(after!=nullptr); CHECK(after!=before);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_mode()==Salix::EngineMode::Launch.
    TEST_CASE("batch7878 GUI-less guarded editor can transition back to launch safely") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); run.engine.switch_state(Salix::AppStateType::Editor);
        REQUIRE(run.engine.get_mode()==Salix::EngineMode::Editor);
        run.engine.switch_state(Salix::AppStateType::Launch); CHECK(run.engine.get_mode()==Salix::EngineMode::Launch);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_renderer()==nullptr.
    TEST_CASE("batch7878 explicit shutdown clears renderer after initialized OpenGL engine") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); run.engine.shutdown(); run.initialized=false; CHECK(run.engine.get_renderer()==nullptr); CHECK(run.engine.get_event_manager()==nullptr);
    }
    // QA-006 teaching: The running flag can be changed directly when no session lease defers shutdown. A preinitialized object has no owned subsystems and a flag change alone does not start SDL.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7878 stopped engine run returns without changing stopped state") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized); run.engine.is_running(false); CHECK_NOTHROW(run.engine.run()); CHECK_FALSE(run.engine.is_running());
    }
}

namespace {
Uint32 SDLCALL batch7978_engine_quit_timer(Uint32, void*) {
    SDL_Event event{};
    event.type = SDL_QUIT;
    SDL_PushEvent(&event);
    return 0;
}
void batch7978_run_until_delayed_quit(Salix::Engine& engine) {
    const SDL_TimerID timer = SDL_AddTimer(80, batch7978_engine_quit_timer, nullptr);
    REQUIRE(timer != 0);
    engine.run();
}
}

TEST_SUITE("Salix::core::EngineBatch7978") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7978 SDL launch executes live frames before delayed quit") {
        Batch7678NativeEngineRun run; REQUIRE(run.initialized);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7978 SDL options executes live frames before delayed quit") {
        Batch7678NativeEngineRun run(Salix::AppStateType::Options); REQUIRE(run.initialized);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7978 SDL chrono launch executes live frames before delayed quit") {
        Batch7678NativeEngineRun run(Salix::AppStateType::Launch, Salix::TimerType::Chrono); REQUIRE(run.initialized);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_time_scale() == doctest::Approx(0.25f).
    TEST_CASE("batch7978 SDL delayed run preserves fractional time scale") {
        Batch7678NativeEngineRun run; REQUIRE(run.initialized);
        run.engine.set_time_scale(0.25f);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK(run.engine.get_time_scale() == doctest::Approx(0.25f));
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7978 OpenGL launch executes live frames before delayed quit") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7978 OpenGL options executes live frames before delayed quit") {
        Batch7778OpenGLEngine run(Salix::AppStateType::Options); REQUIRE(run.initialized);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7978 OpenGL chrono launch executes live frames before delayed quit") {
        Batch7778OpenGLEngine run(Salix::AppStateType::Launch, Salix::TimerType::Chrono); REQUIRE(run.initialized);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): run.engine.get_time_scale() == doctest::Approx(1.75f).
    TEST_CASE("batch7978 OpenGL delayed run preserves nonunit time scale") {
        Batch7778OpenGLEngine run; REQUIRE(run.initialized);
        run.engine.set_time_scale(1.75f);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK(run.engine.get_time_scale() == doctest::Approx(1.75f));
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): run.engine.is_running().
    TEST_CASE("batch7978 SDL launch options transition still renders before delayed quit") {
        Batch7678NativeEngineRun run; REQUIRE(run.initialized);
        run.engine.switch_state(Salix::AppStateType::Options);
        REQUIRE(run.engine.get_mode() == Salix::EngineMode::Options);
        batch7978_run_until_delayed_quit(run.engine);
        CHECK_FALSE(run.engine.is_running());
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("batch7978 initialized SDL engine destructor performs implicit lifecycle cleanup") {
        Batch7678WindowsVideoGuard driver;
        {
            Salix::Engine engine;
            Salix::ApplicationConfig config;
            config.renderer_type = Salix::RendererType::SDL;
            config.gui_type = Salix::GuiType::None;
            config.initial_state = Salix::AppStateType::Launch;
            config.window_config.title = "Batch7978 Destructor";
            config.window_config.width = 96;
            config.window_config.height = 64;
            REQUIRE(engine.initialize(config));
            CHECK(engine.is_running());
        }
        CHECK(SDL_WasInit(SDL_INIT_VIDEO) == 0u);
    }
}

namespace {
struct Batch8078MissingThemeEngine {
    Salix::Engine engine;
    bool initialized=false;
    std::filesystem::path previous=std::filesystem::current_path();
    std::filesystem::path root;
    bool had_driver=false;
    std::string old_driver;
    Batch8078MissingThemeEngine(
        Salix::AppStateType state=Salix::AppStateType::Launch,
        Salix::TimerType timer=Salix::TimerType::SDL,
        int target_fps=60) {
        static unsigned seq=0;
        if(const char* v=SDL_getenv("SDL_VIDEODRIVER")){had_driver=true;old_driver=v;}
        SDL_Quit();
        SDL_setenv("SDL_VIDEODRIVER","windows",1);
        std::error_code ec;
        root=std::filesystem::temp_directory_path()/("Salix_Batch8078_MissingTheme_"+std::to_string(++seq));
        std::filesystem::create_directories(root,ec);
        if(ec)return;
        std::filesystem::current_path(root,ec);
        if(ec)return;
        Salix::ApplicationConfig config;
        config.renderer_type=Salix::RendererType::SDL;
        config.gui_type=Salix::GuiType::ImGui;
        config.initial_state=state;
        config.timer_type=timer;
        config.target_fps=target_fps;
        config.window_config.title="Batch8078 Missing Theme";
        config.window_config.width=96;
        config.window_config.height=64;
        initialized=engine.initialize(config);
    }
    ~Batch8078MissingThemeEngine(){
        if(initialized)engine.shutdown();
        SDL_Quit();
        std::error_code ec;
        std::filesystem::current_path(previous,ec);
        if(had_driver)SDL_setenv("SDL_VIDEODRIVER",old_driver.c_str(),1);else _putenv_s("SDL_VIDEODRIVER","");
        if(!root.empty())std::filesystem::remove_all(root,ec);
    }
};
}

TEST_SUITE("Salix::core::EngineBatch8078") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Launch.
    TEST_CASE("batch8078 SDL ImGui launch initializes when default theme asset is absent") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); CHECK(f.engine.get_mode()==Salix::EngineMode::Launch); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Options.
    TEST_CASE("batch8078 SDL ImGui options initializes when default theme asset is absent") { Batch8078MissingThemeEngine f(Salix::AppStateType::Options); REQUIRE(f.initialized); CHECK(f.engine.get_mode()==Salix::EngineMode::Options); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.is_running().
    TEST_CASE("batch8078 missing default theme remains recoverable with chrono launch") { Batch8078MissingThemeEngine f(Salix::AppStateType::Launch,Salix::TimerType::Chrono); REQUIRE(f.initialized); CHECK(f.engine.is_running()); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.is_running().
    TEST_CASE("batch8078 missing default theme remains recoverable with chrono options") { Batch8078MissingThemeEngine f(Salix::AppStateType::Options,Salix::TimerType::Chrono); REQUIRE(f.initialized); CHECK(f.engine.is_running()); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_renderer()!=nullptr.
    TEST_CASE("batch8078 missing default theme accepts thirty fps launch configuration") { Batch8078MissingThemeEngine f(Salix::AppStateType::Launch,Salix::TimerType::SDL,30); REQUIRE(f.initialized); CHECK(f.engine.get_renderer()!=nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_renderer()!=nullptr.
    TEST_CASE("batch8078 missing default theme accepts high fps options configuration") { Batch8078MissingThemeEngine f(Salix::AppStateType::Options,Salix::TimerType::SDL,144); REQUIRE(f.initialized); CHECK(f.engine.get_renderer()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Options.
    TEST_CASE("batch8078 missing default theme launch can switch to options") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.switch_state(Salix::AppStateType::Options); CHECK(f.engine.get_mode()==Salix::EngineMode::Options); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Launch.
    TEST_CASE("batch8078 missing default theme options can switch back to launch") { Batch8078MissingThemeEngine f(Salix::AppStateType::Options); REQUIRE(f.initialized); f.engine.switch_state(Salix::AppStateType::Launch); CHECK(f.engine.get_mode()==Salix::EngineMode::Launch); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_renderer()==nullptr.
    TEST_CASE("batch8078 missing default theme explicit shutdown clears renderer") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.shutdown(); f.initialized=false; CHECK(f.engine.get_renderer()==nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_time_scale()==doctest::Approx(0.8078f).
    TEST_CASE("batch8078 missing default theme preserves explicit fractional time scale") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.set_time_scale(0.8078f); CHECK(f.engine.get_time_scale()==doctest::Approx(0.8078f)); }
}

TEST_SUITE("Salix::core::EngineBatch8178") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.is_running().
    TEST_CASE("batch8178 missing theme launch remains running after init") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); CHECK(f.engine.is_running()); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Options.
    TEST_CASE("batch8178 missing theme options reports options mode") { Batch8078MissingThemeEngine f(Salix::AppStateType::Options); REQUIRE(f.initialized); CHECK(f.engine.get_mode()==Salix::EngineMode::Options); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_renderer()!=nullptr.
    TEST_CASE("batch8178 missing theme launch exposes renderer") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); CHECK(f.engine.get_renderer()!=nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_event_manager()!=nullptr.
    TEST_CASE("batch8178 missing theme launch exposes event manager") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); CHECK(f.engine.get_event_manager()!=nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_time_scale()==doctest::Approx(0.0f).
    TEST_CASE("batch8178 missing theme launch accepts zero time scale") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.set_time_scale(0.0f); CHECK(f.engine.get_time_scale()==doctest::Approx(0.0f)); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_time_scale()==doctest::Approx(-0.8178f).
    TEST_CASE("batch8178 missing theme launch accepts negative time scale") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.set_time_scale(-0.8178f); CHECK(f.engine.get_time_scale()==doctest::Approx(-0.8178f)); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Launch.
    TEST_CASE("batch8178 missing theme launch options launch roundtrip") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.switch_state(Salix::AppStateType::Options); f.engine.switch_state(Salix::AppStateType::Launch); CHECK(f.engine.get_mode()==Salix::EngineMode::Launch); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): f.engine.is_running().
    TEST_CASE("batch8178 missing theme explicit stop remains stopped") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.is_running(false); CHECK_FALSE(f.engine.is_running()); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_event_manager()==nullptr.
    TEST_CASE("batch8178 missing theme explicit shutdown clears event manager") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.shutdown(); f.initialized=false; CHECK(f.engine.get_event_manager()==nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): f.engine.get_asset_manager()==nullptr.
    TEST_CASE("batch8178 missing theme explicit shutdown clears asset manager") { Batch8078MissingThemeEngine f; REQUIRE(f.initialized); f.engine.shutdown(); f.initialized=false; CHECK(f.engine.get_asset_manager()==nullptr); }
}

namespace {
struct Batch8278DllOverride {
    std::filesystem::path directory;
    std::filesystem::path target;
    std::filesystem::path backup;
    bool ready=false;

    Batch8278DllOverride(const std::string& target_name, const std::string& replacement_name = {}) {
        char* raw_base = SDL_GetBasePath();
        directory = raw_base ? std::filesystem::path(raw_base) : std::filesystem::current_path();
        if (raw_base) SDL_free(raw_base);
        target = directory / target_name;
        backup = target;
        backup += ".batch8278_backup";

        std::error_code ec;
        if (!std::filesystem::exists(target) && std::filesystem::exists(backup)) {
            std::filesystem::rename(backup, target, ec);
            if (ec) return;
        }
        ec.clear();
        std::filesystem::remove(backup, ec);
        ec.clear();
        if (!std::filesystem::exists(target)) return;
        std::filesystem::rename(target, backup, ec);
        if (ec) return;

        if (!replacement_name.empty()) {
            const auto replacement = directory / replacement_name;
            if (!std::filesystem::is_regular_file(replacement)) {
                std::filesystem::rename(backup, target, ec);
                return;
            }
            ec.clear();
            std::filesystem::copy_file(replacement, target, std::filesystem::copy_options::overwrite_existing, ec);
            if (ec) {
                ec.clear();
                std::filesystem::rename(backup, target, ec);
                return;
            }
        }
        ready=true;
    }

    ~Batch8278DllOverride() {
        if (!ready) return;
        std::error_code ec;
        if (std::filesystem::exists(target)) std::filesystem::remove(target, ec);
        ec.clear();
        if (std::filesystem::exists(backup)) std::filesystem::rename(backup, target, ec);
    }
};

struct Batch8278EngineDllFailure {
    Batch7678WindowsVideoGuard driver;
    Batch8278DllOverride dll;
    Salix::Engine engine;
    bool initialized=false;

    Batch8278EngineDllFailure(
        const std::string& target_name,
        const std::string& replacement_name = {},
        Salix::AppStateType state = Salix::AppStateType::Launch,
        Salix::TimerType timer = Salix::TimerType::SDL)
        : dll(target_name, replacement_name) {
        if (!dll.ready) return;
        Salix::ApplicationConfig config;
        config.renderer_type=Salix::RendererType::SDL;
        config.gui_type=Salix::GuiType::None;
        config.initial_state=state;
        config.timer_type=timer;
        config.target_fps=60;
        config.window_config.title="Batch8278 DLL Failure";
        config.window_config.width=96;
        config.window_config.height=64;
        initialized=engine.initialize(config);
    }
    ~Batch8278EngineDllFailure(){ engine.shutdown(); }
};
}

TEST_SUITE("Salix::core::EngineBatch8278") {
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): f.engine.is_running().
    TEST_CASE("batch8278 missing Game DLL reaches controlled initialization failure") { Batch8278EngineDllFailure f("Game.dll"); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK_FALSE(f.engine.is_running()); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_renderer()!=nullptr.
    TEST_CASE("batch8278 missing Game DLL still leaves initialized renderer available for cleanup") { Batch8278EngineDllFailure f("Game.dll","",Salix::AppStateType::Options); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_renderer()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): f.engine.is_running().
    TEST_CASE("batch8278 plugin substituted for Game DLL reaches missing game factory failure") { Batch8278EngineDllFailure f("Game.dll","Batch7376ScriptPlugin.dll"); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK_FALSE(f.engine.is_running()); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_asset_manager()!=nullptr.
    TEST_CASE("batch8278 plugin substituted for Game DLL preserves asset manager for cleanup") { Batch8278EngineDllFailure f("Game.dll","Batch7376ScriptPlugin.dll",Salix::AppStateType::Options,Salix::TimerType::Chrono); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_asset_manager()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): f.engine.is_running().
    TEST_CASE("batch8278 missing editor DLL reaches controlled initialization failure") { Batch8278EngineDllFailure f("SalixEditor.dll"); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK_FALSE(f.engine.is_running()); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_event_manager()!=nullptr.
    TEST_CASE("batch8278 missing editor DLL retains event manager until cleanup") { Batch8278EngineDllFailure f("SalixEditor.dll","",Salix::AppStateType::Options); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_event_manager()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): f.engine.is_running().
    TEST_CASE("batch8278 plugin substituted for editor DLL reaches missing editor factory failure") { Batch8278EngineDllFailure f("SalixEditor.dll","Batch7376ScriptPlugin.dll"); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK_FALSE(f.engine.is_running()); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_renderer()!=nullptr.
    TEST_CASE("batch8278 plugin substituted for editor DLL retains renderer until cleanup") { Batch8278EngineDllFailure f("SalixEditor.dll","Batch7376ScriptPlugin.dll",Salix::AppStateType::Options,Salix::TimerType::Chrono); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_renderer()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_event_manager()!=nullptr.
    TEST_CASE("batch8278 missing Game DLL chrono path remains controlled") { Batch8278EngineDllFailure f("Game.dll","",Salix::AppStateType::Launch,Salix::TimerType::Chrono); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_event_manager()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_asset_manager()!=nullptr.
    TEST_CASE("batch8278 missing editor DLL chrono path retains asset manager for cleanup") { Batch8278EngineDllFailure f("SalixEditor.dll","",Salix::AppStateType::Launch,Salix::TimerType::Chrono); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_asset_manager()!=nullptr); }
}

TEST_SUITE("Salix::core::EngineBatch8378") {
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK_FALSE): f.engine.is_running().
    TEST_CASE("batch8378 editor fixture without context export reaches set context failure") { Batch8278EngineDllFailure f("SalixEditor.dll","Batch8378EditorNoContextPlugin.dll"); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK_FALSE(f.engine.is_running()); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_renderer()!=nullptr.
    TEST_CASE("batch8378 editor fixture without context export retains renderer until cleanup") { Batch8278EngineDllFailure f("SalixEditor.dll","Batch8378EditorNoContextPlugin.dll",Salix::AppStateType::Options); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_renderer()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_event_manager()!=nullptr.
    TEST_CASE("batch8378 editor fixture without context export retains event manager") { Batch8278EngineDllFailure f("SalixEditor.dll","Batch8378EditorNoContextPlugin.dll",Salix::AppStateType::Launch,Salix::TimerType::Chrono); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_event_manager()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_asset_manager()!=nullptr.
    TEST_CASE("batch8378 editor fixture without context export retains asset manager") { Batch8278EngineDllFailure f("SalixEditor.dll","Batch8378EditorNoContextPlugin.dll"); REQUIRE(f.dll.ready); CHECK_FALSE(f.initialized); CHECK(f.engine.get_asset_manager()!=nullptr); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Editor.
    TEST_CASE("batch8378 missing editor DLL allows controlled editor switch with unavailable factory") { Batch8278EngineDllFailure f("SalixEditor.dll"); REQUIRE(f.dll.ready); REQUIRE_FALSE(f.initialized); CHECK_NOTHROW(f.engine.switch_state(Salix::AppStateType::Editor)); CHECK(f.engine.get_mode()==Salix::EngineMode::Editor); }
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): f.engine.get_mode()==Salix::EngineMode::Editor.
    TEST_CASE("batch8378 editor DLL without factory allows controlled editor switch with unavailable factory") { Batch8278EngineDllFailure f("SalixEditor.dll","Batch7376ScriptPlugin.dll"); REQUIRE(f.dll.ready); REQUIRE_FALSE(f.initialized); CHECK_NOTHROW(f.engine.switch_state(Salix::AppStateType::Editor)); CHECK(f.engine.get_mode()==Salix::EngineMode::Editor); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): sdl->get_sdl_renderer()!=nullptr.
    TEST_CASE("batch8378 native SDL renderer exposes nonnull renderer handle") { Batch7678NativeEngineRun f; REQUIRE(f.initialized); REQUIRE(f.engine.get_renderer()!=nullptr); auto* sdl=dynamic_cast<Salix::ISDLRendererAccess*>(f.engine.get_renderer()); REQUIRE(sdl); CHECK(sdl->get_sdl_renderer()!=nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): r->get_window()==nullptr.
    TEST_CASE("batch8378 native SDL renderer shutdown clears owned window and native handles") { Batch7678NativeEngineRun f; REQUIRE(f.initialized); auto* r=dynamic_cast<Salix::SDLRenderer*>(f.engine.get_renderer()); REQUIRE(r); REQUIRE(r->get_sdl_window()!=nullptr); r->shutdown(); CHECK(r->get_window()==nullptr); CHECK(r->get_sdl_window()==nullptr); CHECK(r->get_sdl_renderer()==nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): sdl->get_sdl_window()!=nullptr.
    TEST_CASE("batch8378 native SDL renderer exposes concrete SDL window through interface") { Batch7678NativeEngineRun f; REQUIRE(f.initialized); REQUIRE(f.engine.get_renderer()!=nullptr); auto* sdl=dynamic_cast<Salix::SDLRenderer*>(f.engine.get_renderer()); REQUIRE(sdl); CHECK(sdl->get_sdl_window()!=nullptr); }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): r->get_sdl_window()==static_cast<SDL_Window*>(r->get_window()->get_native_handle()).
    TEST_CASE("batch8378 native SDL renderer window handle matches owned window native handle") { Batch7678NativeEngineRun f; REQUIRE(f.initialized); auto* r=dynamic_cast<Salix::SDLRenderer*>(f.engine.get_renderer()); REQUIRE(r); REQUIRE(r->get_window()); CHECK(r->get_sdl_window()==static_cast<SDL_Window*>(r->get_window()->get_native_handle())); }
}


TEST_SUITE("Salix::core::EngineBatch8978") {
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_renderer() == nullptr.
    TEST_CASE("batch8978 forced TTF initialization failure reaches cleanup return") {
        Batch7678WindowsVideoGuard driver;
        Salix::Engine::set_force_ttf_init_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::Engine::set_force_ttf_init_failure_for_testing(false); }
        } reset;

        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = Salix::GuiType::None;
        config.initial_state = Salix::AppStateType::Launch;
        config.window_config.title = "Batch8978 TTF Failure";
        config.window_config.width = 96;
        config.window_config.height = 64;

        CHECK_FALSE(engine.initialize(config));
        CHECK(engine.get_renderer() == nullptr);
        engine.shutdown();
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_renderer() != nullptr.
    TEST_CASE("batch8978 forced application listener initialization failure reaches engine return") {
        Batch7678WindowsVideoGuard driver;
        Salix::Engine::set_force_application_listener_init_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::Engine::set_force_application_listener_init_failure_for_testing(false); }
        } reset;

        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = Salix::GuiType::None;
        config.initial_state = Salix::AppStateType::Launch;
        config.window_config.title = "Batch8978 Listener Failure";
        config.window_config.width = 96;
        config.window_config.height = 64;

        CHECK_FALSE(engine.initialize(config));
        CHECK(engine.get_renderer() != nullptr);
        CHECK(engine.get_event_manager() != nullptr);
        engine.shutdown();
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): engine.get_renderer() != nullptr.
    TEST_CASE("batch8978 forced GUI initialization failure reaches critical GUI return") {
        Batch7678WindowsVideoGuard driver;
        Salix::Engine::set_force_gui_init_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::Engine::set_force_gui_init_failure_for_testing(false); }
        } reset;

        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = Salix::GuiType::ImGui;
        config.initial_state = Salix::AppStateType::Launch;
        config.window_config.title = "Batch8978 GUI Failure";
        config.window_config.width = 96;
        config.window_config.height = 64;

        CHECK_FALSE(engine.initialize(config));
        CHECK(engine.get_renderer() != nullptr);
        CHECK(engine.get_event_manager() != nullptr);
        engine.shutdown();
    }
}


TEST_SUITE("Salix::core::EngineBatch9578") {
    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): run.engine.get_mode() == Salix::EngineMode::Launch.
    TEST_CASE("batch9578 initialized None state rejection preserves launch mode with game factory loaded") {
        Batch7778OpenGLEngine run;
        REQUIRE(run.initialized);
        REQUIRE(run.engine.get_mode() == Salix::EngineMode::Launch);
        auto* const input_before = run.engine.get_input_manager();
        REQUIRE(input_before != nullptr);

        CHECK_NOTHROW(run.engine.switch_state(Salix::AppStateType::None));

        CHECK(run.engine.get_mode() == Salix::EngineMode::Launch);
        CHECK(run.engine.get_input_manager() == input_before);
        CHECK(run.engine.is_running());
    }

    // QA-006 teaching: State switching rejects unsupported state and resolves the appropriate factory/context. Missing DLL/export/factory paths exercise controlled failure and retained services; a DLL branch is not evidence of working user gameplay scripts.
    // Observable (CHECK): run.engine.get_mode() == Salix::EngineMode::Launch.
    TEST_CASE("batch9578 initialized invalid state rejection preserves launch mode with game factory loaded") {
        Batch7778OpenGLEngine run;
        REQUIRE(run.initialized);
        REQUIRE(run.engine.get_mode() == Salix::EngineMode::Launch);
        auto* const input_before = run.engine.get_input_manager();
        REQUIRE(input_before != nullptr);
        const auto invalid = static_cast<Salix::AppStateType>(9578);

        CHECK_NOTHROW(run.engine.switch_state(invalid));

        CHECK(run.engine.get_mode() == Salix::EngineMode::Launch);
        CHECK(run.engine.get_input_manager() == input_before);
        CHECK(run.engine.is_running());
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK): context.theme_manager->get_active_theme() == fallback.
    TEST_CASE("batch9578 missing theme fallback becomes the active theme after successful initialization") {
        Batch8078MissingThemeEngine fixture;
        REQUIRE(fixture.initialized);

        auto context = fixture.engine.make_context();
        REQUIRE(context.theme_manager != nullptr);
        auto* const fallback = context.theme_manager->get_theme("FALLBACK THEME");
        REQUIRE(fallback != nullptr);

        CHECK(context.theme_manager->get_active_theme() == fallback);
    }

    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (REQUIRE): context.font_manager != nullptr.
    TEST_CASE("batch9578 missing theme path still initializes font manager backend") {
        Batch8078MissingThemeEngine fixture;
        REQUIRE(fixture.initialized);

        auto context = fixture.engine.make_context();
        REQUIRE(context.font_manager != nullptr);

        CHECK(context.font_manager->rebuild_font_atlas_texture());
    }
}

TEST_SUITE("CRI077h3d4b_PostFrameTransition") {
    // QA-006 teaching: Session return/stop is gated by a live authorization lease and current state; return is staged until presentation and revalidated before replacing the outgoing state. Explicit external intent is preflighted and injected storage remains distinct from project data; inspect the exact rejection or handoff check.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("Uninitialized engine cannot queue a Launcher even with an authorized lease") {
        Salix::Engine engine;engine.is_running(true);
        engine.set_mode(Salix::EngineMode::Editor);
        auto lease=engine.defer_shutdown_requests();*lease=true;
        CHECK_FALSE(engine.request_return_to_launcher(lease));
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
        CHECK(engine.is_running());CHECK(engine.get_mode()==Salix::EngineMode::Editor);
    }
    // QA-006 teaching: Initialization wires owned services only after required native capabilities and reports the specific failed stage. Fixtures isolate video-driver/config state and cleanup partially initialized resources. Test-only failure hooks do not prove native visual correctness.
    // Observable (CHECK_FALSE): engine.is_running(false).
    TEST_CASE("Native OpenGL Engine queues return and commits only after presentation") {
        struct RootGuard {std::filesystem::path previous=Salix::g_project_root_path;
            ~RootGuard(){Salix::g_project_root_path=previous;}} root_guard;
        Batch7778OpenGLEngine run;REQUIRE(run.initialized);
        auto& engine=run.engine;
        auto* gl=dynamic_cast<Salix::OpenGLRenderer*>(engine.get_renderer());REQUIRE(gl);
        auto* dummy=gl->get_active_camera();REQUIRE(dummy);
        engine.switch_state(Salix::AppStateType::Editor);
        REQUIRE(engine.get_mode()==Salix::EngineMode::Editor);
        // GUI-less guarded Editor entry has no document session. Supply a
        // synthetic lease to test Engine authorization independently.
        auto lease=engine.defer_shutdown_requests();
        auto* projects=engine.make_context().project_manager;REQUIRE(projects);
        const auto root=std::filesystem::current_path();
        Salix::g_project_root_path=root;
        projects->set_project_to_load("Retained.salixproj");
        projects->set_loaded_project_directory(root.string());
        CHECK_FALSE(engine.request_return_to_launcher(lease));
        *lease=true;
        CHECK_FALSE(engine.request_return_to_launcher(std::make_shared<bool>(true)));
        CHECK_FALSE(engine.request_return_to_launcher({}));
        REQUIRE(engine.request_return_to_launcher(lease));
        CHECK(engine.return_to_launcher_pending_for_testing());
        CHECK_FALSE(engine.request_return_to_launcher(lease));
        engine.switch_state(Salix::AppStateType::Launch);
        CHECK(engine.get_mode()==Salix::EngineMode::Editor);
        CHECK(projects->get_project_to_load()=="Retained.salixproj");
        CHECK(Salix::g_project_root_path==root);
        engine.present_frame_for_testing();
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
        CHECK(engine.get_mode()==Salix::EngineMode::Launch);
        CHECK(engine.is_running());CHECK(gl->get_active_camera()==dummy);
        CHECK(SDL_GL_GetCurrentContext()==gl->get_sdl_gl_context());
        CHECK(projects->get_project_to_load().empty());
        CHECK(projects->get_loaded_project_directory().empty());
        CHECK(Salix::g_project_root_path.empty());
        CHECK(std::filesystem::current_path()==root);
        // The caller may still hold a copy of the old lease: it must
        // no longer intercept the new session's stop requests.
        CHECK_FALSE(engine.is_running(false));
    }
    // QA-006 teaching: Session return/stop is gated by a live authorization lease and current state; return is staged until presentation and revalidated before replacing the outgoing state. Explicit external intent is preflighted and injected storage remains distinct from project data; inspect the exact rejection or handoff check.
    // Observable (CHECK_FALSE): engine.get_event_manager()->is_queue_empty().
    TEST_CASE("Revoked and cancelled leases never replace the retained state") {
        Batch7778OpenGLEngine run;REQUIRE(run.initialized);
        auto& engine=run.engine;
        engine.switch_state(Salix::AppStateType::Editor);
        REQUIRE(engine.get_mode()==Salix::EngineMode::Editor);
        auto lease=engine.defer_shutdown_requests();*lease=true;
        REQUIRE(engine.request_return_to_launcher(lease));
        *lease=false;
        engine.present_frame_for_testing();
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
        CHECK(engine.get_mode()==Salix::EngineMode::Editor);
        CHECK(engine.is_running(false));CHECK(*lease);
        REQUIRE(engine.request_return_to_launcher(lease));
        lease.reset();
        auto replacement=engine.defer_shutdown_requests();*replacement=true;
        engine.present_frame_for_testing();
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
        CHECK(engine.get_mode()==Salix::EngineMode::Editor);
        CHECK(engine.is_running());
        REQUIRE(engine.request_return_to_launcher(replacement));
        // A late event invalidates the pending transition until re-evaluated.
        engine.get_event_manager()->dispatch(Salix::WindowCloseEvent{});
        engine.present_frame_for_testing();
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
        CHECK(engine.get_mode()==Salix::EngineMode::Editor);
        CHECK_FALSE(engine.get_event_manager()->is_queue_empty());
        CHECK_FALSE(*replacement);
        engine.get_event_manager()->process_queue();
        CHECK(engine.is_running());CHECK(*replacement);
    }
}

TEST_SUITE("CRI078b1a_StoragePaths") {
    // QA-006 teaching: Session return/stop is gated by a live authorization lease and current state; return is staged until presentation and revalidated before replacing the outgoing state. Explicit external intent is preflighted and injected storage remains distinct from project data; inspect the exact rejection or handoff check.
    // Observable (CHECK): projects->user_storage_paths().preferences_directory==paths.preferences_directory.
    TEST_CASE("Native Engine forwards injected storage policy to its owned ProjectManager") {
        Batch7778EngineRepoGuard cwd;
        Batch7778EngineVideoGuard video;
        const auto root=std::filesystem::temp_directory_path()/("Salix Engine Storage "+
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        REQUIRE(std::filesystem::create_directory(root));
        struct RemoveRoot {std::filesystem::path root;~RemoveRoot(){
            std::error_code ec;std::filesystem::remove(root,ec);
        }} remove_root{root};
        const auto paths=Salix::derive_user_storage_paths(root/L"Injected Documents",root/L"Injected Local");
        Salix::Engine engine(paths);
        struct Shutdown { Salix::Engine& engine; ~Shutdown() { engine.shutdown(); } } shutdown{engine};
        Salix::ApplicationConfig config;
        config.renderer_type=Salix::RendererType::OpenGL;
        config.gui_type=Salix::GuiType::None;
        config.initial_state=Salix::AppStateType::Launch;
        config.window_config.title="CRI078b1a Storage";
        config.window_config.width=128;
        config.window_config.height=96;
        REQUIRE(engine.initialize(config));
        auto* projects=engine.make_context().project_manager;
        REQUIRE(projects);
        CHECK(projects->user_storage_paths().preferences_directory==paths.preferences_directory);
        CHECK(projects->user_storage_paths().projects_directory==paths.projects_directory);
        CHECK(projects->user_storage_paths().cache_directory==paths.cache_directory);
        CHECK(projects->editor_project_browse_directory()==".");
        CHECK(projects->get_project_to_load().empty());
        CHECK(std::filesystem::is_empty(root));
    }
}

TEST_SUITE("CRI078c4_Engine") {
    // QA-006 teaching: Session return/stop is gated by a live authorization lease and current state; return is staged until presentation and revalidated before replacing the outgoing state. Explicit external intent is preflighted and injected storage remains distinct from project data; inspect the exact rejection or handoff check.
    // Observable (CHECK): engine.current_state_for_testing()==nullptr.
    TEST_CASE("Explicit external Realm launch refuses non-editor host modes before initialization") {
        Salix::Engine engine;
        Salix::ApplicationConfig config;
        config.initial_state=Salix::AppStateType::Game;
        CHECK_FALSE(engine.initialize(config,"missing.realm"));
        CHECK(engine.current_state_for_testing()==nullptr);
        config.initial_state=Salix::AppStateType::Launch;
        config.renderer_type=Salix::RendererType::SDL;
        CHECK_FALSE(engine.initialize(config,"missing.realm"));
        CHECK(engine.current_state_for_testing()==nullptr);
    }
}
