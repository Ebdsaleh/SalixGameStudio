#include <doctest.h>
#include <Salix/core/ITimer.h>
#include <Tests/SalixEngine/mocking/core/MockITimer.h>
#include <chrono>
#include <memory>

namespace {
// Fixture: a concrete ITimer implementing only required callbacks. Intentionally
// inherits default zero sleep duration, so virtual fallback is tested without waiting.
class Batch1347DefaultSleepTimer : public Salix::ITimer {
public:
    void set_target_fps(int fps) override { target_fps = fps; }
    void tick_start() override { ++start_calls; }
    void tick_end() override { ++end_calls; }
    float get_delta_time() const override { return delta_time; }

    int target_fps = 0;
    int start_calls = 0;
    int end_calls = 0;
    float delta_time = 0.0f;
};
}

// Test contract: ITimer defines the frame-timing protocol; its tests use isolated concrete mocks and never sleep or wait for actual wall time. The interface transports values, while policy validation belongs to its implementation.
TEST_SUITE("Salix::core::ITimerBatch1347") {
    // Why: A timer that does not override calculate_sleep_duration returns zero milliseconds, so callers have a deterministic base fallback.
    TEST_CASE("timer interface default sleep duration is zero milliseconds") {
        Batch1347DefaultSleepTimer timer;
        Salix::ITimer* interface_ptr = &timer;
        CHECK(interface_ptr->calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // Why: Call set_target_fps through ITimer* and inspect the concrete mock to prove virtual dispatch and exact target propagation.
    TEST_CASE("timer interface dispatches target FPS through base pointer") {
        MockITimer timer;
        Salix::ITimer* interface_ptr = &timer;
        interface_ptr->set_target_fps(60);
        CHECK(timer.target_fps == 60);
        CHECK(timer.set_target_fps_calls == 1);
    }

    // Why: An uncapped zero target is conveyed untouched; ITimer itself must not silently substitute a nominal refresh rate.
    TEST_CASE("timer interface preserves uncapped zero target FPS") {
        MockITimer timer;
        Salix::ITimer* interface_ptr = &timer;
        interface_ptr->set_target_fps(0);
        CHECK(timer.target_fps == 0);
    }

    // Why: Each tick_start invocation is delivered exactly once; the timer must not issue an implicit tick_end.
    TEST_CASE("timer interface dispatches frame start exactly once per call") {
        MockITimer timer;
        Salix::ITimer* interface_ptr = &timer;
        interface_ptr->tick_start();
        interface_ptr->tick_start();
        CHECK(timer.tick_start_calls == 2);
        CHECK(timer.tick_end_calls == 0);
    }

    // Why: tick_end remains callable independently; frame accounting is the implementing timer's responsibility.
    TEST_CASE("timer interface dispatches frame end independently from frame start") {
        MockITimer timer;
        Salix::ITimer* interface_ptr = &timer;
        interface_ptr->tick_end();
        CHECK(timer.tick_end_calls == 1);
        CHECK(timer.tick_start_calls == 0);
    }

    // Why: get_delta_time preserves the stored fractional seconds; no implicit millisecond conversion belongs in the interface.
    TEST_CASE("timer interface exposes mock delta time without conversion") {
        MockITimer timer;
        timer.delta_time = 0.0166667f;
        Salix::ITimer* interface_ptr = &timer;
        CHECK(interface_ptr->get_delta_time() == doctest::Approx(0.0166667f));
    }

    // Why: A mock override can return 8.25 ms with full fractional precision; callers should not truncate to an integer.
    TEST_CASE("timer sleep duration override preserves fractional milliseconds") {
        MockITimer timer;
        timer.sleep_duration = std::chrono::duration<float, std::milli>(8.25f);
        Salix::ITimer* interface_ptr = &timer;
        CHECK(interface_ptr->calculate_sleep_duration().count() == doctest::Approx(8.25f));
        CHECK(timer.sleep_duration_calls == 1);
    }

    // Why: Changing target FPS twice does not start or end frames; configuration and lifecycle callbacks are independent.
    TEST_CASE("timer target changes do not implicitly tick frame lifecycle") {
        MockITimer timer;
        Salix::ITimer* interface_ptr = &timer;
        interface_ptr->set_target_fps(144);
        interface_ptr->set_target_fps(30);
        CHECK(timer.target_fps == 30);
        CHECK(timer.set_target_fps_calls == 2);
        CHECK(timer.tick_start_calls == 0);
        CHECK(timer.tick_end_calls == 0);
    }

    // Why: Two separate timer objects track frame starts and ends independently, avoiding accidental shared counters.
    TEST_CASE("two timer implementations maintain independent frame accounting") {
        MockITimer first;
        MockITimer second;
        Salix::ITimer* a = &first;
        Salix::ITimer* b = &second;
        a->tick_start();
        a->tick_end();
        b->tick_start();
        CHECK(first.tick_start_calls == 1);
        CHECK(first.tick_end_calls == 1);
        CHECK(second.tick_start_calls == 1);
        CHECK(second.tick_end_calls == 0);
    }

    // Why: Deleting through ITimer* must dispatch the concrete destructor and preserve the last readable delta before teardown.
    TEST_CASE("timer interface supports polymorphic destruction") {
        std::unique_ptr<Salix::ITimer> timer = std::make_unique<MockITimer>();
        REQUIRE(timer != nullptr);
        timer->set_target_fps(120);
        timer->tick_start();
        CHECK(timer->get_delta_time() == doctest::Approx(0.0f));
    }
}

TEST_SUITE("Salix::core::ITimerBatch6447") {
    // Why: A negative FPS request is transported literally by the mock; this is a transport contract, not approval of that rate.
    TEST_CASE("batch6447 negative target FPS is transported exactly through interface") {
        MockITimer timer;
        Salix::ITimer& interface = timer;
        interface.set_target_fps(-6447);
        CHECK(timer.target_fps == -6447);
        CHECK(timer.set_target_fps_calls == 1);
    }

    // Why: Two calls to set_target_fps increment the mock call counter even if an earlier value was valid.
    TEST_CASE("batch6447 repeated target assignment increments call count") {
        MockITimer timer;
        Salix::ITimer& interface = timer;
        interface.set_target_fps(60);
        interface.set_target_fps(60);
        CHECK(timer.target_fps == 60);
        CHECK(timer.set_target_fps_calls == 2);
    }

    // Why: The mock exposes out-of-order end/start callbacks without imposing a hidden ordering rule in the abstract interface.
    TEST_CASE("batch6447 frame end may precede frame start in mock accounting") {
        MockITimer timer;
        Salix::ITimer& interface = timer;
        interface.tick_end();
        interface.tick_start();
        CHECK(timer.tick_end_calls == 1);
        CHECK(timer.tick_start_calls == 1);
    }

    // Why: Repeated frame pairs keep start and end counters distinct rather than collapsing them into one tick count.
    TEST_CASE("batch6447 multiple frame pairs preserve independent start and end counts") {
        MockITimer timer;
        Salix::ITimer& interface = timer;
        interface.tick_start();
        interface.tick_end();
        interface.tick_start();
        interface.tick_end();
        CHECK(timer.tick_start_calls == 2);
        CHECK(timer.tick_end_calls == 2);
    }

    // Why: A negative diagnostic delta is returned unchanged; a production timer may validate separately.
    TEST_CASE("batch6447 negative delta value is exposed without normalization") {
        MockITimer timer;
        timer.delta_time = -6.447f;
        Salix::ITimer& interface = timer;
        CHECK(interface.get_delta_time() == doctest::Approx(-6.447f));
    }

    // Why: The sleep-duration override transports a negative diagnostic value to test the virtual interface boundary.
    TEST_CASE("batch6447 negative sleep duration override is transported exactly") {
        MockITimer timer;
        timer.sleep_duration = std::chrono::duration<float, std::milli>(-6.447f);
        Salix::ITimer& interface = timer;
        CHECK(interface.calculate_sleep_duration().count() == doctest::Approx(-6.447f));
        CHECK(timer.sleep_duration_calls == 1);
    }

    // Why: Two duration queries each dispatch to the override while preserving the configured fractional result.
    TEST_CASE("batch6447 repeated sleep queries increment accounting without changing value") {
        MockITimer timer;
        timer.sleep_duration = std::chrono::duration<float, std::milli>(4.25f);
        Salix::ITimer& interface = timer;
        CHECK(interface.calculate_sleep_duration().count() == doctest::Approx(4.25f));
        CHECK(interface.calculate_sleep_duration().count() == doctest::Approx(4.25f));
        CHECK(timer.sleep_duration_calls == 2);
    }

    // Why: After explicit lifecycle calls, an implementation using the base sleep method still returns zero.
    TEST_CASE("batch6447 default sleep implementation remains zero after lifecycle calls") {
        Batch1347DefaultSleepTimer timer;
        Salix::ITimer& interface = timer;
        interface.tick_start();
        interface.tick_end();
        CHECK(interface.calculate_sleep_duration().count() == doctest::Approx(0.0f));
        CHECK(timer.start_calls == 1);
        CHECK(timer.end_calls == 1);
    }

    // Why: Changing target FPS does not rewrite a mock's independent sleep-duration override.
    TEST_CASE("batch6447 target assignment does not alter configured mock sleep duration") {
        MockITimer timer;
        timer.sleep_duration = std::chrono::duration<float, std::milli>(8.5f);
        timer.set_target_fps(120);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(8.5f));
    }

    // Why: Polymorphic ownership retains configured delta until object destruction; no slicing of the concrete timer occurs.
    TEST_CASE("batch6447 polymorphic timer ownership preserves configured delta") {
        auto concrete = std::make_unique<MockITimer>();
        concrete->delta_time = 0.6447f;
        std::unique_ptr<Salix::ITimer> timer = std::move(concrete);
        CHECK(timer->get_delta_time() == doctest::Approx(0.6447f));
    }
}
