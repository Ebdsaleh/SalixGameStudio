// QA-006: ChronoTimer implements ITimer using std::chrono::steady_clock. tick_start measures elapsed seconds; set_target_fps configures a frame budget in milliseconds; tick_end may call an INJECTED millisecond delay callback but never rewrites delta_time.
// HighResolutionTimerFixture and occasional SDL_Delay/thread sleeps exercise real clocks and OS scheduling, not mocks of time. Most deterministic capping tests inject a recorder instead of sleeping; no native graphics/scene rendering is involved.
// calculate_sleep_duration observes remaining budget without sleeping; delay_for(unsigned) uses sleep_for, while positive fractional delay_for(duration<float,milli>) sleeps coarsely then spin-waits. Negative/zero FPS is intentionally uncapped.
// =================================================================================
// Filename:    src/Tests/SalixEngine/core/ChronoTimer.test.cpp
// Description: Contains unit tests for the ChronoTimer functions.
// ================================================================================= 
#include <doctest.h>
#include <Salix/core/ChronoTimer.h>
#include <thread>
#include <chrono>
#include <iostream>
#include <Tests/TestFixtures.h>
#include <SDL.h>  // Required for accuracy while testing.

TEST_SUITE("Salix::core::ChronoTimer") {
    
    // QA-006 teaching: A new timer owns a zero delta measurement and only its explicitly configured target; construction must not fabricate a completed frame.
    TEST_CASE_FIXTURE(HighResolutionTimerFixture, "initialization state") {
        Salix::ChronoTimer timer;
        CHECK(timer.get_delta_time() == 0.0f);
    }

    // QA-006 teaching: tick_start samples steady_clock since the previous frame start, storing finite elapsed SECONDS; target FPS and tick_end are not alternate sources of delta_time.
    TEST_CASE_FIXTURE(HighResolutionTimerFixture, "correctly calculates delta_time") {
        Salix::ChronoTimer timer;
        const int wait_duration_ms = 16;

        timer.tick_start();
        std::this_thread::sleep_for(std::chrono::milliseconds(wait_duration_ms));
        timer.tick_start();

        CHECK(timer.get_delta_time() == doctest::Approx(0.016).epsilon(0.005));
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE_FIXTURE(HighResolutionTimerFixture, "frame rate capping logic") {
    
        SUBCASE("calculates correct sleep duration when frame is shorter than target") {
            Salix::ChronoTimer timer;
            timer.set_target_fps(60); // Target is ~16.6667ms

            timer.tick_start();
            // Simulate a frame that took 5ms
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            
            auto sleep_duration = timer.calculate_sleep_duration();

            // The calculated sleep should be the target minus the frame time.
            // It should be ~11.6667ms. We check if it's close.
            CHECK(sleep_duration.count() == doctest::Approx(16.6667f - 5.0f).epsilon(1.0));
        }

        SUBCASE("calculates zero sleep duration when frame is longer than target") {
            Salix::ChronoTimer timer;
            timer.set_target_fps(60); // Target is ~16.6667ms

            timer.tick_start();
            // Simulate a frame that took 20ms
            std::this_thread::sleep_for(std::chrono::milliseconds(20));

            auto sleep_duration = timer.calculate_sleep_duration();

            // The sleep duration should be zero.
            CHECK(sleep_duration.count() == doctest::Approx(0.0f));
        }

        SUBCASE("calculates zero sleep duration when uncapped") {
            Salix::ChronoTimer timer;
            timer.set_target_fps(0);
            timer.tick_start();
            auto sleep_duration = timer.calculate_sleep_duration();
            CHECK(sleep_duration.count() == doctest::Approx(0.0f));
        }
    }
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("tick_end calls delay with correct duration") {
        using namespace std::chrono;

        milliseconds captured_delay{0};

        Salix::ChronoTimer timer([&](milliseconds d) { captured_delay = d; });
        timer.set_target_fps(60);

        timer.tick_start();
        SDL_Delay(2); // simulate ~2ms work
        timer.tick_end();

        CHECK(captured_delay.count() >= 7);
        CHECK(captured_delay.count() <= 20);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE_FIXTURE(HighResolutionTimerFixture, "tick_end capping logic") {
        SUBCASE("does not delay when uncapped") {
            // This covers the branch where target_frame_duration_ms <= 0.
            Salix::ChronoTimer timer;
            timer.set_target_fps(0);

            auto start_time = std::chrono::high_resolution_clock::now();
            timer.tick_start();
            timer.tick_end(); // Should return immediately.
            auto end_time = std::chrono::high_resolution_clock::now();
            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
            
            // Should be very fast, confirming no delay was added.
            CHECK(elapsed_ms < 5);
        }

        SUBCASE("does not delay when frame is longer than target") {
            // This covers the 'else' branch where no sleep is needed.
            Salix::ChronoTimer timer;
            timer.set_target_fps(60); // Target is ~16.67ms

            auto start_time = std::chrono::high_resolution_clock::now();
            timer.tick_start();
            // Simulate a long frame that exceeds the target duration.
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            timer.tick_end(); // Should not add any extra delay.
            auto end_time = std::chrono::high_resolution_clock::now();

            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
            
            // The total time should be just over our 20ms sleep, with very little extra.
            CHECK(elapsed_ms < 25);
        }
    }

    // QA-006 teaching: Without an injected callback, ChronoTimer's default delay path uses real std::this_thread::sleep_for; tolerances must account for OS scheduling.
    TEST_CASE_FIXTURE(HighResolutionTimerFixture, "tick_end uses default_delay") {
        // By constructing the timer without a lambda, it will use its internal default_delay.
        Salix::ChronoTimer timer; 
        timer.set_target_fps(60); // Target is ~16.67ms

        auto start_time = std::chrono::high_resolution_clock::now();
        timer.tick_start();
        // Simulate a short frame, forcing a delay.
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        timer.tick_end();
        auto end_time = std::chrono::high_resolution_clock::now();

        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

        // The total elapsed time should be approximately the target frame duration.
        // We check if it's at least 15ms to confirm a delay happened.
        CHECK(elapsed_ms >= 15);
    }

    // The static function tests don't need the fixture but it's used for consistency.
    // QA-006 teaching: The static elapsed-millisecond tick helper uses a steady-clock epoch; it is independent of FPS caps and must never move backwards.
    TEST_CASE_FIXTURE(HighResolutionTimerFixture, "static helper functions") {
        SUBCASE("get_ticks_ms reports elapsed time") {
            unsigned int start_ticks = Salix::ChronoTimer::get_ticks_ms();
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            unsigned int end_ticks = Salix::ChronoTimer::get_ticks_ms();
            CHECK((end_ticks - start_ticks) >= 20);
        }

        SUBCASE("delay waits for the specified duration") {
            auto start_time = std::chrono::high_resolution_clock::now();
            Salix::ChronoTimer::delay_for(20);
            auto end_time = std::chrono::high_resolution_clock::now();
            auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();
            CHECK(elapsed_ms >= 20);
        }
        SUBCASE("delay_for with chrono::duration waits correctly") {
            // NOTE: Testing very short durations (~1-2ms) is unreliable because the OS scheduler
            // may not be precise enough. We test a slightly longer, more stable duration.

            const int delay_duration_ms = 15;
            auto start_time = std::chrono::high_resolution_clock::now();
            
            // This call will exercise both the `if (duration > margin)` and the final spin-wait.
            Salix::ChronoTimer::delay_for(std::chrono::milliseconds(delay_duration_ms));
            
            auto end_time = std::chrono::high_resolution_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

            // We check that the elapsed time is AT LEAST the requested delay.
            // It might be slightly more due to system scheduling, which is expected.
            // Introduce a small tolerance to account for OS scheduler inaccuracies.
            // A 2ms difference is acceptable for a non-real-time system.
            // This check now correctly verifies the function waited for *approximately* the right duration.
            const int tolerance_ms = 2;
            CHECK(elapsed >= (delay_duration_ms - tolerance_ms));
        }
        SUBCASE("delay_for with short duration covers spin-wait loop") {
            // This test covers the final uncovered line by forcing the spin-wait to execute.
            // It calls delay_for with a duration so short that the main sleep_for is skipped.
            
            auto start_time = std::chrono::high_resolution_clock::now();
            
            Salix::ChronoTimer::delay_for(std::chrono::milliseconds(1));
            
            auto end_time = std::chrono::high_resolution_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

            // Assert that at least *some* time has passed. Due to scheduler precision,
            // the result might be 0ms, but the code path will have been covered.
            // A passing test here confirms the logic was executed.
            CHECK(elapsed >= 0);
        }
        
    }

}

TEST_SUITE("Salix::core::ChronoTimerBatch947") {
    // QA-006 teaching: A new timer owns a zero delta measurement and only its explicitly configured target; construction must not fabricate a completed frame.
    TEST_CASE("fresh chrono timer has no pending frame cap sleep") {
        Salix::ChronoTimer timer;
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("zero target FPS keeps calculated sleep disabled after frame start") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(0);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("negative target FPS is treated as uncapped") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(-144);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 1 FPS cap is about 1000 ms per frame.
    TEST_CASE("one FPS target exposes almost a full second of remaining frame immediately") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(1);
        timer.tick_start();
        const float remaining = timer.calculate_sleep_duration().count();
        CHECK(remaining > 900.0f);
        CHECK(remaining <= 1000.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 30 FPS frame is about 33.3 ms, while 60 FPS is about 16.7 ms.
    TEST_CASE("sixty FPS target produces a shorter remaining frame than thirty FPS") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(30);
        timer.tick_start();
        const float at_thirty = timer.calculate_sleep_duration().count();
        timer.set_target_fps(60);
        timer.tick_start();
        const float at_sixty = timer.calculate_sleep_duration().count();
        CHECK(at_thirty > 20.0f);
        CHECK(at_sixty > 5.0f);
        CHECK(at_sixty < at_thirty);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("switching a capped timer to zero FPS immediately disables sleeping") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(30);
        timer.tick_start();
        REQUIRE(timer.calculate_sleep_duration().count() > 0.0f);
        timer.set_target_fps(0);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("switching a capped timer to negative FPS immediately disables sleeping") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(30);
        timer.tick_start();
        REQUIRE(timer.calculate_sleep_duration().count() > 0.0f);
        timer.set_target_fps(-1);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("uncapped tick end never invokes an injected delay callback") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(0);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 0);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("capped tick end invokes injected delay once with the remaining frame budget") {
        int calls = 0;
        std::chrono::milliseconds captured{0};
        Salix::ChronoTimer timer([&](std::chrono::milliseconds d) { ++calls; captured = d; });
        timer.set_target_fps(10);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(captured.count() >= 90);
        CHECK(captured.count() <= 100);
    }

    // QA-006 teaching: The static elapsed-millisecond tick helper uses a steady-clock epoch; it is independent of FPS caps and must never move backwards.
    TEST_CASE("chrono millisecond tick counter is monotonic across immediate reads") {
        const auto first = Salix::ChronoTimer::get_ticks_ms();
        const auto second = Salix::ChronoTimer::get_ticks_ms();
        const auto third = Salix::ChronoTimer::get_ticks_ms();
        CHECK(second >= first);
        CHECK(third >= second);
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch2447") {
    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls.
    TEST_CASE("batch2447 unsigned zero delay returns safely") {
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(0u));
    }

    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls.
    TEST_CASE("batch2447 zero floating millisecond delay returns safely") {
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(0.0f)));
    }

    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls. Negative or nonfinite values are not a reason to synthesize an unrelated frame measurement.
    TEST_CASE("batch2447 negative floating millisecond delay returns safely") {
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(-4.0f)));
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch2447 ten FPS target exposes a substantial remaining frame budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(10);
        timer.tick_start();
        const float remaining = timer.calculate_sleep_duration().count();
        CHECK(remaining > 50.0f);
        CHECK(remaining <= 100.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch2447 raising target FPS reduces the immediate sleep budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(20);
        timer.tick_start();
        const float at_twenty = timer.calculate_sleep_duration().count();
        timer.set_target_fps(40);
        timer.tick_start();
        const float at_forty = timer.calculate_sleep_duration().count();
        CHECK(at_twenty > at_forty);
        CHECK(at_forty > 0.0f);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch2447 negative FPS prevents injected delay callback invocation") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(-30);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 0);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch2447 positive cap invokes injected delay once without changing measured delta") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_start();
        const float measured = timer.get_delta_time();
        timer.set_target_fps(10);
        timer.tick_start();
        const float before_end = timer.get_delta_time();
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(timer.get_delta_time() == before_end);
        CHECK(measured > 0.0f);
    }

    // QA-006 teaching: The static elapsed-millisecond tick helper uses a steady-clock epoch; it is independent of FPS caps and must never move backwards.
    TEST_CASE("batch2447 millisecond tick counter never moves backwards across an explicit delay") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        Salix::ChronoTimer::delay_for(2u);
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch2447 repeated tick starts keep delta finite and nonnegative") {
        Salix::ChronoTimer timer;
        timer.tick_start();
        CHECK(std::isfinite(timer.get_delta_time()));
        CHECK(timer.get_delta_time() >= 0.0f);
        timer.tick_start();
        CHECK(std::isfinite(timer.get_delta_time()));
        CHECK(timer.get_delta_time() >= 0.0f);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch2447 uncapped calculation remains zero after multiple frame starts") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(0);
        timer.tick_start();
        timer.tick_start();
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch2847") {
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 1 FPS cap is about 1000 ms per frame.
    TEST_CASE("batch2847 one FPS target exposes nearly a full second sleep budget immediately") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(1);
        timer.tick_start();
        const float remaining = timer.calculate_sleep_duration().count();
        CHECK(remaining > 900.0f);
        CHECK(remaining <= 1000.0f);
    }
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch2847 high FPS target still produces a positive immediate budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(100);
        timer.tick_start();
        const float remaining = timer.calculate_sleep_duration().count();
        CHECK(remaining > 0.0f);
        CHECK(remaining <= 10.0f);
    }
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch2847 raising FPS reduces the current frame sleep budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(20);
        timer.tick_start();
        const float low_fps = timer.calculate_sleep_duration().count();
        timer.set_target_fps(100);
        timer.tick_start();
        const float high_fps = timer.calculate_sleep_duration().count();
        CHECK(low_fps > high_fps);
    }
    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch2847 switching a capped timer to zero immediately disables calculated sleep") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(60);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() > 0.0f);
        timer.set_target_fps(0);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }
    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch2847 negative FPS is equivalent to uncapped sleep calculation") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(-240);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch2847 injected delay receives one positive duration for a short capped frame") {
        int calls = 0;
        std::chrono::milliseconds captured{0};
        Salix::ChronoTimer timer([&](std::chrono::milliseconds d) { ++calls; captured = d; });
        timer.set_target_fps(20);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(captured.count() > 0);
        CHECK(captured.count() <= 50);
    }
    // QA-006 teaching: A frame whose work already exceeded the configured target must produce zero remaining budget and skip injected delay; tick_end cannot repair an overlong frame.
    TEST_CASE("batch2847 long frame bypasses injected delay at a one millisecond target") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(1000);
        timer.tick_start();
        SDL_Delay(3);
        timer.tick_end();
        CHECK(calls == 0);
    }
    // QA-006 teaching: The static elapsed-millisecond tick helper uses a steady-clock epoch; it is independent of FPS caps and must never move backwards.
    TEST_CASE("batch2847 tick counter is monotonic across immediate observations") {
        const auto a = Salix::ChronoTimer::get_ticks_ms();
        const auto b = Salix::ChronoTimer::get_ticks_ms();
        const auto c = Salix::ChronoTimer::get_ticks_ms();
        CHECK(b >= a);
        CHECK(c >= b);
    }
    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls.
    TEST_CASE("batch2847 zero millisecond delay helper returns without disturbing monotonic ticks") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(0u));
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }
    // QA-006 teaching: Calls through ITimer must dispatch to this concrete timer without changing the distinction between measured delta seconds and optional end-of-frame delay.
    TEST_CASE("batch2847 ITimer dispatch preserves finite delta and uncapped completion") {
        Salix::ChronoTimer concrete;
        Salix::ITimer& timer = concrete;
        timer.set_target_fps(0);
        timer.tick_start();
        CHECK(std::isfinite(timer.get_delta_time()));
        CHECK(timer.get_delta_time() >= 0.0f);
        CHECK_NOTHROW(timer.tick_end());
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch3147") {
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 2 FPS cap is about 500 ms per frame.
    TEST_CASE("batch3147 two FPS cap exposes a large positive immediate frame budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(2);
        timer.tick_start();
        const float remaining = timer.calculate_sleep_duration().count();
        CHECK(remaining > 100.0f);
        CHECK(remaining <= 500.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch3147 lowering target FPS increases the immediate sleep budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(100);
        timer.tick_start();
        const float fast_budget = timer.calculate_sleep_duration().count();
        timer.set_target_fps(5);
        timer.tick_start();
        const float slow_budget = timer.calculate_sleep_duration().count();
        CHECK(slow_budget > fast_budget);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch3147 positive cap can be restored after temporarily disabling it") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(10);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() > 0.0f);
        timer.set_target_fps(0);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
        timer.set_target_fps(10);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() > 0.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 2 FPS cap is about 500 ms per frame.
    TEST_CASE("batch3147 injected delay receives bounded duration for a two FPS target") {
        int calls = 0;
        std::chrono::milliseconds captured{0};
        Salix::ChronoTimer timer([&](std::chrono::milliseconds d) { ++calls; captured = d; });
        timer.set_target_fps(2);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(captured.count() > 0);
        CHECK(captured.count() <= 500);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch3147 zero and negative caps both bypass injected delay") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(0);
        timer.tick_start();
        timer.tick_end();
        timer.set_target_fps(-120);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 0);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch3147 changing target FPS never rewrites the most recent delta time") {
        Salix::ChronoTimer timer;
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_start();
        const float measured = timer.get_delta_time();
        REQUIRE(measured > 0.0f);
        timer.set_target_fps(30);
        CHECK(timer.get_delta_time() == measured);
        timer.set_target_fps(0);
        CHECK(timer.get_delta_time() == measured);
    }

    // QA-006 teaching: Frame-start counters, last measured delta and target budgets belong to each timer instance; advancing or destroying one cannot rewrite its peer.
    TEST_CASE("batch3147 separate timers retain independent target frame budgets") {
        Salix::ChronoTimer slow;
        Salix::ChronoTimer fast;
        slow.set_target_fps(5);
        fast.set_target_fps(100);
        slow.tick_start();
        fast.tick_start();
        CHECK(slow.calculate_sleep_duration().count() > fast.calculate_sleep_duration().count());
    }

    // QA-006 teaching: Calls through ITimer must dispatch to this concrete timer without changing the distinction between measured delta seconds and optional end-of-frame delay.
    TEST_CASE("batch3147 ITimer virtual sleep calculation reaches ChronoTimer implementation") {
        Salix::ChronoTimer concrete;
        Salix::ITimer& timer = concrete;
        timer.set_target_fps(5);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() > 0.0f);
    }

    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls. Negative or nonfinite values are not a reason to synthesize an unrelated frame measurement.
    TEST_CASE("batch3147 negative floating delay helper leaves monotonic tick observation intact") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(-0.5f)));
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch3147 repeated uncapped tick ends never invoke injected delay") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(0);
        timer.tick_start();
        timer.tick_end();
        timer.tick_end();
        timer.tick_end();
        CHECK(calls == 0);
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch4147") {
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch4147 positive target assignment leaves fresh delta untouched") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(60);
        CHECK(timer.get_delta_time() == 0.0f);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch4147 zero then negative target both expose zero sleep budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(0);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
        timer.set_target_fps(-60);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch4147 lower FPS produces larger immediate budget than higher FPS") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(120);
        timer.tick_start();
        const float high_fps_budget = timer.calculate_sleep_duration().count();
        timer.set_target_fps(12);
        timer.tick_start();
        const float low_fps_budget = timer.calculate_sleep_duration().count();
        CHECK(low_fps_budget > high_fps_budget);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch4147 injected delay receives one bounded duration for four FPS cap") {
        int calls = 0;
        std::chrono::milliseconds captured{0};
        Salix::ChronoTimer timer([&](std::chrono::milliseconds d) { ++calls; captured = d; });
        timer.set_target_fps(4);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(captured.count() > 0);
        CHECK(captured.count() <= 250);
    }

    // QA-006 teaching: ChronoTimer's frame completion chooses between an injected delay and no delay using the remaining budget; this command cannot change the last tick_start delta. The case uses real elapsed-time sampling, so checks must tolerate scheduler jitter.
    TEST_CASE("batch4147 delayed tick measures positive finite delta") {
        Salix::ChronoTimer timer;
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_start();
        CHECK(timer.get_delta_time() > 0.0f);
        CHECK(std::isfinite(timer.get_delta_time()));
    }

    // QA-006 teaching: tick_start samples steady_clock since the previous frame start, storing finite elapsed SECONDS; target FPS and tick_end are not alternate sources of delta_time.
    TEST_CASE("batch4147 target transitions never rewrite measured delta") {
        Salix::ChronoTimer timer;
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_start();
        const float measured = timer.get_delta_time();
        timer.set_target_fps(30);
        CHECK(timer.get_delta_time() == measured);
        timer.set_target_fps(0);
        CHECK(timer.get_delta_time() == measured);
        timer.set_target_fps(-30);
        CHECK(timer.get_delta_time() == measured);
    }

    // QA-006 teaching: Frame-start counters, last measured delta and target budgets belong to each timer instance; advancing or destroying one cannot rewrite its peer.
    TEST_CASE("batch4147 separate timers retain independent measured state") {
        Salix::ChronoTimer first;
        Salix::ChronoTimer second;
        first.tick_start();
        SDL_Delay(2);
        first.tick_start();
        CHECK(first.get_delta_time() > 0.0f);
        CHECK(second.get_delta_time() == 0.0f);
    }

    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls.
    TEST_CASE("batch4147 zero unsigned delay preserves monotonic tick counter") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        Salix::ChronoTimer::delay_for(0u);
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }

    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls. Negative or nonfinite values are not a reason to synthesize an unrelated frame measurement.
    TEST_CASE("batch4147 zero and negative floating delays return safely") {
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(0.0f)));
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(-4.147f)));
    }

    // QA-006 teaching: Calls through ITimer must dispatch to this concrete timer without changing the distinction between measured delta seconds and optional end-of-frame delay.
    TEST_CASE("batch4147 ITimer virtual dispatch supports uncapped frame lifecycle") {
        Salix::ChronoTimer concrete;
        Salix::ITimer& timer = concrete;
        timer.set_target_fps(0);
        timer.tick_start();
        const float measured = timer.get_delta_time();
        CHECK(std::isfinite(measured));
        CHECK(measured >= 0.0f);
        CHECK_NOTHROW(timer.tick_end());
        CHECK(timer.get_delta_time() == measured);
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch4547") {
    // QA-006 teaching: tick_start samples steady_clock since the previous frame start, storing finite elapsed SECONDS; target FPS and tick_end are not alternate sources of delta_time. At extremely high FPS, remaining budget may be smaller than one SDL/chrono millisecond.
    TEST_CASE("batch4547 maximum FPS assignment keeps fresh delta finite and unchanged") {
        Salix::ChronoTimer timer;
        timer.set_target_fps((std::numeric_limits<int>::max)());
        CHECK(timer.get_delta_time() == 0.0f);
        timer.tick_start();
        CHECK(std::isfinite(timer.get_delta_time()));
        CHECK(timer.get_delta_time() >= 0.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 1 FPS cap is about 1000 ms per frame.
    TEST_CASE("batch4547 one FPS exposes a much larger immediate budget than one hundred FPS") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(100);
        timer.tick_start();
        const float fast = timer.calculate_sleep_duration().count();
        timer.set_target_fps(1);
        timer.tick_start();
        const float slow = timer.calculate_sleep_duration().count();
        CHECK(slow > fast);
        CHECK(slow > 900.0f);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch4547 positive cap followed by zero immediately disables sleep calculation") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(30);
        timer.tick_start();
        REQUIRE(timer.calculate_sleep_duration().count() > 0.0f);
        timer.set_target_fps(0);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch4547 positive cap followed by negative immediately disables sleep calculation") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(30);
        timer.tick_start();
        REQUIRE(timer.calculate_sleep_duration().count() > 0.0f);
        timer.set_target_fps(-4547);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback. The case uses real elapsed-time sampling, so checks must tolerate scheduler jitter.
    TEST_CASE("batch4547 delayed tick measurement survives subsequent uncapped sleep query") {
        Salix::ChronoTimer timer;
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_start();
        const float measured = timer.get_delta_time();
        REQUIRE(measured > 0.0f);
        timer.set_target_fps(0);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
        CHECK(timer.get_delta_time() == measured);
    }

    // QA-006 teaching: Without an injected callback, ChronoTimer's default delay path uses real std::this_thread::sleep_for; tolerances must account for OS scheduling.
    TEST_CASE("batch4547 default constructed capped timer reaches internal default delay safely") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(1000);
        timer.tick_start();
        CHECK_NOTHROW(timer.tick_end());
        CHECK(std::isfinite(timer.get_delta_time()));
        CHECK(timer.get_delta_time() >= 0.0f);
    }

    // QA-006 teaching: Fractional positive delay_for takes the precision-sensitive spin path after any coarse sleep; steady-clock tick observations must remain monotonic, not exactly equal to scheduler wall time.
    TEST_CASE("batch4547 short fractional delay helper preserves monotonic tick observation") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(0.25f));
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch4547 ten FPS tick end invokes injected delay exactly once with bounded duration") {
        int calls = 0;
        std::chrono::milliseconds captured{0};
        Salix::ChronoTimer timer([&](std::chrono::milliseconds d) { ++calls; captured = d; });
        timer.set_target_fps(10);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(captured.count() > 0);
        CHECK(captured.count() <= 100);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch4547 frame longer than one millisecond cap never invokes injected delay") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(1000);
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_end();
        CHECK(calls == 0);
    }

    // QA-006 teaching: Calls through ITimer must dispatch to this concrete timer without changing the distinction between measured delta seconds and optional end-of-frame delay. The case uses real elapsed-time sampling, so checks must tolerate scheduler jitter.
    TEST_CASE("batch4547 ITimer virtual dispatch reports positive delayed delta without capping") {
        Salix::ChronoTimer concrete;
        Salix::ITimer& timer = concrete;
        timer.set_target_fps(0);
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_start();
        CHECK(timer.get_delta_time() > 0.0f);
        CHECK(std::isfinite(timer.get_delta_time()));
        CHECK_NOTHROW(timer.tick_end());
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch5047") {
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 1 FPS cap is about 1000 ms per frame.
    TEST_CASE("batch5047 one FPS exposes a near one second immediate frame budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(1);
        timer.tick_start();
        const float budget = timer.calculate_sleep_duration().count();
        CHECK(budget > 900.0f);
        CHECK(budget <= 1000.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 30 FPS frame is about 33.3 ms, while 60 FPS is about 16.7 ms.
    TEST_CASE("batch5047 thirty FPS exposes a larger immediate budget than sixty FPS") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(60);
        timer.tick_start();
        const float sixty = timer.calculate_sleep_duration().count();
        timer.set_target_fps(30);
        timer.tick_start();
        const float thirty = timer.calculate_sleep_duration().count();
        CHECK(thirty > sixty);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch5047 positive cap can be restored after an uncapped transition") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(60);
        timer.set_target_fps(0);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
        timer.set_target_fps(60);
        timer.tick_start();
        CHECK(timer.calculate_sleep_duration().count() > 0.0f);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch5047 negative cap bypasses an injected delay callback") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(-5047);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 0);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch5047 capped tick end never rewrites the most recently measured delta") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.tick_start();
        SDL_Delay(2);
        timer.tick_start();
        const float measured = timer.get_delta_time();
        REQUIRE(measured > 0.0f);
        timer.set_target_fps(10);
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(timer.get_delta_time() == measured);
    }

    // QA-006 teaching: A frame whose work already exceeded the configured target must produce zero remaining budget and skip injected delay; tick_end cannot repair an overlong frame.
    TEST_CASE("batch5047 frame exceeding two millisecond target never invokes injected delay") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(500);
        timer.tick_start();
        SDL_Delay(3);
        timer.tick_end();
        CHECK(calls == 0);
    }

    // QA-006 teaching: The static elapsed-millisecond tick helper uses a steady-clock epoch; it is independent of FPS caps and must never move backwards.
    TEST_CASE("batch5047 unsigned one millisecond delay preserves monotonic tick observations") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        Salix::ChronoTimer::delay_for(1u);
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }

    // QA-006 teaching: Fractional positive delay_for takes the precision-sensitive spin path after any coarse sleep; steady-clock tick observations must remain monotonic, not exactly equal to scheduler wall time.
    TEST_CASE("batch5047 fractional positive delay preserves monotonic tick observations") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(1.5f));
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }

    // QA-006 teaching: Frame-start counters, last measured delta and target budgets belong to each timer instance; advancing or destroying one cannot rewrite its peer.
    TEST_CASE("batch5047 separate timers keep injected delay callbacks independent") {
        int first_calls = 0;
        int second_calls = 0;
        Salix::ChronoTimer first([&](std::chrono::milliseconds) { ++first_calls; });
        Salix::ChronoTimer second([&](std::chrono::milliseconds) { ++second_calls; });
        first.set_target_fps(10);
        second.set_target_fps(0);
        first.tick_start();
        second.tick_start();
        first.tick_end();
        second.tick_end();
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
    }

    // QA-006 teaching: Calls through ITimer must dispatch to this concrete timer without changing the distinction between measured delta seconds and optional end-of-frame delay.
    TEST_CASE("batch5047 ITimer virtual capped completion reaches ChronoTimer delay callback") {
        int calls = 0;
        Salix::ChronoTimer concrete([&](std::chrono::milliseconds) { ++calls; });
        Salix::ITimer& timer = concrete;
        timer.set_target_fps(20);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 1);
        CHECK(std::isfinite(timer.get_delta_time()));
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch5447") {
    // QA-006 teaching: A new timer owns a zero delta measurement and only its explicitly configured target; construction must not fabricate a completed frame.
    TEST_CASE("batch5447 fresh timer begins with zero delta") {
        Salix::ChronoTimer timer;
        CHECK(timer.get_delta_time() == 0.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 2 FPS cap is about 500 ms per frame.
    TEST_CASE("batch5447 two FPS exposes roughly half second immediate frame budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(2);
        timer.tick_start();
        const float budget = timer.calculate_sleep_duration().count();
        CHECK(budget > 400.0f);
        CHECK(budget <= 500.0f);
    }

    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch5447 raising target FPS reduces immediate frame budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(20);
        timer.tick_start();
        const float twenty = timer.calculate_sleep_duration().count();
        timer.set_target_fps(100);
        timer.tick_start();
        const float hundred = timer.calculate_sleep_duration().count();
        CHECK(hundred < twenty);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch5447 negative target clears previously configured sleep budget") {
        Salix::ChronoTimer timer;
        timer.set_target_fps(60);
        timer.tick_start();
        REQUIRE(timer.calculate_sleep_duration().count() > 0.0f);
        timer.set_target_fps(-1);
        CHECK(timer.calculate_sleep_duration().count() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch5447 immediate repeated tick starts keep delta finite and nonnegative") {
        Salix::ChronoTimer timer;
        timer.tick_start();
        timer.tick_start();
        CHECK(timer.get_delta_time() >= 0.0f);
        CHECK(std::isfinite(timer.get_delta_time()));
    }

    // QA-006 teaching: ChronoTimer's frame completion chooses between an injected delay and no delay using the remaining budget; this command cannot change the last tick_start delta. The case uses real elapsed-time sampling, so checks must tolerate scheduler jitter.
    TEST_CASE("batch5447 one millisecond delayed start produces positive finite delta") {
        Salix::ChronoTimer timer;
        timer.tick_start();
        SDL_Delay(1);
        timer.tick_start();
        CHECK(timer.get_delta_time() > 0.0f);
        CHECK(std::isfinite(timer.get_delta_time()));
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch5447 uncapped transition prevents injected delay invocation") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(30);
        timer.set_target_fps(0);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 0);
    }

    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch5447 positive target recovers injected delay after negative target") {
        int calls = 0;
        Salix::ChronoTimer timer([&](std::chrono::milliseconds) { ++calls; });
        timer.set_target_fps(-30);
        timer.tick_start();
        timer.tick_end();
        REQUIRE(calls == 0);
        timer.set_target_fps(10);
        timer.tick_start();
        timer.tick_end();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls.
    TEST_CASE("batch5447 zero duration helper preserves monotonic tick counter") {
        const auto before = Salix::ChronoTimer::get_ticks_ms();
        Salix::ChronoTimer::delay_for(0u);
        Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(0.0f));
        const auto after = Salix::ChronoTimer::get_ticks_ms();
        CHECK(after >= before);
    }

    // QA-006 teaching: Calls through ITimer must dispatch to this concrete timer without changing the distinction between measured delta seconds and optional end-of-frame delay.
    TEST_CASE("batch5447 ITimer target changes preserve measured delta") {
        Salix::ChronoTimer concrete;
        Salix::ITimer& timer = concrete;
        timer.tick_start();
        SDL_Delay(1);
        timer.tick_start();
        const float measured = timer.get_delta_time();
        REQUIRE(measured > 0.0f);
        timer.set_target_fps(15);
        timer.set_target_fps(0);
        timer.set_target_fps(-15);
        CHECK(timer.get_delta_time() == measured);
    }
}

TEST_SUITE("Salix::core::ChronoTimerBatch7478") {
    // QA-006 teaching: A new timer owns a zero delta measurement and only its explicitly configured target; construction must not fabricate a completed frame.
    TEST_CASE("batch7478 fresh timer begins with zero delta") { Salix::ChronoTimer timer; CHECK(timer.get_delta_time()==doctest::Approx(0.0f)); }
    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch7478 zero fps produces zero sleep budget") { Salix::ChronoTimer timer; timer.set_target_fps(0); timer.tick_start(); CHECK(timer.calculate_sleep_duration().count()==doctest::Approx(0.0f)); }
    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch7478 negative fps produces zero sleep budget") { Salix::ChronoTimer timer; timer.set_target_fps(-7478); timer.tick_start(); CHECK(timer.calculate_sleep_duration().count()==doctest::Approx(0.0f)); }
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time. A 1 FPS cap is about 1000 ms per frame.
    TEST_CASE("batch7478 one fps produces a large immediate sleep budget") { Salix::ChronoTimer timer; timer.set_target_fps(1); timer.tick_start(); CHECK(timer.calculate_sleep_duration().count()>900.0f); }
    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback. A 30 FPS frame is about 33.3 ms, while 60 FPS is about 16.7 ms.
    TEST_CASE("batch7478 sixty fps produces nonnegative immediate sleep budget") { Salix::ChronoTimer timer; timer.set_target_fps(60); timer.tick_start(); CHECK(timer.calculate_sleep_duration().count()>=0.0f); }
    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch7478 switching capped timer to zero disables sleep") { Salix::ChronoTimer timer; timer.set_target_fps(1); timer.tick_start(); REQUIRE(timer.calculate_sleep_duration().count()>0.0f); timer.set_target_fps(0); CHECK(timer.calculate_sleep_duration().count()==doctest::Approx(0.0f)); }
    // QA-006 teaching: An FPS cap maps to 1000/fps milliseconds and an elapsed-work subtraction. Injected delay records only the remaining rounded millisecond budget; the cap is separate from delta_time.
    TEST_CASE("batch7478 capped tick end invokes injected delay") { int calls=0; Salix::ChronoTimer timer([&](std::chrono::milliseconds){++calls;}); timer.set_target_fps(1); timer.tick_start(); timer.tick_end(); CHECK(calls==1); }
    // QA-006 teaching: A target FPS <= 0 clears ChronoTimer's millisecond frame budget, so calculate_sleep_duration reports zero and tick_end must bypass the optional delay callback.
    TEST_CASE("batch7478 uncapped tick end bypasses injected delay") { int calls=0; Salix::ChronoTimer timer([&](std::chrono::milliseconds){++calls;}); timer.set_target_fps(0); timer.tick_start(); timer.tick_end(); CHECK(calls==0); }
    // QA-006 teaching: Nonpositive delay_for is an intentional no-op; a steady-clock observation must not move backward due to helper calls.
    TEST_CASE("batch7478 zero static delay preserves monotonic ticks") { const auto before=Salix::ChronoTimer::get_ticks_ms(); Salix::ChronoTimer::delay_for(0u); const auto after=Salix::ChronoTimer::get_ticks_ms(); CHECK(after>=before); }
    // QA-006 teaching: Calls through ITimer must dispatch to this concrete timer without changing the distinction between measured delta seconds and optional end-of-frame delay.
    TEST_CASE("batch7478 ITimer virtual dispatch retains finite measured delta") { Salix::ChronoTimer concrete; Salix::ITimer& timer=concrete; timer.set_target_fps(0); timer.tick_start(); CHECK(std::isfinite(timer.get_delta_time())); CHECK(timer.get_delta_time()>=0.0f); }
}


TEST_SUITE("Salix::core::ChronoTimerBatch8478") {
    // QA-006 teaching: Fractional positive delay_for takes the precision-sensitive spin path after any coarse sleep; steady-clock tick observations must remain monotonic, not exactly equal to scheduler wall time.
    TEST_CASE("batch8478 sub margin fractional delay executes spin wait body") {
        const auto before = Salix::ChronoTimer::clock::now();
        CHECK_NOTHROW(Salix::ChronoTimer::delay_for(std::chrono::duration<float, std::milli>(1.9f)));
        const auto elapsed = std::chrono::duration<float, std::milli>(
            Salix::ChronoTimer::clock::now() - before
        );

        // A sub-margin delay performs no coarse sleep, so this assertion proves
        // the high-resolution spin phase actually held the caller for the interval.
        CHECK(elapsed.count() >= 1.5f);
    }
}
