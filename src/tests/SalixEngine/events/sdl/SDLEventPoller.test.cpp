// QA-006 suite contract: SDL poller owns mutex-protected raw callback map and monotonically assigned handles starting at one; callback receives borrowed SDL_Event* valid during dispatch only. Raw callbacks precede translated events, empty callbacks are skipped, SDL_TEXTINPUT stays raw-only, and unsupported types/window variants are ignored. Native queue fixtures initialize SDL and restore/drain queue; compile-time interface tests and test DLL bridges are distinct from physical input.
#include <doctest.h>
#include <Salix/events/sdl/SDLEventPoller.h>
#include <Salix/events/IEventPoller.h>
#include <type_traits>
#include <utility>

TEST_SUITE("Salix::events::SDLEventPollerBatch1647") {
    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_base_of_v<Salix::IEventPoller, Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller derives from event poller interface") {
        CHECK((std::is_base_of_v<Salix::IEventPoller, Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_polymorphic_v<Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller remains polymorphic through virtual event interface") {
        CHECK((std::is_polymorphic_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): (std::has_virtual_destructor_v<Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller exposes a virtual destructor contract") {
        CHECK((std::has_virtual_destructor_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_default_constructible_v<Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller remains default constructible inside its owning module") {
        CHECK((std::is_default_constructible_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_destructible_v<Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller remains destructible inside its owning module") {
        CHECK((std::is_destructible_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK_FALSE): (std::is_copy_constructible_v<Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller is not copy constructible because callback state owns a mutex") {
        CHECK_FALSE((std::is_copy_constructible_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK_FALSE): (std::is_copy_assignable_v<Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller is not copy assignable because callback state owns a mutex") {
        CHECK_FALSE((std::is_copy_assignable_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK_FALSE): (std::is_move_constructible_v<Salix::SDLEventPoller>).
    TEST_CASE("SDL event poller is not move constructible while its mutex remains an object member") {
        CHECK_FALSE((std::is_move_constructible_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): (std::is_same_v<Return, void>).
    TEST_CASE("SDL event poller poll method preserves void interface return contract") {
        using Return = decltype(std::declval<Salix::SDLEventPoller&>().poll_events(
            std::declval<const Salix::IEventPoller::event_callback_fn&>()));
        CHECK((std::is_same_v<Return, void>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_same_v<RegisterReturn, Salix::RawEventCallbackHandle>).
    TEST_CASE("SDL event poller raw callback registration and unregister signatures match interface types") {
        using RegisterReturn = decltype(
            std::declval<Salix::SDLEventPoller&>().register_raw_event_callback(
                std::declval<Salix::RawEventCallback>()));
        using UnregisterReturn = decltype(
            std::declval<Salix::SDLEventPoller&>().unregister_raw_event_callback(
                std::declval<Salix::RawEventCallbackHandle>()));
        CHECK((std::is_same_v<RegisterReturn, Salix::RawEventCallbackHandle>));
        CHECK((std::is_same_v<UnregisterReturn, void>));
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch2447") {
    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK_FALSE): (std::is_abstract_v<Salix::SDLEventPoller>).
    TEST_CASE("batch2447 concrete SDL poller remains a non-abstract implementation") {
        CHECK_FALSE((std::is_abstract_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK_FALSE): (std::is_abstract_v<Salix::SDLEventPoller>).
    TEST_CASE("batch2447 interface remains abstract while SDL implementation is concrete") {
        CHECK((std::is_abstract_v<Salix::IEventPoller>));
        CHECK_FALSE((std::is_abstract_v<Salix::SDLEventPoller>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_convertible_v<Salix::SDLEventPoller*, Salix::IEventPoller*>).
    TEST_CASE("batch2447 SDL poller pointer converts implicitly to event poller interface pointer") {
        CHECK((std::is_convertible_v<Salix::SDLEventPoller*, Salix::IEventPoller*>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK_FALSE): (std::is_convertible_v<Salix::IEventPoller*, Salix::SDLEventPoller*>).
    TEST_CASE("batch2447 interface pointer does not implicitly downcast to SDL poller pointer") {
        CHECK_FALSE((std::is_convertible_v<Salix::IEventPoller*, Salix::SDLEventPoller*>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_integral_v<Salix::RawEventCallbackHandle>).
    TEST_CASE("batch2447 raw event callback handle remains unsigned integral storage") {
        CHECK((std::is_integral_v<Salix::RawEventCallbackHandle>));
        CHECK((std::is_unsigned_v<Salix::RawEventCallbackHandle>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): sizeof(Salix::RawEventCallbackHandle) == 8.
    TEST_CASE("batch2447 raw event callback handle remains exactly sixty four bits") {
        CHECK(sizeof(Salix::RawEventCallbackHandle) == 8);
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_same_v<Salix::RawEventCallback, std::function<void(void*)>>).
    TEST_CASE("batch2447 raw event callback type remains std function accepting one native pointer") {
        CHECK((std::is_same_v<Salix::RawEventCallback, std::function<void(void*)>>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_same_v< Salix::IEventPoller::event_callback_fn, std::function<void(Salix::IEvent&)>>).
    TEST_CASE("batch2447 processed event callback remains std function accepting mutable event reference") {
        CHECK((std::is_same_v<
            Salix::IEventPoller::event_callback_fn,
            std::function<void(Salix::IEvent&)>>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_same_v<PollMethod, Expected>).
    TEST_CASE("batch2447 SDL poll method member signature exactly matches interface callback contract") {
        using PollMethod = decltype(&Salix::SDLEventPoller::poll_events);
        using Expected = void (Salix::SDLEventPoller::*)(
            const Salix::IEventPoller::event_callback_fn&);
        CHECK((std::is_same_v<PollMethod, Expected>));
    }

    // QA-006 teaching: Compile-time interface checks pin the concrete poller, callback handle/signature and noncopyable mutex-owned state; no SDL queue execution is implied by these traits.
    // Observable (CHECK): (std::is_same_v<RegisterMethod, ExpectedRegister>).
    TEST_CASE("batch2447 SDL raw callback member signatures retain handle based registration contract") {
        using RegisterMethod = decltype(&Salix::SDLEventPoller::register_raw_event_callback);
        using UnregisterMethod = decltype(&Salix::SDLEventPoller::unregister_raw_event_callback);
        using ExpectedRegister = Salix::RawEventCallbackHandle (
            Salix::SDLEventPoller::*)(Salix::RawEventCallback);
        using ExpectedUnregister = void (
            Salix::SDLEventPoller::*)(Salix::RawEventCallbackHandle);
        CHECK((std::is_same_v<RegisterMethod, ExpectedRegister>));
        CHECK((std::is_same_v<UnregisterMethod, ExpectedUnregister>));
    }
}


TEST_SUITE("Salix::events::SDLEventPollerBatch3047") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): handle == static_cast<Salix::RawEventCallbackHandle>(1).
    TEST_CASE("batch3047 first registered raw callback receives handle one") {
        Salix::SDLEventPoller poller;
        const auto handle = poller.register_raw_event_callback([](void*) {});
        CHECK(handle == static_cast<Salix::RawEventCallbackHandle>(1));
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 1.
    TEST_CASE("batch3047 raw callback handles increase monotonically from one") {
        Salix::SDLEventPoller poller;
        const auto first = poller.register_raw_event_callback([](void*) {});
        const auto second = poller.register_raw_event_callback([](void*) {});
        const auto third = poller.register_raw_event_callback([](void*) {});
        CHECK(first == 1);
        CHECK(second == 2);
        CHECK(third == 3);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): handle == 1.
    TEST_CASE("batch3047 registering an empty raw callback still allocates a handle") {
        Salix::SDLEventPoller poller;
        Salix::RawEventCallback empty{};
        const auto handle = poller.register_raw_event_callback(empty);
        CHECK(handle == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK_NOTHROW): poller.unregister_raw_event_callback(handle).
    TEST_CASE("batch3047 unregistering a registered raw callback is safe") {
        Salix::SDLEventPoller poller;
        const auto handle = poller.register_raw_event_callback([](void*) {});
        CHECK_NOTHROW(poller.unregister_raw_event_callback(handle));
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK_NOTHROW): poller.unregister_raw_event_callback(3047).
    TEST_CASE("batch3047 unregistering an unknown raw callback handle is a no op") {
        Salix::SDLEventPoller poller;
        CHECK_NOTHROW(poller.unregister_raw_event_callback(3047));
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK_NOTHROW): poller.unregister_raw_event_callback(handle).
    TEST_CASE("batch3047 unregistering the same raw callback twice remains safe") {
        Salix::SDLEventPoller poller;
        const auto handle = poller.register_raw_event_callback([](void*) {});
        poller.unregister_raw_event_callback(handle);
        CHECK_NOTHROW(poller.unregister_raw_event_callback(handle));
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 1.
    TEST_CASE("batch3047 unregistering a callback never reuses its old handle") {
        Salix::SDLEventPoller poller;
        const auto first = poller.register_raw_event_callback([](void*) {});
        poller.unregister_raw_event_callback(first);
        const auto second = poller.register_raw_event_callback([](void*) {});
        CHECK(first == 1);
        CHECK(second == 2);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 1.
    TEST_CASE("batch3047 removing a middle callback preserves monotonic future handle allocation") {
        Salix::SDLEventPoller poller;
        const auto first = poller.register_raw_event_callback([](void*) {});
        const auto second = poller.register_raw_event_callback([](void*) {});
        const auto third = poller.register_raw_event_callback([](void*) {});
        poller.unregister_raw_event_callback(second);
        const auto fourth = poller.register_raw_event_callback([](void*) {});
        CHECK(first == 1);
        CHECK(third == 3);
        CHECK(fourth == 4);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch3047 separate pollers own independent callback handle sequences") {
        Salix::SDLEventPoller first;
        Salix::SDLEventPoller second;
        CHECK(first.register_raw_event_callback([](void*) {}) == 1);
        CHECK(first.register_raw_event_callback([](void*) {}) == 2);
        CHECK(second.register_raw_event_callback([](void*) {}) == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 1.
    TEST_CASE("batch3047 raw callback registration works through event poller interface dispatch") {
        Salix::SDLEventPoller concrete;
        Salix::IEventPoller& poller = concrete;
        const auto first = poller.register_raw_event_callback([](void*) {});
        const auto second = poller.register_raw_event_callback([](void*) {});
        CHECK(first == 1);
        CHECK(second == 2);
        CHECK_NOTHROW(poller.unregister_raw_event_callback(first));
        CHECK_NOTHROW(poller.unregister_raw_event_callback(second));
    }
}
#include <SDL.h>
#include <vector>

namespace {
struct Batch3447SDLEventQueueFixture {
    Batch3447SDLEventQueueFixture() {
        SDL_InitSubSystem(SDL_INIT_EVENTS);
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    }
    ~Batch3447SDLEventQueueFixture() {
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
    }
};
}

TEST_SUITE("Salix::events::SDLEventPollerBatch3447") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): static_cast<SDL_Event*>(raw)->type == SDL_USEREVENT.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 user event reaches raw callback without producing Salix event") {
        Salix::SDLEventPoller poller;
        int raw_count = 0;
        int processed_count = 0;
        poller.register_raw_event_callback([&](void* raw) {
            REQUIRE(raw != nullptr);
            ++raw_count;
            CHECK(static_cast<SDL_Event*>(raw)->type == SDL_USEREVENT);
        });
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed_count; });
        CHECK(raw_count == 1);
        CHECK(processed_count == 0);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): order[0] == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 raw callbacks execute in monotonically assigned handle order") {
        Salix::SDLEventPoller poller;
        std::vector<int> order;
        poller.register_raw_event_callback([&](void*) { order.push_back(1); });
        poller.register_raw_event_callback([&](void*) { order.push_back(2); });
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        REQUIRE(order.size() == 2);
        CHECK(order[0] == 1);
        CHECK(order[1] == 2);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first_count == 0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 unregistered raw callback is absent from subsequent poll") {
        Salix::SDLEventPoller poller;
        int first_count = 0;
        int second_count = 0;
        const auto first = poller.register_raw_event_callback([&](void*) { ++first_count; });
        poller.register_raw_event_callback([&](void*) { ++second_count; });
        poller.unregister_raw_event_callback(first);
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(first_count == 0);
        CHECK(second_count == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (REQUIRE): SDL_PushEvent(&event) == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 empty raw callback is skipped safely during polling") {
        Salix::SDLEventPoller poller;
        Salix::RawEventCallback empty;
        poller.register_raw_event_callback(empty);
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        CHECK_NOTHROW(poller.poll_events([](Salix::IEvent&) {}));
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): processed_count == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 SDL quit event dispatches one Salix event") {
        Salix::SDLEventPoller poller;
        int processed_count = 0;
        SDL_Event event{}; event.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed_count; });
        CHECK(processed_count == 1);
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): processed_count == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 resized window event dispatches one Salix event") {
        Salix::SDLEventPoller poller;
        int processed_count = 0;
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_RESIZED;
        event.window.data1 = 1280;
        event.window.data2 = 720;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed_count; });
        CHECK(processed_count == 1);
    }

    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw_count == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 text input remains raw only") {
        Salix::SDLEventPoller poller;
        int raw_count = 0;
        int processed_count = 0;
        poller.register_raw_event_callback([&](void*) { ++raw_count; });
        SDL_Event event{}; event.type = SDL_TEXTINPUT;
        event.text.text[0] = 'A'; event.text.text[1] = '\0';
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed_count; });
        CHECK(raw_count == 1);
        CHECK(processed_count == 0);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): processed_count == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 key down event dispatches one Salix event") {
        Salix::SDLEventPoller poller;
        int processed_count = 0;
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.sym = SDLK_a;
        event.key.repeat = 0;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed_count; });
        CHECK(processed_count == 1);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): processed_count == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 mouse motion event dispatches one Salix event") {
        Salix::SDLEventPoller poller;
        int processed_count = 0;
        SDL_Event event{};
        event.type = SDL_MOUSEMOTION;
        event.motion.x = 344;
        event.motion.y = 700;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed_count; });
        CHECK(processed_count == 1);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): processed_count == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch3447 mouse wheel event dispatches one Salix event") {
        Salix::SDLEventPoller poller;
        int processed_count = 0;
        SDL_Event event{};
        event.type = SDL_MOUSEWHEEL;
        event.wheel.x = -2;
        event.wheel.y = 3;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed_count; });
        CHECK(processed_count == 1);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch4147") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch4147 callback handles begin at one and remain monotonic") {
        Salix::SDLEventPoller poller;
        CHECK(poller.register_raw_event_callback([](void*) {}) == 1);
        CHECK(poller.register_raw_event_callback([](void*) {}) == 2);
        CHECK(poller.register_raw_event_callback([](void*) {}) == 3);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch4147 unregistering unknown handle before registration is harmless") {
        Salix::SDLEventPoller poller;
        CHECK_NOTHROW(poller.unregister_raw_event_callback(9999));
        CHECK(poller.register_raw_event_callback([](void*) {}) == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): static_cast<SDL_Event*>(native)->type == SDL_USEREVENT.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 user event reaches raw callback only") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void* native) {
            REQUIRE(native != nullptr);
            CHECK(static_cast<SDL_Event*>(native)->type == SDL_USEREVENT);
            ++raw;
        });
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 1);
        CHECK(processed == 0);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 unregistering second callback leaves first active") {
        Salix::SDLEventPoller poller;
        int first_calls = 0, second_calls = 0;
        poller.register_raw_event_callback([&](void*) { ++first_calls; });
        const auto second = poller.register_raw_event_callback([&](void*) { ++second_calls; });
        poller.unregister_raw_event_callback(second);
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): raw == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 quit event reaches raw and processed layers once") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{}; event.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 1);
        CHECK(processed == 1);
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): processed == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 size changed window event dispatches one Salix event") {
        Salix::SDLEventPoller poller;
        int processed = 0;
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
        event.window.data1 = 4147;
        event.window.data2 = 714;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(processed == 1);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): processed == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 key up event dispatches one Salix event") {
        Salix::SDLEventPoller poller;
        int processed = 0;
        SDL_Event event{};
        event.type = SDL_KEYUP;
        event.key.keysym.sym = SDLK_z;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(processed == 1);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): processed == 2.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 mouse button down and up each dispatch") {
        Salix::SDLEventPoller poller;
        int processed = 0;
        SDL_Event down{}; down.type = SDL_MOUSEBUTTONDOWN; down.button.button = SDL_BUTTON_LEFT;
        SDL_Event up{}; up.type = SDL_MOUSEBUTTONUP; up.button.button = SDL_BUTTON_LEFT;
        REQUIRE(SDL_PushEvent(&down) == 1);
        REQUIRE(SDL_PushEvent(&up) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(processed == 2);
    }

    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw == 2.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 text input remains raw while following wheel dispatches") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event text{}; text.type = SDL_TEXTINPUT; text.text.text[0] = 'Q'; text.text.text[1] = '\0';
        SDL_Event wheel{}; wheel.type = SDL_MOUSEWHEEL; wheel.wheel.x = 1; wheel.wheel.y = -1;
        REQUIRE(SDL_PushEvent(&text) == 1);
        REQUIRE(SDL_PushEvent(&wheel) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 2);
        CHECK(processed == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback(empty) == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4147 empty raw callback registration remains safe for native event") {
        Salix::SDLEventPoller poller;
        Salix::RawEventCallback empty;
        CHECK(poller.register_raw_event_callback(empty) == 1);
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        CHECK_NOTHROW(poller.poll_events([](Salix::IEvent&) {}));
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch4547") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 1.
    TEST_CASE("batch4547 unregistered callback handles are never reused") {
        Salix::SDLEventPoller poller;
        const auto first = poller.register_raw_event_callback([](void*) {});
        const auto second = poller.register_raw_event_callback([](void*) {});
        poller.unregister_raw_event_callback(first);
        const auto third = poller.register_raw_event_callback([](void*) {});
        CHECK(first == 1);
        CHECK(second == 2);
        CHECK(third == 3);
    }

    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): raw == 0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 polling an empty SDL queue invokes neither callback layer") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 0);
        CHECK(processed == 0);
    }

    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): raw == 2.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 two user events reach raw layer twice and processed layer never") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event first{}; first.type = SDL_USEREVENT;
        SDL_Event second{}; second.type = SDL_USEREVENT + 1;
        REQUIRE(SDL_PushEvent(&first) == 1);
        REQUIRE(SDL_PushEvent(&second) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 2);
        CHECK(processed == 0);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): raw == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 unhandled window event remains raw only") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 1);
        CHECK(processed == 0);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): processed == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 repeated key down event still dispatches exactly one Salix event") {
        Salix::SDLEventPoller poller;
        int processed = 0;
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.sym = SDLK_x;
        event.key.repeat = 1;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(processed == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): a == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 three raw callbacks run once for one quit event") {
        Salix::SDLEventPoller poller;
        int a = 0, b = 0, c = 0;
        poller.register_raw_event_callback([&](void*) { ++a; });
        poller.register_raw_event_callback([&](void*) { ++b; });
        poller.register_raw_event_callback([&](void*) { ++c; });
        SDL_Event event{}; event.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(a == 1); CHECK(b == 1); CHECK(c == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): calls == 0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 unregistering every raw callback leaves native event unobserved") {
        Salix::SDLEventPoller poller;
        int calls = 0;
        const auto a = poller.register_raw_event_callback([&](void*) { ++calls; });
        const auto b = poller.register_raw_event_callback([&](void*) { ++calls; });
        poller.unregister_raw_event_callback(a);
        poller.unregister_raw_event_callback(b);
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(calls == 0);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): processed == 3.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 motion button and wheel events each dispatch once") {
        Salix::SDLEventPoller poller;
        int processed = 0;
        SDL_Event motion{}; motion.type = SDL_MOUSEMOTION; motion.motion.x = -45; motion.motion.y = 47;
        SDL_Event button{}; button.type = SDL_MOUSEBUTTONDOWN; button.button.button = SDL_BUTTON_RIGHT;
        SDL_Event wheel{}; wheel.type = SDL_MOUSEWHEEL; wheel.wheel.x = 0; wheel.wheel.y = -4;
        REQUIRE(SDL_PushEvent(&motion) == 1);
        REQUIRE(SDL_PushEvent(&button) == 1);
        REQUIRE(SDL_PushEvent(&wheel) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(processed == 3);
    }

    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw == 2.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 text input then quit reaches raw layer twice but processed layer once") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event text{}; text.type = SDL_TEXTINPUT; text.text.text[0] = 'Z'; text.text.text[1] = '\0';
        SDL_Event quit{}; quit.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&text) == 1);
        REQUIRE(SDL_PushEvent(&quit) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 2);
        CHECK(processed == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): types[0] == SDL_KEYUP.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4547 raw callback observes queued native event types in order") {
        Salix::SDLEventPoller poller;
        std::vector<Uint32> types;
        poller.register_raw_event_callback([&](void* native) {
            REQUIRE(native != nullptr);
            types.push_back(static_cast<SDL_Event*>(native)->type);
        });
        SDL_Event key{}; key.type = SDL_KEYUP; key.key.keysym.sym = SDLK_q;
        SDL_Event user{}; user.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&key) == 1);
        REQUIRE(SDL_PushEvent(&user) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        REQUIRE(types.size() == 2);
        CHECK(types[0] == SDL_KEYUP);
        CHECK(types[1] == SDL_USEREVENT);
    }
}

#include <Salix/events/sdl/SDLEvent.h>

TEST_SUITE("Salix::events::SDLEventPollerBatch4747") {
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): event.get_event_type() == Salix::EventType::WindowClose.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 quit converts to WindowClose event with application category") {
        Salix::SDLEventPoller poller;
        SDL_Event native{}; native.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&native) == 1);
        int calls = 0;
        poller.poll_events([&](Salix::IEvent& event) {
            ++calls;
            CHECK(event.get_event_type() == Salix::EventType::WindowClose);
            CHECK(event.is_in_category(Salix::EventCategory::Application));
            CHECK(dynamic_cast<Salix::WindowCloseEvent*>(&event) != nullptr);
        });
        CHECK(calls == 1);
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): resize->get_width() == 4747u.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 resized window converts exact dimensions") {
        Salix::SDLEventPoller poller;
        SDL_Event native{};
        native.type = SDL_WINDOWEVENT;
        native.window.event = SDL_WINDOWEVENT_RESIZED;
        native.window.data1 = 4747;
        native.window.data2 = 7474;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent& event) {
            auto* resize = dynamic_cast<Salix::WindowResizeEvent*>(&event);
            REQUIRE(resize != nullptr);
            CHECK(resize->get_width() == 4747u);
            CHECK(resize->get_height() == 7474u);
        });
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): resize->get_width() == 640u.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 size changed window converts signed native values through unsigned payload contract") {
        Salix::SDLEventPoller poller;
        SDL_Event native{};
        native.type = SDL_WINDOWEVENT;
        native.window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
        native.window.data1 = 640;
        native.window.data2 = 480;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent& event) {
            auto* resize = dynamic_cast<Salix::WindowResizeEvent*>(&event);
            REQUIRE(resize != nullptr);
            CHECK(resize->get_width() == 640u);
            CHECK(resize->get_height() == 480u);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code() == SDLK_f.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 nonrepeat keydown preserves key code and repeat flag") {
        Salix::SDLEventPoller poller;
        SDL_Event native{};
        native.type = SDL_KEYDOWN;
        native.key.keysym.sym = SDLK_f;
        native.key.repeat = 0;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent& event) {
            auto* key = dynamic_cast<Salix::KeyPressedEvent*>(&event);
            REQUIRE(key != nullptr);
            CHECK(key->get_key_code() == SDLK_f);
            CHECK_FALSE(key->was_repeated());
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code() == SDLK_F12.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 repeated keydown preserves repeat flag") {
        Salix::SDLEventPoller poller;
        SDL_Event native{};
        native.type = SDL_KEYDOWN;
        native.key.keysym.sym = SDLK_F12;
        native.key.repeat = 1;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent& event) {
            auto* key = dynamic_cast<Salix::KeyPressedEvent*>(&event);
            REQUIRE(key != nullptr);
            CHECK(key->get_key_code() == SDLK_F12);
            CHECK(key->was_repeated());
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code() == SDLK_SEMICOLON.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 keyup preserves exact key code") {
        Salix::SDLEventPoller poller;
        SDL_Event native{};
        native.type = SDL_KEYUP;
        native.key.keysym.sym = SDLK_SEMICOLON;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent& event) {
            auto* key = dynamic_cast<Salix::KeyReleasedEvent*>(&event);
            REQUIRE(key != nullptr);
            CHECK(key->get_key_code() == SDLK_SEMICOLON);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): moved->get_x() == doctest::Approx(-47.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 mouse motion preserves signed coordinates") {
        Salix::SDLEventPoller poller;
        SDL_Event native{};
        native.type = SDL_MOUSEMOTION;
        native.motion.x = -47;
        native.motion.y = 74;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent& event) {
            auto* moved = dynamic_cast<Salix::MouseMovedEvent*>(&event);
            REQUIRE(moved != nullptr);
            CHECK(moved->get_x() == doctest::Approx(-47.0f));
            CHECK(moved->get_y() == doctest::Approx(74.0f));
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): pressed->get_mouse_button() == SDL_BUTTON_MIDDLE.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 mouse button down and up preserve button identity") {
        Salix::SDLEventPoller poller;
        SDL_Event down{}; down.type = SDL_MOUSEBUTTONDOWN; down.button.button = SDL_BUTTON_MIDDLE;
        SDL_Event up{}; up.type = SDL_MOUSEBUTTONUP; up.button.button = SDL_BUTTON_RIGHT;
        REQUIRE(SDL_PushEvent(&down) == 1);
        REQUIRE(SDL_PushEvent(&up) == 1);
        int calls = 0;
        poller.poll_events([&](Salix::IEvent& event) {
            ++calls;
            if (calls == 1) {
                auto* pressed = dynamic_cast<Salix::MouseButtonPressedEvent*>(&event);
                REQUIRE(pressed != nullptr);
                CHECK(pressed->get_mouse_button() == SDL_BUTTON_MIDDLE);
            } else {
                auto* released = dynamic_cast<Salix::MouseButtonReleasedEvent*>(&event);
                REQUIRE(released != nullptr);
                CHECK(released->get_mouse_button() == SDL_BUTTON_RIGHT);
            }
        });
        CHECK(calls == 2);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): wheel->get_x_offset() == doctest::Approx(-4.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 mouse wheel preserves both axis offsets") {
        Salix::SDLEventPoller poller;
        SDL_Event native{};
        native.type = SDL_MOUSEWHEEL;
        native.wheel.x = -4;
        native.wheel.y = 7;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent& event) {
            auto* wheel = dynamic_cast<Salix::MouseScrolledEvent*>(&event);
            REQUIRE(wheel != nullptr);
            CHECK(wheel->get_x_offset() == doctest::Approx(-4.0f));
            CHECK(wheel->get_y_offset() == doctest::Approx(7.0f));
        });
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): order[0] == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch4747 raw callback layer executes before Salix event dispatcher") {
        Salix::SDLEventPoller poller;
        std::vector<int> order;
        poller.register_raw_event_callback([&](void*) { order.push_back(1); });
        SDL_Event native{}; native.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&native) == 1);
        poller.poll_events([&](Salix::IEvent&) { order.push_back(2); });
        REQUIRE(order.size() == 2);
        CHECK(order[0] == 1);
        CHECK(order[1] == 2);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch5347") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 1.
    TEST_CASE("batch5347 callback handles are never reused after unregister") {
        Salix::SDLEventPoller poller;
        const auto first = poller.register_raw_event_callback([](void*) {});
        poller.unregister_raw_event_callback(first);
        const auto second = poller.register_raw_event_callback([](void*) {});
        CHECK(first == 1);
        CHECK(second == 2);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch5347 independent pollers each begin handle allocation at one") {
        Salix::SDLEventPoller first, second;
        CHECK(first.register_raw_event_callback([](void*) {}) == 1);
        CHECK(second.register_raw_event_callback([](void*) {}) == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch5347 unregistering zero handle before registration is harmless") {
        Salix::SDLEventPoller poller;
        CHECK_NOTHROW(poller.unregister_raw_event_callback(0));
        CHECK(poller.register_raw_event_callback([](void*) {}) == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback(empty) == 1.
    TEST_CASE("batch5347 empty callback registration still consumes exactly one handle") {
        Salix::SDLEventPoller poller;
        Salix::RawEventCallback empty{};
        CHECK(poller.register_raw_event_callback(empty) == 1);
        CHECK(poller.register_raw_event_callback([](void*) {}) == 2);
    }

    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): calls == 0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5347 polling empty SDL queue performs no dispatch") {
        Salix::SDLEventPoller poller;
        int calls = 0;
        poller.poll_events([&](Salix::IEvent&) { ++calls; });
        CHECK(calls == 0);
    }

    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5347 unknown window event stays raw only") {
        Salix::SDLEventPoller poller;
        int raw = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 1);
        CHECK(processed == 0);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 2.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5347 two user events visit each raw callback exactly twice") {
        Salix::SDLEventPoller poller;
        int first = 0, second = 0, processed = 0;
        poller.register_raw_event_callback([&](void*) { ++first; });
        poller.register_raw_event_callback([&](void*) { ++second; });
        SDL_Event a{}; a.type = SDL_USEREVENT;
        SDL_Event b{}; b.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&a) == 1);
        REQUIRE(SDL_PushEvent(&b) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(first == 2);
        CHECK(second == 2);
        CHECK(processed == 0);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first == 0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5347 unregister before poll removes only requested callback") {
        Salix::SDLEventPoller poller;
        int first = 0, second = 0;
        const auto first_handle = poller.register_raw_event_callback([&](void*) { ++first; });
        poller.register_raw_event_callback([&](void*) { ++second; });
        poller.unregister_raw_event_callback(first_handle);
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(first == 0);
        CHECK(second == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): observed == SDL_TEXTINPUT.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5347 raw callback observes exact queued native type") {
        Salix::SDLEventPoller poller;
        Uint32 observed = 0;
        poller.register_raw_event_callback([&](void* raw) {
            REQUIRE(raw != nullptr);
            observed = static_cast<SDL_Event*>(raw)->type;
        });
        SDL_Event event{}; event.type = SDL_TEXTINPUT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(observed == SDL_TEXTINPUT);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): processed == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5347 quit event dispatches once with no raw callbacks installed") {
        Salix::SDLEventPoller poller;
        int processed = 0;
        SDL_Event event{}; event.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(processed == 1);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch5847") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): a == 1.
    TEST_CASE("batch5847 callback handles continue monotonically after multiple unregisters") {
        Salix::SDLEventPoller poller;
        const auto a = poller.register_raw_event_callback([](void*) {});
        const auto b = poller.register_raw_event_callback([](void*) {});
        poller.unregister_raw_event_callback(a);
        poller.unregister_raw_event_callback(b);
        const auto c = poller.register_raw_event_callback([](void*) {});
        CHECK(a == 1);
        CHECK(b == 2);
        CHECK(c == 3);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch5847 unregistering unknown large handle is harmless") {
        Salix::SDLEventPoller poller;
        CHECK_NOTHROW(poller.unregister_raw_event_callback(
            static_cast<Salix::RawEventCallbackHandle>(5847000ULL)));
        CHECK(poller.register_raw_event_callback([](void*) {}) == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback(empty) == 1.
    TEST_CASE("batch5847 empty callback followed by live callback preserves handle sequence") {
        Salix::SDLEventPoller poller;
        Salix::RawEventCallback empty{};
        CHECK(poller.register_raw_event_callback(empty) == 1);
        CHECK(poller.register_raw_event_callback([](void*) {}) == 2);
    }

    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5847 text input remains raw only") {
        Salix::SDLEventPoller poller;
        int raw = 0;
        int processed = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{};
        event.type = SDL_TEXTINPUT;
        event.text.text[0] = 'X';
        event.text.text[1] = '\0';
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++processed; });
        CHECK(raw == 1);
        CHECK(processed == 0);
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): resize->get_width() == 5847u.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5847 size changed converts exact dimensions") {
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
        event.window.data1 = 5847;
        event.window.data2 = 7485;
        REQUIRE(SDL_PushEvent(&event) == 1);
        int calls = 0;
        poller.poll_events([&](Salix::IEvent& translated) {
            ++calls;
            auto* resize = dynamic_cast<Salix::WindowResizeEvent*>(&translated);
            REQUIRE(resize != nullptr);
            CHECK(resize->get_width() == 5847u);
            CHECK(resize->get_height() == 7485u);
        });
        CHECK(calls == 1);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code() == SDLK_5.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5847 keydown preserves key and repeat state") {
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_KEYDOWN;
        event.key.keysym.sym = SDLK_5;
        event.key.repeat = 1;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& translated) {
            auto* key = dynamic_cast<Salix::KeyPressedEvent*>(&translated);
            REQUIRE(key != nullptr);
            CHECK(key->get_key_code() == SDLK_5);
            CHECK(key->was_repeated());
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): moved->get_x() == doctest::Approx(-5847.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5847 mouse motion preserves negative and positive coordinates") {
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_MOUSEMOTION;
        event.motion.x = -5847;
        event.motion.y = 7485;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& translated) {
            auto* moved = dynamic_cast<Salix::MouseMovedEvent*>(&translated);
            REQUIRE(moved != nullptr);
            CHECK(moved->get_x() == doctest::Approx(-5847.0f));
            CHECK(moved->get_y() == doctest::Approx(7485.0f));
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): wheel->get_x_offset() == doctest::Approx(58.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5847 mouse wheel preserves both signed axes") {
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_MOUSEWHEEL;
        event.wheel.x = 58;
        event.wheel.y = -47;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& translated) {
            auto* wheel = dynamic_cast<Salix::MouseScrolledEvent*>(&translated);
            REQUIRE(wheel != nullptr);
            CHECK(wheel->get_x_offset() == doctest::Approx(58.0f));
            CHECK(wheel->get_y_offset() == doctest::Approx(-47.0f));
        });
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): a == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5847 unregistering one of three callbacks preserves remaining two") {
        Salix::SDLEventPoller poller;
        int a = 0, b = 0, c = 0;
        poller.register_raw_event_callback([&](void*) { ++a; });
        const auto remove = poller.register_raw_event_callback([&](void*) { ++b; });
        poller.register_raw_event_callback([&](void*) { ++c; });
        poller.unregister_raw_event_callback(remove);
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(a == 1);
        CHECK(b == 0);
        CHECK(c == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): order[0] == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch5847 raw callback still precedes translated quit dispatch") {
        Salix::SDLEventPoller poller;
        std::vector<int> order;
        poller.register_raw_event_callback([&](void*) { order.push_back(1); });
        SDL_Event event{}; event.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { order.push_back(2); });
        REQUIRE(order.size() == 2);
        CHECK(order[0] == 1);
        CHECK(order[1] == 2);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch6247") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch6247 separate pollers each begin callback handles at one") {
        Salix::SDLEventPoller first, second;
        CHECK(first.register_raw_event_callback([](void*) {}) == 1);
        CHECK(second.register_raw_event_callback([](void*) {}) == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): poller.register_raw_event_callback([](void*) {}) == 1.
    TEST_CASE("batch6247 unregister zero handle preserves first live registration") {
        Salix::SDLEventPoller poller;
        poller.unregister_raw_event_callback(0);
        CHECK(poller.register_raw_event_callback([](void*) {}) == 1);
    }

    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch6247 empty callback is skipped while later live callback still executes") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        Salix::RawEventCallback empty{};
        int calls = 0;
        poller.register_raw_event_callback(empty);
        poller.register_raw_event_callback([&](void*) { ++calls; });
        SDL_Event event{}; event.type = SDL_USEREVENT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([](Salix::IEvent&) {});
        CHECK(calls == 1);
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): resize->get_width() == 6247u.
    TEST_CASE("batch6247 resized window event converts exact dimensions") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_RESIZED;
        event.window.data1 = 6247;
        event.window.data2 = 4726;
        REQUIRE(SDL_PushEvent(&event) == 1);
        int calls = 0;
        poller.poll_events([&](Salix::IEvent& translated) {
            ++calls;
            auto* resize = dynamic_cast<Salix::WindowResizeEvent*>(&translated);
            REQUIRE(resize != nullptr);
            CHECK(resize->get_width() == 6247u);
            CHECK(resize->get_height() == 4726u);
        });
        CHECK(calls == 1);
    }

    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw == 1.
    TEST_CASE("batch6247 unknown window subevent remains raw only") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        int raw = 0, translated = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++translated; });
        CHECK(raw == 1);
        CHECK(translated == 0);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code() == SDLK_F12.
    TEST_CASE("batch6247 key release preserves exact SDL key code") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_KEYUP;
        event.key.keysym.sym = SDLK_F12;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& translated) {
            auto* key = dynamic_cast<Salix::KeyReleasedEvent*>(&translated);
            REQUIRE(key != nullptr);
            CHECK(key->get_key_code() == SDLK_F12);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): button->get_mouse_button() == SDL_BUTTON_MIDDLE.
    TEST_CASE("batch6247 mouse button down preserves exact native button") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_MOUSEBUTTONDOWN;
        event.button.button = SDL_BUTTON_MIDDLE;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& translated) {
            auto* button = dynamic_cast<Salix::MouseButtonPressedEvent*>(&translated);
            REQUIRE(button != nullptr);
            CHECK(button->get_mouse_button() == SDL_BUTTON_MIDDLE);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): button->get_mouse_button() == SDL_BUTTON_RIGHT.
    TEST_CASE("batch6247 mouse button up preserves exact native button") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_MOUSEBUTTONUP;
        event.button.button = SDL_BUTTON_RIGHT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& translated) {
            auto* button = dynamic_cast<Salix::MouseButtonReleasedEvent*>(&translated);
            REQUIRE(button != nullptr);
            CHECK(button->get_mouse_button() == SDL_BUTTON_RIGHT);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): types[0] == Salix::EventType::KeyPressed.
    TEST_CASE("batch6247 queued keydown then keyup dispatches in FIFO order") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        SDL_Event down{}; down.type = SDL_KEYDOWN; down.key.keysym.sym = SDLK_b;
        SDL_Event up{}; up.type = SDL_KEYUP; up.key.keysym.sym = SDLK_b;
        REQUIRE(SDL_PushEvent(&down) == 1);
        REQUIRE(SDL_PushEvent(&up) == 1);
        std::vector<Salix::EventType> types;
        poller.poll_events([&](Salix::IEvent& translated) {
            types.push_back(translated.get_event_type());
        });
        REQUIRE(types.size() == 2);
        CHECK(types[0] == Salix::EventType::KeyPressed);
        CHECK(types[1] == Salix::EventType::KeyReleased);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): raw == 2.
    TEST_CASE("batch6247 raw callback runs for every translated event in mixed queue") {
        Batch3447SDLEventQueueFixture fixture;
        Salix::SDLEventPoller poller;
        int raw = 0, translated = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event quit{}; quit.type = SDL_QUIT;
        SDL_Event motion{}; motion.type = SDL_MOUSEMOTION; motion.motion.x = 6; motion.motion.y = 2;
        REQUIRE(SDL_PushEvent(&quit) == 1);
        REQUIRE(SDL_PushEvent(&motion) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++translated; });
        CHECK(raw == 2);
        CHECK(translated == 2);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch6947") {
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 text input remains raw only") {
        Salix::SDLEventPoller poller;
        int raw = 0, translated = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{}; event.type = SDL_TEXTINPUT;
        event.text.text[0] = 'A'; event.text.text[1] = '\0';
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++translated; });
        CHECK(raw == 1);
        CHECK(translated == 0);
    }

    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): resize->get_width() == 6947u.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 size changed window event translates exact dimensions") {
        Salix::SDLEventPoller poller;
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
        event.window.data1 = 6947;
        event.window.data2 = 7496;
        REQUIRE(SDL_PushEvent(&event) == 1);
        int calls = 0;
        poller.poll_events([&](Salix::IEvent& translated) {
            ++calls;
            auto* resize = dynamic_cast<Salix::WindowResizeEvent*>(&translated);
            REQUIRE(resize != nullptr);
            CHECK(resize->get_width() == 6947u);
            CHECK(resize->get_height() == 7496u);
        });
        CHECK(calls == 1);
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): e.get_event_type() == Salix::EventType::WindowClose.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 quit event translates once after raw callback") {
        Salix::SDLEventPoller poller;
        int raw = 0, translated = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{}; event.type = SDL_QUIT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& e) {
            ++translated;
            CHECK(e.get_event_type() == Salix::EventType::WindowClose);
        });
        CHECK(raw == 1);
        CHECK(translated == 1);
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code() == SDLK_F2.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 keydown repeat translates repeat flag") {
        Salix::SDLEventPoller poller;
        SDL_Event event{}; event.type = SDL_KEYDOWN;
        event.key.keysym.sym = SDLK_F2;
        event.key.repeat = 1;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& e) {
            auto* key = dynamic_cast<Salix::KeyPressedEvent*>(&e);
            REQUIRE(key != nullptr);
            CHECK(key->get_key_code() == SDLK_F2);
            CHECK(key->was_repeated());
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code() == SDLK_UNKNOWN.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 keyup translates exact negative compatible key code") {
        Salix::SDLEventPoller poller;
        SDL_Event event{}; event.type = SDL_KEYUP;
        event.key.keysym.sym = SDLK_UNKNOWN;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& e) {
            auto* key = dynamic_cast<Salix::KeyReleasedEvent*>(&e);
            REQUIRE(key != nullptr);
            CHECK(key->get_key_code() == SDLK_UNKNOWN);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): moved->get_x() == doctest::Approx(-69.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 mouse motion translates signed coordinates") {
        Salix::SDLEventPoller poller;
        SDL_Event event{}; event.type = SDL_MOUSEMOTION;
        event.motion.x = -69; event.motion.y = 47;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& e) {
            auto* moved = dynamic_cast<Salix::MouseMovedEvent*>(&e);
            REQUIRE(moved != nullptr);
            CHECK(moved->get_x() == doctest::Approx(-69.0f));
            CHECK(moved->get_y() == doctest::Approx(47.0f));
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): button->get_mouse_button() == SDL_BUTTON_RIGHT.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 mouse down translates right button") {
        Salix::SDLEventPoller poller;
        SDL_Event event{}; event.type = SDL_MOUSEBUTTONDOWN; event.button.button = SDL_BUTTON_RIGHT;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& e) {
            auto* button = dynamic_cast<Salix::MouseButtonPressedEvent*>(&e);
            REQUIRE(button != nullptr);
            CHECK(button->get_mouse_button() == SDL_BUTTON_RIGHT);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): button->get_mouse_button() == SDL_BUTTON_MIDDLE.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 mouse up translates middle button") {
        Salix::SDLEventPoller poller;
        SDL_Event event{}; event.type = SDL_MOUSEBUTTONUP; event.button.button = SDL_BUTTON_MIDDLE;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& e) {
            auto* button = dynamic_cast<Salix::MouseButtonReleasedEvent*>(&e);
            REQUIRE(button != nullptr);
            CHECK(button->get_mouse_button() == SDL_BUTTON_MIDDLE);
        });
    }

    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): wheel->get_x_offset() == doctest::Approx(-69.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 mouse wheel translates both axes") {
        Salix::SDLEventPoller poller;
        SDL_Event event{}; event.type = SDL_MOUSEWHEEL; event.wheel.x = -69; event.wheel.y = 47;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent& e) {
            auto* wheel = dynamic_cast<Salix::MouseScrolledEvent*>(&e);
            REQUIRE(wheel != nullptr);
            CHECK(wheel->get_x_offset() == doctest::Approx(-69.0f));
            CHECK(wheel->get_y_offset() == doctest::Approx(47.0f));
        });
    }

    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): raw == 1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch6947 unknown user event invokes raw callbacks without translation") {
        Salix::SDLEventPoller poller;
        int raw = 0, translated = 0;
        poller.register_raw_event_callback([&](void*) { ++raw; });
        SDL_Event event{}; event.type = SDL_USEREVENT; event.user.code = 6947;
        REQUIRE(SDL_PushEvent(&event) == 1);
        poller.poll_events([&](Salix::IEvent&) { ++translated; });
        CHECK(raw == 1);
        CHECK(translated == 0);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch7478") {
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 text input remains raw only") { Salix::SDLEventPoller poller; int raw=0,translated=0; poller.register_raw_event_callback([&](void*){++raw;}); SDL_Event event{}; event.type=SDL_TEXTINPUT; event.text.text[0]='Z'; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent&){++translated;}); CHECK(raw==1); CHECK(translated==0); }
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): e.get_event_type()==Salix::EventType::WindowClose.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 quit translates window close") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_QUIT; REQUIRE(SDL_PushEvent(&event)==1); int calls=0; poller.poll_events([&](Salix::IEvent& e){++calls; CHECK(e.get_event_type()==Salix::EventType::WindowClose);}); CHECK(calls==1); }
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): resize->get_width()==7478u.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 window resize preserves dimensions") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_WINDOWEVENT; event.window.event=SDL_WINDOWEVENT_RESIZED; event.window.data1=7478; event.window.data2=8747; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent& e){auto* resize=dynamic_cast<Salix::WindowResizeEvent*>(&e); REQUIRE(resize!=nullptr); CHECK(resize->get_width()==7478u); CHECK(resize->get_height()==8747u);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code()==SDLK_F7.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 keydown preserves code and nonrepeat flag") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_KEYDOWN; event.key.keysym.sym=SDLK_F7; event.key.repeat=0; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent& e){auto* key=dynamic_cast<Salix::KeyPressedEvent*>(&e); REQUIRE(key!=nullptr); CHECK(key->get_key_code()==SDLK_F7); CHECK_FALSE(key->was_repeated());}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code()==SDLK_F8.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 keyup preserves code") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_KEYUP; event.key.keysym.sym=SDLK_F8; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent& e){auto* key=dynamic_cast<Salix::KeyReleasedEvent*>(&e); REQUIRE(key!=nullptr); CHECK(key->get_key_code()==SDLK_F8);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): moved->get_x()==doctest::Approx(-74.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 mouse motion preserves signed coordinates") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_MOUSEMOTION; event.motion.x=-74; event.motion.y=78; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent& e){auto* moved=dynamic_cast<Salix::MouseMovedEvent*>(&e); REQUIRE(moved!=nullptr); CHECK(moved->get_x()==doctest::Approx(-74.0f)); CHECK(moved->get_y()==doctest::Approx(78.0f));}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): wheel->get_x_offset()==doctest::Approx(7.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 mouse wheel preserves both axes") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_MOUSEWHEEL; event.wheel.x=7; event.wheel.y=-8; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent& e){auto* wheel=dynamic_cast<Salix::MouseScrolledEvent*>(&e); REQUIRE(wheel!=nullptr); CHECK(wheel->get_x_offset()==doctest::Approx(7.0f)); CHECK(wheel->get_y_offset()==doctest::Approx(-8.0f));}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): button->get_mouse_button()==SDL_BUTTON_LEFT.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 mouse button down preserves left button") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_MOUSEBUTTONDOWN; event.button.button=SDL_BUTTON_LEFT; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent& e){auto* button=dynamic_cast<Salix::MouseButtonPressedEvent*>(&e); REQUIRE(button!=nullptr); CHECK(button->get_mouse_button()==SDL_BUTTON_LEFT);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): button->get_mouse_button()==SDL_BUTTON_RIGHT.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 mouse button up preserves right button") { Salix::SDLEventPoller poller; SDL_Event event{}; event.type=SDL_MOUSEBUTTONUP; event.button.button=SDL_BUTTON_RIGHT; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent& e){auto* button=dynamic_cast<Salix::MouseButtonReleasedEvent*>(&e); REQUIRE(button!=nullptr); CHECK(button->get_mouse_button()==SDL_BUTTON_RIGHT);}); }
    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): raw==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7478 user event remains raw only") { Salix::SDLEventPoller poller; int raw=0,translated=0; poller.register_raw_event_callback([&](void*){++raw;}); SDL_Event event{}; event.type=SDL_USEREVENT; event.user.code=7478; REQUIRE(SDL_PushEvent(&event)==1); poller.poll_events([&](Salix::IEvent&){++translated;}); CHECK(raw==1); CHECK(translated==0); }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch7678") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): a==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 two raw callbacks both observe one user event") {
        Salix::SDLEventPoller poller; int a=0,b=0;
        poller.register_raw_event_callback([&](void*){++a;}); poller.register_raw_event_callback([&](void*){++b;});
        SDL_Event e{}; e.type=SDL_USEREVENT; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([](Salix::IEvent&){});
        CHECK(a==1); CHECK(b==1);
    }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): a==0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 unregister one callback leaves second active") {
        Salix::SDLEventPoller poller; int a=0,b=0;
        auto ha=poller.register_raw_event_callback([&](void*){++a;}); poller.register_raw_event_callback([&](void*){++b;});
        poller.unregister_raw_event_callback(ha);
        SDL_Event e{}; e.type=SDL_USEREVENT; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([](Salix::IEvent&){});
        CHECK(a==0); CHECK(b==1);
    }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): calls==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 unregister unknown callback preserves registered callback") {
        Salix::SDLEventPoller poller; int calls=0;
        poller.register_raw_event_callback([&](void*){++calls;}); poller.unregister_raw_event_callback(7678u);
        SDL_Event e{}; e.type=SDL_USEREVENT; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([](Salix::IEvent&){});
        CHECK(calls==1);
    }
    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): calls==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 empty callback and live callback coexist safely") {
        Salix::SDLEventPoller poller; int calls=0;
        poller.register_raw_event_callback({}); poller.register_raw_event_callback([&](void*){++calls;});
        SDL_Event e{}; e.type=SDL_USEREVENT; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([](Salix::IEvent&){});
        CHECK(calls==1);
    }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): raw==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 text input invokes raw callbacks but no translated event") {
        Salix::SDLEventPoller poller; int raw=0,translated=0;
        poller.register_raw_event_callback([&](void*){++raw;});
        SDL_Event e{}; e.type=SDL_TEXTINPUT; e.text.text[0]='X'; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent&){++translated;});
        CHECK(raw==1); CHECK(translated==0);
    }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): translated==0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 non resize window event remains untranslated") {
        Salix::SDLEventPoller poller; int translated=0;
        SDL_Event e{}; e.type=SDL_WINDOWEVENT; e.window.event=SDL_WINDOWEVENT_MOVED; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent&){++translated;});
        CHECK(translated==0);
    }
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): event.get_event_type()==Salix::EventType::WindowResize.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 size changed window event translates resize") {
        Salix::SDLEventPoller poller; int translated=0;
        SDL_Event e{}; e.type=SDL_WINDOWEVENT; e.window.event=SDL_WINDOWEVENT_SIZE_CHANGED; e.window.data1=76; e.window.data2=78; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent& event){++translated; CHECK(event.get_event_type()==Salix::EventType::WindowResize);});
        CHECK(translated==1);
    }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): raw==3.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 three user events invoke raw callback three times") {
        Salix::SDLEventPoller poller; int raw=0;
        poller.register_raw_event_callback([&](void*){++raw;});
        for(int i=0;i<3;++i){ SDL_Event e{}; e.type=SDL_USEREVENT; e.user.code=i; REQUIRE(SDL_PushEvent(&e)==1); }
        poller.poll_events([](Salix::IEvent&){});
        CHECK(raw==3);
    }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): translated==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 mixed translated and untranslated events preserve translated count") {
        Salix::SDLEventPoller poller; int translated=0;
        SDL_Event text{}; text.type=SDL_TEXTINPUT; REQUIRE(SDL_PushEvent(&text)==1);
        SDL_Event key{}; key.type=SDL_KEYDOWN; key.key.keysym.sym=SDLK_a; REQUIRE(SDL_PushEvent(&key)==1);
        SDL_Event user{}; user.type=SDL_USEREVENT; REQUIRE(SDL_PushEvent(&user)==1);
        poller.poll_events([&](Salix::IEvent&){++translated;});
        CHECK(translated==1);
    }
    // QA-006 teaching: poll_events repeatedly SDL_PollEvent drains the native queue, invokes registered raw callbacks then supported translated dispatcher; later empty poll must not replay events.
    // Observable (CHECK): translated==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7678 repeated empty polls remain safe after queue drain") {
        Salix::SDLEventPoller poller; int translated=0;
        SDL_Event e{}; e.type=SDL_KEYUP; e.key.keysym.sym=SDLK_b; REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent&){++translated;});
        poller.poll_events([&](Salix::IEvent&){++translated;});
        CHECK(translated==1);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch7878") {
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 text input reaches two raw callbacks and no translated event") {
        Salix::SDLEventPoller poller; int first=0,second=0,translated=0;
        poller.register_raw_event_callback([&](void*){++first;});
        poller.register_raw_event_callback([&](void*){++second;});
        SDL_Event e{};e.type=SDL_TEXTINPUT;e.text.text[0]='7';REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent&){++translated;});
        CHECK(first==1);CHECK(second==1);CHECK(translated==0);
    }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): live==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 text input skips empty raw callback but invokes live peer") {
        Salix::SDLEventPoller poller;Salix::RawEventCallback empty{};int live=0,translated=0;
        poller.register_raw_event_callback(empty);poller.register_raw_event_callback([&](void*){++live;});
        SDL_Event e{};e.type=SDL_TEXTINPUT;e.text.text[0]='8';REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent&){++translated;});
        CHECK(live==1);CHECK(translated==0);
    }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): first==0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 unregistering first raw callback preserves second callback delivery") {
        Salix::SDLEventPoller poller;int first=0,second=0;
        const auto h=poller.register_raw_event_callback([&](void*){++first;});
        poller.register_raw_event_callback([&](void*){++second;});poller.unregister_raw_event_callback(h);
        SDL_Event e{};e.type=SDL_USEREVENT;e.user.code=7878;REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([](Salix::IEvent&){});
        CHECK(first==0);CHECK(second==1);
    }
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): raw==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 non resize window event remains raw only") {
        Salix::SDLEventPoller poller;int raw=0,translated=0;poller.register_raw_event_callback([&](void*){++raw;});
        SDL_Event e{};e.type=SDL_WINDOWEVENT;e.window.event=SDL_WINDOWEVENT_FOCUS_GAINED;REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent&){++translated;});
        CHECK(raw==1);CHECK(translated==0);
    }
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): resize->get_width()==0u.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 zero sized window event translates exact zero dimensions") {
        Salix::SDLEventPoller poller;int translated=0;
        SDL_Event e{};e.type=SDL_WINDOWEVENT;e.window.event=SDL_WINDOWEVENT_SIZE_CHANGED;e.window.data1=0;e.window.data2=0;REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent& event){++translated;auto* resize=dynamic_cast<Salix::WindowResizeEvent*>(&event);REQUIRE(resize!=nullptr);CHECK(resize->get_width()==0u);CHECK(resize->get_height()==0u);});
        CHECK(translated==1);
    }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): moved->get_x()==doctest::Approx(0.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 zero coordinate mouse motion translates exactly") {
        Salix::SDLEventPoller poller;int translated=0;
        SDL_Event e{};e.type=SDL_MOUSEMOTION;e.motion.x=0;e.motion.y=0;REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent& event){++translated;auto* moved=dynamic_cast<Salix::MouseMovedEvent*>(&event);REQUIRE(moved!=nullptr);CHECK(moved->get_x()==doctest::Approx(0.0f));CHECK(moved->get_y()==doctest::Approx(0.0f));});
        CHECK(translated==1);
    }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): wheel->get_x_offset()==doctest::Approx(0.0f).
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 zero mouse wheel translates both zero axes") {
        Salix::SDLEventPoller poller;int translated=0;
        SDL_Event e{};e.type=SDL_MOUSEWHEEL;e.wheel.x=0;e.wheel.y=0;REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent& event){++translated;auto* wheel=dynamic_cast<Salix::MouseScrolledEvent*>(&event);REQUIRE(wheel!=nullptr);CHECK(wheel->get_x_offset()==doctest::Approx(0.0f));CHECK(wheel->get_y_offset()==doctest::Approx(0.0f));});
        CHECK(translated==1);
    }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code()==SDLK_F12.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 F12 keydown translates nonrepeat flag") {
        Salix::SDLEventPoller poller;
        SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_F12;e.key.repeat=0;REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent& event){auto* key=dynamic_cast<Salix::KeyPressedEvent*>(&event);REQUIRE(key!=nullptr);CHECK(key->get_key_code()==SDLK_F12);CHECK_FALSE(key->was_repeated());});
    }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): key->get_key_code()==SDLK_F12.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 F12 keydown translates repeat flag") {
        Salix::SDLEventPoller poller;
        SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_F12;e.key.repeat=1;REQUIRE(SDL_PushEvent(&e)==1);
        poller.poll_events([&](Salix::IEvent& event){auto* key=dynamic_cast<Salix::KeyPressedEvent*>(&event);REQUIRE(key!=nullptr);CHECK(key->get_key_code()==SDLK_F12);CHECK(key->was_repeated());});
    }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): types[0]==Salix::EventType::MouseMoved.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch7878 mixed text motion and key queue preserves translated order") {
        Salix::SDLEventPoller poller;std::vector<Salix::EventType> types;int raw=0;poller.register_raw_event_callback([&](void*){++raw;});
        SDL_Event text{};text.type=SDL_TEXTINPUT;REQUIRE(SDL_PushEvent(&text)==1);
        SDL_Event motion{};motion.type=SDL_MOUSEMOTION;motion.motion.x=7;motion.motion.y=8;REQUIRE(SDL_PushEvent(&motion)==1);
        SDL_Event key{};key.type=SDL_KEYUP;key.key.keysym.sym=SDLK_F7;REQUIRE(SDL_PushEvent(&key)==1);
        poller.poll_events([&](Salix::IEvent& e){types.push_back(e.get_event_type());});
        REQUIRE(types.size()==2);CHECK(types[0]==Salix::EventType::MouseMoved);CHECK(types[1]==Salix::EventType::KeyReleased);CHECK(raw==3);
    }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch8078") {
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text input empty payload remains raw only") { Salix::SDLEventPoller p; int raw=0,translated=0; p.register_raw_event_callback([&](void*){++raw;}); SDL_Event e{};e.type=SDL_TEXTINPUT;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent&){++translated;});CHECK(raw==1);CHECK(translated==0); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text input ASCII payload remains raw only") { Salix::SDLEventPoller p; int raw=0,translated=0; p.register_raw_event_callback([&](void*){++raw;}); SDL_Event e{};e.type=SDL_TEXTINPUT;e.text.text[0]='A';REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent&){++translated;});CHECK(raw==1);CHECK(translated==0); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): raw==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text input digit payload remains raw only") { Salix::SDLEventPoller p; int raw=0,translated=0; p.register_raw_event_callback([&](void*){++raw;}); SDL_Event e{};e.type=SDL_TEXTINPUT;e.text.text[0]='8';REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent&){++translated;});CHECK(raw==1);CHECK(translated==0); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): a==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text input two callbacks both receive raw event") { Salix::SDLEventPoller p; int a=0,b=0; p.register_raw_event_callback([&](void*){++a;});p.register_raw_event_callback([&](void*){++b;});SDL_Event e{};e.type=SDL_TEXTINPUT;e.text.text[0]='X';REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([](Salix::IEvent&){});CHECK(a==1);CHECK(b==1); }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): live==1.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text input skips empty raw callback") { Salix::SDLEventPoller p; int live=0; p.register_raw_event_callback({});p.register_raw_event_callback([&](void*){++live;});SDL_Event e{};e.type=SDL_TEXTINPUT;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([](Salix::IEvent&){});CHECK(live==1); }
    // QA-006 teaching: Raw callback map assigns nonreused monotonic handles under mutex; unregister by handle is safe for absent entries, empty callbacks skipped. Borrow the SDL_Event only within callback; don't retain its stack pointer.
    // Observable (CHECK): raw==0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text input after unregister has no raw delivery") { Salix::SDLEventPoller p; int raw=0; auto h=p.register_raw_event_callback([&](void*){++raw;});p.unregister_raw_event_callback(h);SDL_Event e{};e.type=SDL_TEXTINPUT;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([](Salix::IEvent&){});CHECK(raw==0); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): translated==0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 two text events remain untranslated") { Salix::SDLEventPoller p; int translated=0;for(int i=0;i<2;++i){SDL_Event e{};e.type=SDL_TEXTINPUT;e.text.text[0]=static_cast<char>('a'+i);REQUIRE(SDL_PushEvent(&e)==1);}p.poll_events([&](Salix::IEvent&){++translated;});CHECK(translated==0); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): e.get_event_type()==Salix::EventType::WindowClose.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text then quit preserves one translated event") { Salix::SDLEventPoller p; int translated=0;SDL_Event t{};t.type=SDL_TEXTINPUT;REQUIRE(SDL_PushEvent(&t)==1);SDL_Event q{};q.type=SDL_QUIT;REQUIRE(SDL_PushEvent(&q)==1);p.poll_events([&](Salix::IEvent& e){++translated;CHECK(e.get_event_type()==Salix::EventType::WindowClose);});CHECK(translated==1); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): e.get_event_type()==Salix::EventType::WindowResize.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 text then resize preserves one translated resize") { Salix::SDLEventPoller p; int translated=0;SDL_Event t{};t.type=SDL_TEXTINPUT;REQUIRE(SDL_PushEvent(&t)==1);SDL_Event r{};r.type=SDL_WINDOWEVENT;r.window.event=SDL_WINDOWEVENT_RESIZED;r.window.data1=80;r.window.data2=78;REQUIRE(SDL_PushEvent(&r)==1);p.poll_events([&](Salix::IEvent& e){++translated;CHECK(e.get_event_type()==Salix::EventType::WindowResize);});CHECK(translated==1); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): translated==0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8078 drained text queue permits empty second poll") { Salix::SDLEventPoller p; int translated=0;SDL_Event t{};t.type=SDL_TEXTINPUT;REQUIRE(SDL_PushEvent(&t)==1);p.poll_events([&](Salix::IEvent&){++translated;});p.poll_events([&](Salix::IEvent&){++translated;});CHECK(translated==0); }
}

TEST_SUITE("Salix::events::SDLEventPollerBatch8378") {
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::WindowClose.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 quit event dispatches exactly once") { Salix::SDLEventPoller p;int n=0;SDL_Event e{};e.type=SDL_QUIT;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){++n;CHECK(x.get_event_type()==Salix::EventType::WindowClose);});CHECK(n==1); }
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): r->get_width()==83u.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 resized event dispatches exact dimensions") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_WINDOWEVENT;e.window.event=SDL_WINDOWEVENT_RESIZED;e.window.data1=83;e.window.data2=78;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){auto* r=dynamic_cast<Salix::WindowResizeEvent*>(&x);REQUIRE(r);CHECK(r->get_width()==83u);CHECK(r->get_height()==78u);}); }
    // QA-006 teaching: SDL_QUIT maps to WindowClose; resized/size-changed window events map to unsigned dimension payload. Queue test injects native SDL events, not a physical window action.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::WindowResize.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 size changed event dispatches exact dimensions") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_WINDOWEVENT;e.window.event=SDL_WINDOWEVENT_SIZE_CHANGED;e.window.data1=837;e.window.data2=878;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){CHECK(x.get_event_type()==Salix::EventType::WindowResize);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::KeyPressed.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 keydown dispatches pressed event") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_F8;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){CHECK(x.get_event_type()==Salix::EventType::KeyPressed);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::KeyReleased.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 keyup dispatches released event") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_KEYUP;e.key.keysym.sym=SDLK_F8;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){CHECK(x.get_event_type()==Salix::EventType::KeyReleased);}); }
    // QA-006 teaching: SDL_TEXTINPUT is delivered to raw callbacks only, with no translated IEvent. Unrecognized SDL/window types are not invented as application events, and the queue still drains.
    // Observable (CHECK): n==0.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 text input remains untranslated") { Salix::SDLEventPoller p;int n=0;SDL_Event e{};e.type=SDL_TEXTINPUT;e.text.text[0]='8';REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent&){++n;});CHECK(n==0); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::MouseMoved.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 mouse motion dispatches moved event") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_MOUSEMOTION;e.motion.x=83;e.motion.y=78;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){CHECK(x.get_event_type()==Salix::EventType::MouseMoved);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::MouseButtonPressed.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 mouse down dispatches pressed event") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_MOUSEBUTTONDOWN;e.button.button=SDL_BUTTON_LEFT;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){CHECK(x.get_event_type()==Salix::EventType::MouseButtonPressed);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::MouseButtonReleased.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 mouse up dispatches released event") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_MOUSEBUTTONUP;e.button.button=SDL_BUTTON_RIGHT;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){CHECK(x.get_event_type()==Salix::EventType::MouseButtonReleased);}); }
    // QA-006 teaching: Poller translates native key/button/motion/wheel payload to corresponding concrete event, preserving key repeat, coordinates or button code. Raw callback precedes translated dispatch, and test observes queued SDL input rather than physical hardware.
    // Observable (CHECK): x.get_event_type()==Salix::EventType::MouseScrolled.
    TEST_CASE_FIXTURE(Batch3447SDLEventQueueFixture, "batch8378 mouse wheel dispatches scrolled event") { Salix::SDLEventPoller p;SDL_Event e{};e.type=SDL_MOUSEWHEEL;e.wheel.x=8;e.wheel.y=-3;REQUIRE(SDL_PushEvent(&e)==1);p.poll_events([&](Salix::IEvent& x){CHECK(x.get_event_type()==Salix::EventType::MouseScrolled);}); }
}

