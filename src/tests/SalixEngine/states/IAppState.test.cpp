// QA-006 teaching: IAppState describes Engine-to-state enter/update/render/exit calls; MockIAppState records calls without an Editor or Game DLL.
// The InitContext and IRenderer* pointers recorded by the fake are borrowed; the fixture does not extend either dependency lifetime.
#include <doctest.h>
#include <Salix/states/IAppState.h>
#include <Salix/core/InitContext.h>
#include <Tests/SalixEngine/mocking/states/MockIAppState.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <memory>

TEST_SUITE("Salix::states::IAppStateBatch1547") {
    // QA-006 teaching: New mock states must begin with zero lifecycle counters, proving there is no hidden entry/render work in construction.
    TEST_CASE("app state starts with no lifecycle calls recorded") {
        MockIAppState state;
        CHECK(state.enter_calls == 0);
        CHECK(state.exit_calls == 0);
        CHECK(state.update_calls == 0);
        CHECK(state.render_calls == 0);
    }

    // QA-006 teaching: on_enter carries the exact initialization context reference so a state can access the intended engine services.
    TEST_CASE("app state enter dispatch receives exact initialization context") {
        MockIAppState state;
        Salix::InitContext context{};
        Salix::IAppState* base = &state;
        base->on_enter(context);
        CHECK(state.enter_calls == 1);
        CHECK(state.last_context == &context);
    }

    // QA-006 teaching: Exit is an independently dispatched hook and must be observable without implying a render or update.
    TEST_CASE("app state exit dispatch remains independently observable") {
        MockIAppState state;
        Salix::IAppState* base = &state;
        base->on_exit();
        base->on_exit();
        CHECK(state.exit_calls == 2);
        CHECK(state.enter_calls == 0);
    }

    // QA-006 teaching: A positive delta is forwarded unchanged through the virtual update boundary.
    TEST_CASE("app state update forwards positive delta time exactly") {
        MockIAppState state;
        Salix::IAppState* base = &state;
        base->update(0.016f);
        CHECK(state.update_calls == 1);
        CHECK(state.last_delta_time == doctest::Approx(0.016f));
    }

    // QA-006 teaching: Zero delta is legitimate at this transport layer and must not be replaced with a guessed frame time.
    TEST_CASE("app state update forwards zero delta time without substitution") {
        MockIAppState state;
        Salix::IAppState* base = &state;
        base->update(0.0f);
        CHECK(state.last_delta_time == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Negative delta can be captured for validation tests, although real engine schedulers may reject it.
    TEST_CASE("app state update forwards negative delta for explicit edge testing") {
        MockIAppState state;
        state.update(-1.0f);
        CHECK(state.update_calls == 1);
        CHECK(state.last_delta_time == doctest::Approx(-1.0f));
    }

    // QA-006 teaching: render receives the exact IRenderer pointer rather than owning or cloning a renderer.
    TEST_CASE("app state render forwards exact renderer pointer") {
        MockIAppState state;
        MockIRenderer renderer;
        Salix::IAppState* base = &state;
        base->render(&renderer);
        CHECK(state.render_calls == 1);
        CHECK(state.last_renderer == &renderer);
    }

    // QA-006 teaching: Null renderer is a representable isolated fake argument, not proof every concrete state renders without one.
    TEST_CASE("app state render accepts null renderer in isolated state contract") {
        MockIAppState state;
        Salix::IAppState* base = &state;
        base->render(nullptr);
        CHECK(state.render_calls == 1);
        CHECK(state.last_renderer == nullptr);
    }

    // QA-006 teaching: Enter/update/render/exit counts remain distinct through a complete sequence to expose missing or duplicate dispatch.
    TEST_CASE("app state complete lifecycle preserves independent call accounting") {
        MockIAppState state;
        Salix::InitContext context{};
        MockIRenderer renderer;
        Salix::IAppState* base = &state;
        base->on_enter(context);
        base->update(0.5f);
        base->render(&renderer);
        base->on_exit();
        CHECK(state.enter_calls == 1);
        CHECK(state.update_calls == 1);
        CHECK(state.render_calls == 1);
        CHECK(state.exit_calls == 1);
        CHECK(state.last_context == &context);
        CHECK(state.last_renderer == &renderer);
    }

    // QA-006 teaching: States must be safely destroyed by an IAppState owner through its virtual destructor.
    TEST_CASE("app state interface supports polymorphic destruction") {
        std::unique_ptr<Salix::IAppState> state = std::make_unique<MockIAppState>();
        REQUIRE(state != nullptr);
        state->update(1.0f);
        state->render(nullptr);
    }
}

TEST_SUITE("Salix::states::IAppStateBatch6647") {
    // QA-006 teaching: Repeated on_enter calls should retain the most recent borrowed context pointer and explicit call count.
    TEST_CASE("batch6647 repeated enter calls keep latest context pointer") {
        MockIAppState state;
        Salix::InitContext first{};
        Salix::InitContext second{};
        state.on_enter(first);
        state.on_enter(second);
        CHECK(state.enter_calls == 2);
        CHECK(state.last_context == &second);
    }

    // QA-006 teaching: Repeated updates store the latest time delta and increment accounting rather than accumulating values.
    TEST_CASE("batch6647 repeated updates keep latest delta and call count") {
        MockIAppState state;
        state.update(1.0f);
        state.update(-6.647f);
        CHECK(state.update_calls == 2);
        CHECK(state.last_delta_time == doctest::Approx(-6.647f));
    }

    // QA-006 teaching: Repeated renders replace the last renderer pointer with the newest supplied instance.
    TEST_CASE("batch6647 repeated renders keep latest renderer pointer") {
        MockIAppState state;
        MockIRenderer first;
        MockIRenderer second;
        state.render(&first);
        state.render(&second);
        CHECK(state.render_calls == 2);
        CHECK(state.last_renderer == &second);
    }

    // QA-006 teaching: Transitioning from a real renderer pointer to null must be recorded, not ignored as stale context.
    TEST_CASE("batch6647 renderer may transition from nonnull to null") {
        MockIAppState state;
        MockIRenderer renderer;
        state.render(&renderer);
        REQUIRE(state.last_renderer == &renderer);
        state.render(nullptr);
        CHECK(state.last_renderer == nullptr);
        CHECK(state.render_calls == 2);
    }

    // QA-006 teaching: Rendering null before any enter must not invent a previously unseen InitContext.
    TEST_CASE("batch6647 null render before enter does not create context pointer") {
        MockIAppState state;
        state.render(nullptr);
        CHECK(state.last_context == nullptr);
        CHECK(state.last_renderer == nullptr);
        CHECK(state.render_calls == 1);
        CHECK(state.enter_calls == 0);
    }

    // QA-006 teaching: Exit calls are counted but do not silently erase the last recorded context identity.
    TEST_CASE("batch6647 exit calls do not clear last context observation") {
        MockIAppState state;
        Salix::InitContext context{};
        state.on_enter(context);
        state.on_exit();
        CHECK(state.last_context == &context);
        CHECK(state.exit_calls == 1);
    }

    // QA-006 teaching: Exit is independent of the last delta and should not rewrite the most recent update value.
    TEST_CASE("batch6647 exit calls do not rewrite last delta observation") {
        MockIAppState state;
        state.update(6.647f);
        state.on_exit();
        CHECK(state.last_delta_time == doctest::Approx(6.647f));
        CHECK(state.exit_calls == 1);
    }

    // QA-006 teaching: Update calls should not change the renderer pointer recorded by the last render.
    TEST_CASE("batch6647 update calls do not rewrite last renderer pointer") {
        MockIAppState state;
        MockIRenderer renderer;
        state.render(&renderer);
        state.update(0.25f);
        CHECK(state.last_renderer == &renderer);
        CHECK(state.last_delta_time == doctest::Approx(0.25f));
    }

    // QA-006 teaching: Separate state mocks track lifecycle independently and must not share counters or borrowed pointers.
    TEST_CASE("batch6647 two app states maintain completely independent lifecycle accounting") {
        MockIAppState first;
        MockIAppState second;
        Salix::InitContext context{};
        first.on_enter(context);
        first.update(1.0f);
        second.on_exit();
        CHECK(first.enter_calls == 1);
        CHECK(first.update_calls == 1);
        CHECK(first.exit_calls == 0);
        CHECK(second.enter_calls == 0);
        CHECK(second.update_calls == 0);
        CHECK(second.exit_calls == 1);
    }

    // QA-006 teaching: Polymorphic calls through IAppState must preserve latest context, renderer and accounting before cleanup.
    TEST_CASE("batch6647 polymorphic ownership preserves exact lifecycle observations") {
        auto concrete = std::make_unique<MockIAppState>();
        MockIAppState* raw = concrete.get();
        std::unique_ptr<Salix::IAppState> state = std::move(concrete);
        Salix::InitContext context{};
        state->on_enter(context);
        state->update(0.6647f);
        state->render(nullptr);
        CHECK(raw->last_context == &context);
        CHECK(raw->last_delta_time == doctest::Approx(0.6647f));
        CHECK(raw->render_calls == 1);
    }
}
