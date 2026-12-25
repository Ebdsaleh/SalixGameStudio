// QA-006 suite contract: EventManager owns queued unique_ptr<IEvent> (reference dispatch clones), borrows subscriber pointers, and defers delivery until process_queue. Null/blocked events do not enqueue; subscriptions deduplicate by category and pointer. Each eligible category uses a copied listener list, so callback subscribe/unsubscribe does not invalidate its current iteration. handled stops subsequent delivery for that event after listener dispatch; processing drains the queue.
// =================================================================================
// Filename:    src/Tests/SalixEngine/events/EventManager.test.cpp
// Description: Contains unit tests for the EventManager.
// ================================================================================= 

#include <doctest.h>
#include <Salix/events/EventManager.h>
// Include the new reusable mock header file.
#include <Tests/SalixEngine/mocking/events/MockEventSystem.h>

namespace Salix {

    TEST_SUITE("Salix::events::EventManager") {

        // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
        // Observable (CHECK): listener.event_received == true.
        TEST_CASE("a subscribed listener receives a dispatched event") {
            // ARRANGE
            EventManager event_manager;
            MockListener listener;
            auto mock_event = std::make_unique<MockEvent>();

            // ACT
            event_manager.subscribe(EventCategory::Application, &listener);
            event_manager.dispatch(std::move(mock_event));
            event_manager.process_queue();

            // ASSERT
            CHECK(listener.event_received == true);
        }

        // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
        // Observable (CHECK): listener.event_received == false.
        TEST_CASE("an unsubscribed listener does not receive events") {
            // ARRANGE
            EventManager event_manager;
            MockListener listener;
            auto mock_event = std::make_unique<MockEvent>();

            event_manager.subscribe(EventCategory::Application, &listener);
            
            // ACT
            event_manager.unsubscribe(EventCategory::Application, &listener);
            event_manager.dispatch(std::move(mock_event));
            event_manager.process_queue();

            // ASSERT
            CHECK(listener.event_received == false);
        }

        // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
        // Observable (CHECK): listener1.event_received == true.
        TEST_CASE("a handled event is not dispatched to other listeners") {
            // ARRANGE
            EventManager event_manager;
            auto mock_event = std::make_unique<MockEvent>();
            MockListener listener1;
            MockListener listener2;

            // --- CORRECTED LOGIC ---
            // Assign a lambda to the handler variable, not the function itself.
            listener1.on_event_handler = [&](IEvent& event) {
                event.handled = true;
                listener1.event_received = true;
            };

            // ACT
            event_manager.subscribe(EventCategory::Application, &listener1);
            event_manager.subscribe(EventCategory::Application, &listener2);
            event_manager.dispatch(std::move(mock_event));
            event_manager.process_queue();

            // ASSERT
            CHECK(listener1.event_received == true);
            CHECK(listener2.event_received == false);
        }

        // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
        // Observable (CHECK): event_manager.is_queue_empty() == true.
        TEST_CASE("helper methods and overloads work correctly") {
            // ARRANGE
            EventManager event_manager;
            MockListener listener;
            MockEvent mock_event_on_stack;

            // ASSERT
            CHECK(event_manager.is_queue_empty() == true);

            // ACT
            event_manager.subscribe(EventCategory::Application, &listener);
            event_manager.dispatch(mock_event_on_stack);

            // ASSERT
            CHECK(event_manager.is_queue_empty() == false);
            event_manager.process_queue();
            CHECK(event_manager.is_queue_empty() == true);
            CHECK(listener.event_received == true);
        }
        // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
        // Observable (CHECK): event_manager.is_queue_empty() == true.
        TEST_CASE("a blocking event is not added to the queue") {
            // ARRANGE
            EventManager event_manager;
            MockListener listener;
            auto blocking_event = std::make_unique<MockBlockingEvent>();

            // ACT
            event_manager.subscribe(EventCategory::Application, &listener);
            event_manager.dispatch(std::move(blocking_event)); // Dispatch the blocking event

            // ASSERT
            // The queue should still be empty because the event was blocked before being added.
            CHECK(event_manager.is_queue_empty() == true);

            // ACT (continued)
            event_manager.process_queue(); // Process the (empty) queue

            // ASSERT
            // The listener should not have received the event.
            CHECK(listener.event_received == false);
        }
    }

} // namespace Salix

// Cross-category and multi-listener queue contracts (no Editor components required).
namespace {
    class AdditionalMultiCategoryEvent final : public Salix::IEvent {
    public:
        Salix::EventType get_event_type() const override { return Salix::EventType::AppTick; }
        const char* get_name() const override { return "AdditionalMultiCategoryEvent"; }
        int get_category_flags() const override { return Salix::EventCategory::Application | Salix::EventCategory::Editor; }
        std::unique_ptr<Salix::IEvent> clone() const override { return std::make_unique<AdditionalMultiCategoryEvent>(*this); }
    };
}

TEST_SUITE("Salix::events::EventManagerAdditional") {
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): ac == 1.
    TEST_CASE("event manager two listeners in one category both receive an unhandled event") {
        Salix::EventManager manager;
        Salix::MockListener a, b;
        int ac = 0, bc = 0;
        a.on_event_handler = [&](Salix::IEvent&) { ++ac; };
        b.on_event_handler = [&](Salix::IEvent&) { ++bc; };
        manager.subscribe(Salix::EventCategory::Application, &a);
        manager.subscribe(Salix::EventCategory::Application, &b);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(ac == 1);
        CHECK(bc == 1);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): ac == 2.
    TEST_CASE("event manager two queued events each reach both eligible listeners") {
        Salix::EventManager manager;
        Salix::MockListener a, b;
        int ac = 0, bc = 0;
        a.on_event_handler = [&](Salix::IEvent&) { ++ac; };
        b.on_event_handler = [&](Salix::IEvent&) { ++bc; };
        manager.subscribe(Salix::EventCategory::Application, &a);
        manager.subscribe(Salix::EventCategory::Application, &b);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(ac == 2);
        CHECK(bc == 2);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_FALSE): stranger.event_received.
    TEST_CASE("event manager unsubscribing an unknown listener does not remove another subscriber") {
        Salix::EventManager manager;
        Salix::MockListener subscribed, stranger;
        manager.subscribe(Salix::EventCategory::Application, &subscribed);
        manager.unsubscribe(Salix::EventCategory::Application, &stranger);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(subscribed.event_received);
        CHECK_FALSE(stranger.event_received);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): listener.event_received.
    TEST_CASE("event manager unsubscribing an unknown category preserves application subscription") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Editor, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(listener.event_received);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): received == 2.
    TEST_CASE("event manager multi-category event reaches one listener for each category subscription") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int received = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++received; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Editor, &listener);
        manager.dispatch(std::make_unique<AdditionalMultiCategoryEvent>());
        manager.process_queue();
        CHECK(received == 2);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): later_received == 0.
    TEST_CASE("event manager handled multi-category event does not leak into later categories") {
        Salix::EventManager manager;
        Salix::MockListener first, later;
        int later_received = 0;
        first.on_event_handler = [&](Salix::IEvent& e) { e.handled = true; };
        later.on_event_handler = [&](Salix::IEvent&) { ++later_received; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Editor, &later);
        manager.dispatch(std::make_unique<AdditionalMultiCategoryEvent>());
        manager.process_queue();
        CHECK(later_received == 0);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): count == 2.
    TEST_CASE("event manager handling first queued event leaves later queued events independently handled") {
        Salix::EventManager manager;
        Salix::MockListener handler, observer;
        int count = 0;
        handler.on_event_handler = [&](Salix::IEvent& e) { if (++count == 1) e.handled = true; };
        int observers = 0;
        observer.on_event_handler = [&](Salix::IEvent&) { ++observers; };
        manager.subscribe(Salix::EventCategory::Application, &handler);
        manager.subscribe(Salix::EventCategory::Application, &observer);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(count == 2);
        CHECK(observers == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("event manager resubscribing after unsubscribe restores exactly one delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): beta.is_queue_empty().
    TEST_CASE("event manager separate managers never deliver an event through the other manager") {
        Salix::EventManager alpha, beta;
        Salix::MockListener a, b;
        alpha.subscribe(Salix::EventCategory::Application, &a);
        beta.subscribe(Salix::EventCategory::Application, &b);
        alpha.dispatch(std::make_unique<Salix::MockEvent>());
        alpha.process_queue();
        CHECK(a.event_received);
        CHECK_FALSE(b.event_received);
        CHECK(beta.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("event manager empty process and subsequently added events preserve queue readiness") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.process_queue();
        CHECK(manager.is_queue_empty());
        CHECK_FALSE(listener.event_received);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
        CHECK(listener.event_received);
    }
}

// Queue timing and listener-ownership regressions without live Editor objects.
TEST_SUITE("Salix::events::EventManagerAdditional20261019") {
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("events extended large queue remains deferred until processing and then drains entirely") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int count=0;
        listener.on_event_handler=[&](Salix::IEvent&){ ++count; };
        manager.subscribe(Salix::EventCategory::Application,&listener);
        for(int i=0;i<32;++i) manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK(count==0);
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(count==32);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): count==1.
    TEST_CASE("events extended second process without new dispatch must not replay delivered events") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int count=0;
        listener.on_event_handler=[&](Salix::IEvent&){ ++count; };
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        manager.process_queue();
        CHECK(count==1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("events extended unsubscribing before queued delivery prevents any notifications") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.unsubscribe(Salix::EventCategory::Application,&listener);
        manager.process_queue();
        CHECK_FALSE(listener.event_received);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("events extended subscribing after an event is queued makes it visible at processing time") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.process_queue();
        CHECK(listener.event_received);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): count==3.
    TEST_CASE("events extended duplicating a subscription cannot multiply event deliveries") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int count=0;
        listener.on_event_handler=[&](Salix::IEvent&){ ++count; };
        for(int i=0;i<5;++i)manager.subscribe(Salix::EventCategory::Application,&listener);
        for(int i=0;i<3;++i)manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(count==3);
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): count==1.
    TEST_CASE("events extended self unsubscription during delivery applies to later queued events") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int count=0;
        listener.on_event_handler=[&](Salix::IEvent&){ ++count; manager.unsubscribe(Salix::EventCategory::Application,&listener); };
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(count==1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): second.is_queue_empty().
    TEST_CASE("events extended two distinct managers keep deferred queues independent") {
        Salix::EventManager first,second;
        Salix::MockListener listener_a,listener_b;
        first.subscribe(Salix::EventCategory::Application,&listener_a);
        second.subscribe(Salix::EventCategory::Application,&listener_b);
        first.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK(second.is_queue_empty());
        second.process_queue();
        CHECK_FALSE(listener_b.event_received);
        first.process_queue();
        CHECK(listener_a.event_received);
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): count==1.
    TEST_CASE("events extended blocking a queued event does not prevent later normal delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int count=0;
        listener.on_event_handler=[&](Salix::IEvent&){ ++count; };
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(count==1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls==2.
    TEST_CASE("events extended a handled event stops later listeners but the next event still arrives") {
        Salix::EventManager manager;
        Salix::MockListener first,second;
        int first_calls=0,second_calls=0;
        first.on_event_handler=[&](Salix::IEvent& event){ ++first_calls; if(first_calls==1)event.handled=true; };
        second.on_event_handler=[&](Salix::IEvent&){ ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.subscribe(Salix::EventCategory::Application,&second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls==2);
        CHECK(second_calls==1);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK): count==0.
    TEST_CASE("events extended dispatching by reference clones an event before stack lifetime ends") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int count=0;
        listener.on_event_handler=[&](Salix::IEvent&){ ++count; };
        manager.subscribe(Salix::EventCategory::Application,&listener);
        { const Salix::MockEvent local; manager.dispatch(local); }
        CHECK(count==0);
        manager.process_queue();
        CHECK(count==1);
        CHECK(manager.is_queue_empty());
    }
}

// Additional diagnostic and deferred-delivery contracts.
#include <vector>
namespace { class Batch647NumberedEvent final : public Salix::IEvent {
public:
    explicit Batch647NumberedEvent(int n):value(n){}
    Salix::EventType get_event_type() const override{return Salix::EventType::AppTick;}
    const char* get_name() const override{return "Batch647NumberedEvent";}
    int get_category_flags() const override{return static_cast<int>(Salix::EventCategory::Application);}
    std::unique_ptr<Salix::IEvent> clone() const override{return std::make_unique<Batch647NumberedEvent>(*this);}
    int value;
}; }
TEST_SUITE("Salix::events::EventManagerBatch647") {
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): (calls==std::vector<int>{1,2,3}).
    TEST_CASE("an unhandled event is delivered to all eligible listeners in order") {
        Salix::EventManager manager; Salix::MockListener first,second,third;
        std::vector<int> calls;
        first.on_event_handler=[&](Salix::IEvent&){calls.push_back(1);};
        second.on_event_handler=[&](Salix::IEvent&){calls.push_back(2);};
        third.on_event_handler=[&](Salix::IEvent&){calls.push_back(3);};
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.subscribe(Salix::EventCategory::Application,&second);
        manager.subscribe(Salix::EventCategory::Application,&third);
        manager.dispatch(std::make_unique<Salix::MockEvent>());manager.process_queue();
        CHECK((calls==std::vector<int>{1,2,3}));
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): a==1.
    TEST_CASE("a handler in the middle stops later listeners for the same event") {
        Salix::EventManager manager; Salix::MockListener first,second,third;
        int a=0,b=0,c=0;
        first.on_event_handler=[&](Salix::IEvent&){++a;};
        second.on_event_handler=[&](Salix::IEvent& e){++b;e.handled=true;};
        third.on_event_handler=[&](Salix::IEvent&){++c;};
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.subscribe(Salix::EventCategory::Application,&second);
        manager.subscribe(Salix::EventCategory::Application,&third);
        manager.dispatch(std::make_unique<Salix::MockEvent>());manager.process_queue();
        CHECK(a==1);CHECK(b==1);CHECK(c==0);
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): calls==1.
    TEST_CASE("unsubscribing a later listener while processing preserves current snapshot") {
        Salix::EventManager manager; Salix::MockListener first,later;
        int calls=0;
        first.on_event_handler=[&](Salix::IEvent&){manager.unsubscribe(Salix::EventCategory::Application,&later);};
        later.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.subscribe(Salix::EventCategory::Application,&later);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls==1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): late_calls==1.
    TEST_CASE("a newly subscribed listener receives later queued events not the current snapshot") {
        Salix::EventManager manager;Salix::MockListener first,late;
        int late_calls=0;
        first.on_event_handler=[&](Salix::IEvent&){manager.subscribe(Salix::EventCategory::Application,&late);};
        late.on_event_handler=[&](Salix::IEvent&){++late_calls;};
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(late_calls==1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("a queue with no subscribers drains every pending event") {
        Salix::EventManager manager;
        for(int i=0;i<16;++i)manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("removing all listeners leaves later events queued then harmlessly consumed") {
        Salix::EventManager manager;Salix::MockListener first,second;
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.subscribe(Salix::EventCategory::Application,&second);
        manager.unsubscribe(Salix::EventCategory::Application,&first);
        manager.unsubscribe(Salix::EventCategory::Application,&second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK_FALSE(first.event_received);CHECK_FALSE(second.event_received);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): deliveries==1.
    TEST_CASE("the same listener can unsubscribe then subscribe and receive only once") {
        Salix::EventManager manager;Salix::MockListener listener;
        int deliveries=0;listener.on_event_handler=[&](Salix::IEvent&){++deliveries;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.unsubscribe(Salix::EventCategory::Application,&listener);
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(deliveries==1);
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("blocking is event-local and never discards the pending normal event") {
        Salix::EventManager manager;Salix::MockListener listener;
        int count=0;listener.on_event_handler=[&](Salix::IEvent&){++count;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(count==1);CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): (observed==std::vector<int>{7,1,42,-3}).
    TEST_CASE("queued events are received in the exact order they were dispatched") {
        Salix::EventManager manager;Salix::MockListener listener;
        std::vector<int> observed;
        listener.on_event_handler=[&](Salix::IEvent& e){observed.push_back(static_cast<Batch647NumberedEvent&>(e).value);};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        for(int value:{7,1,42,-3})manager.dispatch(std::make_unique<Batch647NumberedEvent>(value));
        manager.process_queue();
        CHECK((observed==std::vector<int>{7,1,42,-3}));
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK): seen==-1.
    TEST_CASE("stack event dispatch clones payload before its original scope ends") {
        Salix::EventManager manager;Salix::MockListener listener;
        int seen=-1;
        listener.on_event_handler=[&](Salix::IEvent& e){seen=static_cast<Batch647NumberedEvent&>(e).value;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        {const Batch647NumberedEvent temporary(902);manager.dispatch(temporary);}
        CHECK(seen==-1);
        manager.process_queue();
        CHECK(seen==902);
    }
}

namespace {
class Batch947EditorOnlyEvent final : public Salix::IEvent {
public:
    Salix::EventType get_event_type() const override { return Salix::EventType::EditorOnHierarchyChanged; }
    const char* get_name() const override { return "Batch947EditorOnlyEvent"; }
    int get_category_flags() const override { return static_cast<int>(Salix::EventCategory::Editor); }
    std::unique_ptr<Salix::IEvent> clone() const override { return std::make_unique<Batch947EditorOnlyEvent>(*this); }
};

class Batch947DualCategoryEvent final : public Salix::IEvent {
public:
    Salix::EventType get_event_type() const override { return Salix::EventType::AppUpdate; }
    const char* get_name() const override { return "Batch947DualCategoryEvent"; }
    int get_category_flags() const override { return Salix::EventCategory::Application | Salix::EventCategory::Editor; }
    std::unique_ptr<Salix::IEvent> clone() const override { return std::make_unique<Batch947DualCategoryEvent>(*this); }
};
}

TEST_SUITE("Salix::events::EventManagerBatch947") {
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 2.
    TEST_CASE("one listener subscribed to both matching categories receives a dual-category event twice") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Editor, &listener);
        manager.dispatch(std::make_unique<Batch947DualCategoryEvent>());
        manager.process_queue();
        CHECK(calls == 2);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("unsubscribing one matching category leaves the other dual-category delivery intact") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Editor, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Batch947DualCategoryEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 2.
    TEST_CASE("duplicate subscriptions remain deduplicated independently in each category") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        for (int i = 0; i < 4; ++i) {
            manager.subscribe(Salix::EventCategory::Application, &listener);
            manager.subscribe(Salix::EventCategory::Editor, &listener);
        }
        manager.dispatch(std::make_unique<Batch947DualCategoryEvent>());
        manager.process_queue();
        CHECK(calls == 2);
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("application listener ignores an editor-only event") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Batch947EditorOnlyEvent>());
        manager.process_queue();
        CHECK_FALSE(listener.event_received);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK_FALSE): application.event_received.
    TEST_CASE("editor listener receives editor-only event without application subscription") {
        Salix::EventManager manager;
        Salix::MockListener editor;
        Salix::MockListener application;
        manager.subscribe(Salix::EventCategory::Editor, &editor);
        manager.subscribe(Salix::EventCategory::Application, &application);
        manager.dispatch(std::make_unique<Batch947EditorOnlyEvent>());
        manager.process_queue();
        CHECK(editor.event_received);
        CHECK_FALSE(application.event_received);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): editor_calls == 1.
    TEST_CASE("mixed category queue routes each event only to its eligible listener") {
        Salix::EventManager manager;
        Salix::MockListener editor, application;
        int editor_calls = 0, application_calls = 0;
        editor.on_event_handler = [&](Salix::IEvent&) { ++editor_calls; };
        application.on_event_handler = [&](Salix::IEvent&) { ++application_calls; };
        manager.subscribe(Salix::EventCategory::Editor, &editor);
        manager.subscribe(Salix::EventCategory::Application, &application);
        manager.dispatch(std::make_unique<Batch947EditorOnlyEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(editor_calls == 1);
        CHECK(application_calls == 1);
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): calls == 1.
    TEST_CASE("unsubscribing an unknown application listener cannot remove editor subscription") {
        Salix::EventManager manager;
        Salix::MockListener subscribed, unknown;
        int calls = 0;
        subscribed.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Editor, &subscribed);
        manager.unsubscribe(Salix::EventCategory::Application, &unknown);
        manager.dispatch(std::make_unique<Batch947EditorOnlyEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (REQUIRE_FALSE): source.handled.
    TEST_CASE("stack blocking dispatch marks only its clone and leaves source state unchanged") {
        Salix::EventManager manager;
        Salix::MockBlockingEvent source;
        REQUIRE_FALSE(source.handled);
        manager.dispatch(source);
        CHECK_FALSE(source.handled);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): calls == 1.
    TEST_CASE("blocking event queued first cannot prevent a later normal event from delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("repeated empty processing preserves subscriptions for future delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        for (int i = 0; i < 5; ++i) {
            manager.process_queue();
            CHECK(manager.is_queue_empty());
        }
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }
}

TEST_SUITE("Salix::events::EventManagerBatch2347") {
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==1.
    TEST_CASE("batch2347 duplicate subscription in one category delivers exactly once") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener); manager.subscribe(Salix::EventCategory::Application,&listener); manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==1);
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==0.
    TEST_CASE("batch2347 unsubscribe removes listener from category until explicitly resubscribed") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener); manager.unsubscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==0);
        manager.subscribe(Salix::EventCategory::Application,&listener); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==1);
    }
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2347 empty queue processing remains empty") {
        Salix::EventManager manager; CHECK(manager.is_queue_empty()); CHECK_NOTHROW(manager.process_queue()); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch2347 const reference dispatch queues a clone rather than delivering synchronously") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;}; manager.subscribe(Salix::EventCategory::Application,&listener);
        Salix::MockEvent event; manager.dispatch(event); CHECK(calls==0); CHECK_FALSE(manager.is_queue_empty()); manager.process_queue(); CHECK(calls==1); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls==1.
    TEST_CASE("batch2347 handled first listener prevents second listener in same category") {
        Salix::EventManager manager; Salix::MockListener first,second; int first_calls=0,second_calls=0;
        first.on_event_handler=[&](Salix::IEvent& e){++first_calls; e.handled=true;}; second.on_event_handler=[&](Salix::IEvent&){++second_calls;};
        manager.subscribe(Salix::EventCategory::Application,&first); manager.subscribe(Salix::EventCategory::Application,&second);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(first_calls==1); CHECK(second_calls==0);
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): calls==2.
    TEST_CASE("batch2347 one handled event does not prevent later queued event from processing") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0;
        listener.on_event_handler=[&](Salix::IEvent& e){++calls; if(calls==1)e.handled=true;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue();
        CHECK(calls==2); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2347 blocking unique event is discarded immediately and queue remains empty") {
        Salix::EventManager manager; auto event=std::make_unique<Salix::MockBlockingEvent>(); manager.dispatch(std::move(event)); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2347 unsubscribing nonexistent category from fresh manager is harmless") {
        Salix::EventManager manager; Salix::MockListener listener; CHECK_NOTHROW(manager.unsubscribe(Salix::EventCategory::Editor,&listener)); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): calls==1.
    TEST_CASE("batch2347 subscription survives repeated empty process cycles") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;}; manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.process_queue(); manager.process_queue(); manager.process_queue(); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==1);
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): self_calls==1.
    TEST_CASE("batch2347 listener can unsubscribe itself during notification without invalidating dispatch") {
        Salix::EventManager manager; Salix::MockListener self,other; int self_calls=0,other_calls=0;
        self.on_event_handler=[&](Salix::IEvent&){++self_calls; manager.unsubscribe(Salix::EventCategory::Application,&self);};
        other.on_event_handler=[&](Salix::IEvent&){++other_calls;};
        manager.subscribe(Salix::EventCategory::Application,&self); manager.subscribe(Salix::EventCategory::Application,&other);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(self_calls==1); CHECK(other_calls==1);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(self_calls==1); CHECK(other_calls==2);
    }
}

TEST_SUITE("Salix::events::EventManagerBatch2547") {
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2547 fresh manager begins with empty queue") {
        Salix::EventManager manager; CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch2547 unique event dispatch becomes queued until process") {
        Salix::EventManager manager; manager.dispatch(std::make_unique<Salix::MockEvent>()); CHECK_FALSE(manager.is_queue_empty()); manager.process_queue(); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): source.handled.
    TEST_CASE("batch2547 const event dispatch clones source and leaves source handled state unchanged") {
        Salix::EventManager manager; Salix::MockEvent source; source.handled=false; manager.dispatch(source); CHECK_FALSE(source.handled); CHECK_FALSE(manager.is_queue_empty()); manager.process_queue(); CHECK_FALSE(source.handled);
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==3.
    TEST_CASE("batch2547 one subscribed application listener receives every queued application event") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue(); CHECK(calls==3); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): ac==1.
    TEST_CASE("batch2547 two application listeners each receive one unhandled event") {
        Salix::EventManager manager; Salix::MockListener a,b; int ac=0,bc=0; a.on_event_handler=[&](Salix::IEvent&){++ac;}; b.on_event_handler=[&](Salix::IEvent&){++bc;};
        manager.subscribe(Salix::EventCategory::Application,&a); manager.subscribe(Salix::EventCategory::Application,&b);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(ac==1); CHECK(bc==1);
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): fc==1.
    TEST_CASE("batch2547 handled event stops later listeners for that event only") {
        Salix::EventManager manager; Salix::MockListener first,second; int fc=0,sc=0;
        first.on_event_handler=[&](Salix::IEvent& e){++fc; e.handled=true;}; second.on_event_handler=[&](Salix::IEvent&){++sc;};
        manager.subscribe(Salix::EventCategory::Application,&first); manager.subscribe(Salix::EventCategory::Application,&second);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(fc==1); CHECK(sc==0); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_NOTHROW): manager.unsubscribe(Salix::EventCategory::Application,&listener).
    TEST_CASE("batch2547 unsubscribe followed by repeated unsubscribe remains harmless") {
        Salix::EventManager manager; Salix::MockListener listener; manager.subscribe(Salix::EventCategory::Application,&listener);
        CHECK_NOTHROW(manager.unsubscribe(Salix::EventCategory::Application,&listener)); CHECK_NOTHROW(manager.unsubscribe(Salix::EventCategory::Application,&listener));
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK_FALSE(listener.event_received);
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==0.
    TEST_CASE("batch2547 duplicate subscription remains de-duplicated after one unsubscribe") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener); manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.unsubscribe(Salix::EventCategory::Application,&listener); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==0);
    }
    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2547 blocking event never enters normal processing queue") {
        Salix::EventManager manager; Salix::MockListener listener; manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>()); CHECK(manager.is_queue_empty()); manager.process_queue(); CHECK_FALSE(listener.event_received);
    }
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2547 processing empty queue repeatedly never creates work") {
        Salix::EventManager manager; for(int i=0;i<10;++i){manager.process_queue(); CHECK(manager.is_queue_empty());}
    }
}

TEST_SUITE("Salix::events::EventManagerBatch2647") {
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==1.
    TEST_CASE("batch2647 triple duplicate subscription still delivers one callback") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0;
        listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue();
        CHECK(calls==1);
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==0.
    TEST_CASE("batch2647 unsubscribe after dispatch but before processing suppresses queued delivery") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0;
        listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.unsubscribe(Salix::EventCategory::Application,&listener);
        manager.process_queue(); CHECK(calls==0); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==1.
    TEST_CASE("batch2647 subscribe after dispatch but before processing receives queued event") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0;
        listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.process_queue(); CHECK(calls==1);
    }
    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): calls==1.
    TEST_CASE("batch2647 self unsubscribe affects later queued events but not current callback") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0;
        listener.on_event_handler=[&](Salix::IEvent&){++calls; manager.unsubscribe(Salix::EventCategory::Application,&listener);};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue(); CHECK(calls==1); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): first_calls==2.
    TEST_CASE("batch2647 listener added during callback begins receiving the next queued event") {
        Salix::EventManager manager; Salix::MockListener first,later; int first_calls=0,later_calls=0;
        first.on_event_handler=[&](Salix::IEvent&){++first_calls; manager.subscribe(Salix::EventCategory::Application,&later);};
        later.on_event_handler=[&](Salix::IEvent&){++later_calls;};
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue(); CHECK(first_calls==2); CHECK(later_calls==1);
    }
    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): first_calls==1.
    TEST_CASE("batch2647 removing another listener during callback does not invalidate current notification copy") {
        Salix::EventManager manager; Salix::MockListener first,second; int first_calls=0,second_calls=0;
        first.on_event_handler=[&](Salix::IEvent&){++first_calls; manager.unsubscribe(Salix::EventCategory::Application,&second);};
        second.on_event_handler=[&](Salix::IEvent&){++second_calls;};
        manager.subscribe(Salix::EventCategory::Application,&first); manager.subscribe(Salix::EventCategory::Application,&second);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue();
        CHECK(first_calls==1); CHECK(second_calls==1);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue();
        CHECK(first_calls==2); CHECK(second_calls==1);
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): calls==2.
    TEST_CASE("batch2647 same listener subscribed to two matching categories receives twice while event stays unhandled") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0;
        listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.subscribe(Salix::EventCategory::Editor,&listener);
        manager.dispatch(std::make_unique<AdditionalMultiCategoryEvent>()); manager.process_queue();
        CHECK(calls==2);
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): app_calls==1.
    TEST_CASE("batch2647 handled multi category callback stops later category traversal") {
        Salix::EventManager manager; Salix::MockListener application,editor; int app_calls=0,editor_calls=0;
        application.on_event_handler=[&](Salix::IEvent& event){++app_calls; event.handled=true;};
        editor.on_event_handler=[&](Salix::IEvent&){++editor_calls;};
        manager.subscribe(Salix::EventCategory::Application,&application);
        manager.subscribe(Salix::EventCategory::Editor,&editor);
        manager.dispatch(std::make_unique<AdditionalMultiCategoryEvent>()); manager.process_queue();
        CHECK(app_calls==1); CHECK(editor_calls==0);
    }
    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK): first_calls==1.
    TEST_CASE("batch2647 already handled cloned event still reaches first eligible listener then stops") {
        Salix::EventManager manager; Salix::MockListener first,second; int first_calls=0,second_calls=0;
        first.on_event_handler=[&](Salix::IEvent&){++first_calls;}; second.on_event_handler=[&](Salix::IEvent&){++second_calls;};
        manager.subscribe(Salix::EventCategory::Application,&first); manager.subscribe(Salix::EventCategory::Application,&second);
        Salix::MockEvent source; source.handled=true; manager.dispatch(source); manager.process_queue();
        CHECK(first_calls==1); CHECK(second_calls==0); CHECK(source.handled);
    }
    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2647 blocking event remains discarded even when listener subscribes before and after dispatch") {
        Salix::EventManager manager; Salix::MockListener first,second;
        manager.subscribe(Salix::EventCategory::Application,&first);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        manager.subscribe(Salix::EventCategory::Application,&second);
        CHECK(manager.is_queue_empty()); manager.process_queue();
        CHECK_FALSE(first.event_received); CHECK_FALSE(second.event_received);
    }
}

TEST_SUITE("Salix::events::EventManagerBatch2947") {
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2947 fresh manager starts with an empty queue") {
        Salix::EventManager manager; CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2947 processing fresh empty queue is harmless and remains empty") {
        Salix::EventManager manager; CHECK_NOTHROW(manager.process_queue()); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch2947 queued event with no subscribers is discarded after processing") {
        Salix::EventManager manager; manager.dispatch(std::make_unique<Salix::MockEvent>()); CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue(); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==0.
    TEST_CASE("batch2947 subscriber in unrelated category does not receive application event") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Editor,&listener); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==0);
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==1.
    TEST_CASE("batch2947 removing listener from unrelated category preserves its application subscription") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener); manager.unsubscribe(Salix::EventCategory::Editor,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==1);
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): calls==3.
    TEST_CASE("batch2947 three queued unhandled events are delivered in one processing pass") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue(); CHECK(calls==3); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): calls==2.
    TEST_CASE("batch2947 handled first queued event does not prevent later queued event delivery") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0;
        listener.on_event_handler=[&](Salix::IEvent& event){++calls; if(calls==1) event.handled=true;};
        manager.subscribe(Salix::EventCategory::Application,&listener); manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue(); CHECK(calls==2); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): source.handled.
    TEST_CASE("batch2947 clone dispatch preserves source handled flag and processes clone") {
        Salix::EventManager manager; Salix::MockListener listener; int calls=0; listener.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&listener); Salix::MockEvent source; source.handled=false; manager.dispatch(source); manager.process_queue();
        CHECK(calls==1); CHECK_FALSE(source.handled);
    }
    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch2947 blocked unique event never changes queue emptiness") {
        Salix::EventManager manager; CHECK(manager.is_queue_empty()); manager.dispatch(std::make_unique<Salix::MockBlockingEvent>()); CHECK(manager.is_queue_empty());
    }
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls==0.
    TEST_CASE("batch2947 unsubscribe all known listeners leaves later processing callback free") {
        Salix::EventManager manager; Salix::MockListener a,b; int calls=0; a.on_event_handler=[&](Salix::IEvent&){++calls;}; b.on_event_handler=[&](Salix::IEvent&){++calls;};
        manager.subscribe(Salix::EventCategory::Application,&a); manager.subscribe(Salix::EventCategory::Application,&b);
        manager.unsubscribe(Salix::EventCategory::Application,&a); manager.unsubscribe(Salix::EventCategory::Application,&b);
        manager.dispatch(std::make_unique<Salix::MockEvent>()); manager.process_queue(); CHECK(calls==0); CHECK(manager.is_queue_empty());
    }
}

TEST_SUITE("Salix::events::EventManagerBatch3147") {
    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3147 same listener in two categories receives application-only event once") {
        Salix::EventManager manager; Salix::MockListener listener; int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Editor, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3147 removing application subscription leaves editor subscription active for multi-category event") {
        Salix::EventManager manager; Salix::MockListener listener; int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Editor, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<AdditionalMultiCategoryEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): ac == 1.
    TEST_CASE("batch3147 listeners subscribed after queueing but before processing both receive event") {
        Salix::EventManager manager; Salix::MockListener a, b; int ac = 0, bc = 0;
        a.on_event_handler = [&](Salix::IEvent&) { ++ac; };
        b.on_event_handler = [&](Salix::IEvent&) { ++bc; };
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.subscribe(Salix::EventCategory::Application, &a);
        manager.subscribe(Salix::EventCategory::Application, &b);
        manager.process_queue();
        CHECK(ac == 1); CHECK(bc == 1);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): rc == 0.
    TEST_CASE("batch3147 listener removed after multiple events are queued receives none of them") {
        Salix::EventManager manager; Salix::MockListener removed, kept; int rc = 0, kc = 0;
        removed.on_event_handler = [&](Salix::IEvent&) { ++rc; };
        kept.on_event_handler = [&](Salix::IEvent&) { ++kc; };
        manager.subscribe(Salix::EventCategory::Application, &removed);
        manager.subscribe(Salix::EventCategory::Application, &kept);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.unsubscribe(Salix::EventCategory::Application, &removed);
        manager.process_queue();
        CHECK(rc == 0); CHECK(kc == 2);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls == 2.
    TEST_CASE("batch3147 first listener handling only second queued event lets observer receive first only") {
        Salix::EventManager manager; Salix::MockListener first, observer; int first_calls = 0, observer_calls = 0;
        first.on_event_handler = [&](Salix::IEvent& event) { ++first_calls; if (first_calls == 2) event.handled = true; };
        observer.on_event_handler = [&](Salix::IEvent&) { ++observer_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &observer);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 2); CHECK(observer_calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3147 unsubscribe and resubscribe before processing restores one queued delivery") {
        Salix::EventManager manager; Salix::MockListener listener; int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): source.handled.
    TEST_CASE("batch3147 const dispatch of blocking event discards clone without mutating source") {
        Salix::EventManager manager; Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        Salix::MockBlockingEvent source;
        source.handled = false;
        manager.dispatch(source);
        CHECK(manager.is_queue_empty());
        CHECK_FALSE(source.handled);
        manager.process_queue();
        CHECK_FALSE(listener.event_received);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3147 processing queue twice never redelivers already cleared events") {
        Salix::EventManager manager; Salix::MockListener listener; int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3147 duplicate resubscription after removal still produces one delivery") {
        Salix::EventManager manager; Salix::MockListener listener; int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): second.is_queue_empty().
    TEST_CASE("batch3147 clearing one manager queue never affects another manager pending work") {
        Salix::EventManager first, second; Salix::MockListener a, b; int ac = 0, bc = 0;
        a.on_event_handler = [&](Salix::IEvent&) { ++ac; };
        b.on_event_handler = [&](Salix::IEvent&) { ++bc; };
        first.subscribe(Salix::EventCategory::Application, &a);
        second.subscribe(Salix::EventCategory::Application, &b);
        first.dispatch(std::make_unique<Salix::MockEvent>());
        second.dispatch(std::make_unique<Salix::MockEvent>());
        first.process_queue();
        CHECK(ac == 1); CHECK(bc == 0); CHECK_FALSE(second.is_queue_empty());
        second.process_queue();
        CHECK(bc == 1); CHECK(second.is_queue_empty());
    }
}
namespace Salix {
class Batch3547DualCategoryEvent : public IEvent {
public:
    EVENT_CLASS_TYPE(AppUpdate)
    EVENT_CLASS_CATEGORY(EventCategory::Application | EventCategory::Input)
    CLONE_EVENT_METHOD(Batch3547DualCategoryEvent)
};
}

TEST_SUITE("Salix::events::EventManagerBatch3547") {
    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch3547 null unique event dispatch is a safe no op") {
        Salix::EventManager manager;
        std::unique_ptr<Salix::IEvent> empty;
        CHECK_NOTHROW(manager.dispatch(std::move(empty)));
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK_NOTHROW): manager.subscribe(Salix::EventCategory::Application, nullptr).
    TEST_CASE("batch3547 null listener subscription is ignored safely") {
        Salix::EventManager manager;
        CHECK_NOTHROW(manager.subscribe(Salix::EventCategory::Application, nullptr));
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_NOTHROW(manager.process_queue());
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch3547 processing an empty queue repeatedly remains a no op") {
        Salix::EventManager manager;
        CHECK_NOTHROW(manager.process_queue());
        CHECK_NOTHROW(manager.process_queue());
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): application_calls == 1.
    TEST_CASE("batch3547 dual category event reaches listeners in both matching categories") {
        Salix::EventManager manager;
        Salix::MockListener application, input;
        int application_calls = 0, input_calls = 0;
        application.on_event_handler = [&](Salix::IEvent&) { ++application_calls; };
        input.on_event_handler = [&](Salix::IEvent&) { ++input_calls; };
        manager.subscribe(Salix::EventCategory::Application, &application);
        manager.subscribe(Salix::EventCategory::Input, &input);
        manager.dispatch(std::make_unique<Salix::Batch3547DualCategoryEvent>());
        manager.process_queue();
        CHECK(application_calls == 1);
        CHECK(input_calls == 1);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): input_calls == 0.
    TEST_CASE("batch3547 handled event in first matching category never reaches later category") {
        Salix::EventManager manager;
        Salix::MockListener application, input;
        int input_calls = 0;
        application.on_event_handler = [&](Salix::IEvent& event) { event.handled = true; };
        input.on_event_handler = [&](Salix::IEvent&) { ++input_calls; };
        manager.subscribe(Salix::EventCategory::Application, &application);
        manager.subscribe(Salix::EventCategory::Input, &input);
        manager.dispatch(std::make_unique<Salix::Batch3547DualCategoryEvent>());
        manager.process_queue();
        CHECK(input_calls == 0);
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3547 listener self unsubscribe during first queued event suppresses second delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) {
            ++calls;
            manager.unsubscribe(Salix::EventCategory::Application, &listener);
        };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): first_calls == 2.
    TEST_CASE("batch3547 listener added during first queued event receives only later queued event") {
        Salix::EventManager manager;
        Salix::MockListener first, late;
        int first_calls = 0, late_calls = 0;
        late.on_event_handler = [&](Salix::IEvent&) { ++late_calls; };
        first.on_event_handler = [&](Salix::IEvent&) {
            ++first_calls;
            manager.subscribe(Salix::EventCategory::Application, &late);
        };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 2);
        CHECK(late_calls == 1);
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3547 blocked event never prevents later ordinary event delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3547 unsubscribing unrelated listener leaves subscribed listener intact") {
        Salix::EventManager manager;
        Salix::MockListener kept, never_subscribed;
        int calls = 0;
        kept.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &kept);
        manager.unsubscribe(Salix::EventCategory::Application, &never_subscribed);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): source.handled.
    TEST_CASE("batch3547 const dispatch clone leaves source unhandled while delivering clone") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent& event) { ++calls; event.handled = true; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        Salix::MockEvent source;
        source.handled = false;
        manager.dispatch(source);
        manager.process_queue();
        CHECK(calls == 1);
        CHECK_FALSE(source.handled);
    }
}

TEST_SUITE("Salix::events::EventManagerBatch3947") {
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch3947 queued event with no subscribers is simply cleared") {
        Salix::EventManager manager;
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        CHECK_NOTHROW(manager.process_queue());
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 0.
    TEST_CASE("batch3947 application event does not reach input only subscriber") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Input, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 0);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 2.
    TEST_CASE("batch3947 same listener subscribed to both matching categories receives each category delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Input, &listener);
        manager.dispatch(std::make_unique<Salix::Batch3547DualCategoryEvent>());
        manager.process_queue();
        CHECK(calls == 2);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 0.
    TEST_CASE("batch3947 repeated unsubscribe remains harmless and removes listener completely") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 0);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch3947 unsubscribing null listener does not disturb real subscriber") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, nullptr);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): remover_calls == 2.
    TEST_CASE("batch3947 listener removed during delivery still receives current copied iteration but not next event") {
        Salix::EventManager manager;
        Salix::MockListener remover, removed;
        int remover_calls = 0, removed_calls = 0;
        remover.on_event_handler = [&](Salix::IEvent&) {
            ++remover_calls;
            manager.unsubscribe(Salix::EventCategory::Application, &removed);
        };
        removed.on_event_handler = [&](Salix::IEvent&) { ++removed_calls; };
        manager.subscribe(Salix::EventCategory::Application, &remover);
        manager.subscribe(Salix::EventCategory::Application, &removed);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(remover_calls == 2);
        CHECK(removed_calls == 1);
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): first_calls == 2.
    TEST_CASE("batch3947 listener added twice during first event joins second event only once") {
        Salix::EventManager manager;
        Salix::MockListener first, late;
        int first_calls = 0, late_calls = 0;
        late.on_event_handler = [&](Salix::IEvent&) { ++late_calls; };
        first.on_event_handler = [&](Salix::IEvent&) {
            ++first_calls;
            manager.subscribe(Salix::EventCategory::Application, &late);
            manager.subscribe(Salix::EventCategory::Application, &late);
        };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 2);
        CHECK(late_calls == 1);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): handler_calls == 2.
    TEST_CASE("batch3947 handling first queued event does not suppress independent second event") {
        Salix::EventManager manager;
        Salix::MockListener handler, observer;
        int handler_calls = 0, observer_calls = 0;
        handler.on_event_handler = [&](Salix::IEvent& event) {
            ++handler_calls;
            if (handler_calls == 1) event.handled = true;
        };
        observer.on_event_handler = [&](Salix::IEvent&) { ++observer_calls; };
        manager.subscribe(Salix::EventCategory::Application, &handler);
        manager.subscribe(Salix::EventCategory::Application, &observer);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(handler_calls == 2);
        CHECK(observer_calls == 1);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): source.handled.
    TEST_CASE("batch3947 const dispatch clones same source independently for repeated delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        Salix::MockEvent source;
        source.handled = false;
        manager.dispatch(source);
        manager.dispatch(source);
        manager.process_queue();
        CHECK(calls == 2);
        CHECK_FALSE(source.handled);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): blocked.handled.
    TEST_CASE("batch3947 blocked const clone never poisons later ordinary const dispatch") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        Salix::MockBlockingEvent blocked;
        Salix::MockEvent ordinary;
        blocked.handled = false;
        ordinary.handled = false;
        manager.dispatch(blocked);
        manager.dispatch(ordinary);
        manager.process_queue();
        CHECK(calls == 1);
        CHECK_FALSE(blocked.handled);
        CHECK_FALSE(ordinary.handled);
        CHECK(manager.is_queue_empty());
    }
}

TEST_SUITE("Salix::events::EventManagerBatch4247") {
    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch4247 null unique event dispatch leaves queue empty") {
        Salix::EventManager manager;
        std::unique_ptr<Salix::IEvent> null_event;
        manager.dispatch(std::move(null_event));
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch4247 null subscriber is ignored without creating delivery") {
        Salix::EventManager manager;
        manager.subscribe(Salix::EventCategory::Application, nullptr);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        CHECK_NOTHROW(manager.process_queue());
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch4247 processing an empty queue is repeatably harmless") {
        Salix::EventManager manager;
        CHECK_NOTHROW(manager.process_queue());
        CHECK_NOTHROW(manager.process_queue());
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch4247 duplicate subscription still produces exactly one delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch4247 unsubscribe before category exists is harmless") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        CHECK_NOTHROW(manager.unsubscribe(Salix::EventCategory::Application, &listener));
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch4247 queued event remains pending until explicit processing") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        CHECK_FALSE(listener.event_received);
        manager.process_queue();
        CHECK(listener.event_received);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch4247 two unique listeners both receive one ordinary event") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int first_calls = 0, second_calls = 0;
        first.on_event_handler = [&](Salix::IEvent&) { ++first_calls; };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): second_calls == 0.
    TEST_CASE("batch4247 handled event stops later listener in same category") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int second_calls = 0;
        first.on_event_handler = [](Salix::IEvent& event) { event.handled = true; };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(second_calls == 0);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 2.
    TEST_CASE("batch4247 dual category event reaches same listener once per matching subscription") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Input, &listener);
        manager.dispatch(std::make_unique<Salix::Batch3547DualCategoryEvent>());
        manager.process_queue();
        CHECK(calls == 2);
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch4247 blocking event never enters queue or reaches subscriber") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        CHECK(manager.is_queue_empty());
        manager.process_queue();
        CHECK(calls == 0);
    }
}

namespace Salix {
class Batch4647InputOnlyEvent : public IEvent {
public:
    EVENT_CLASS_TYPE(AppUpdate)
    EVENT_CLASS_CATEGORY(EventCategory::Input)
    CLONE_EVENT_METHOD(Batch4647InputOnlyEvent)
};
}

TEST_SUITE("Salix::events::EventManagerBatch4647") {
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch4647 application subscriber never receives input only event") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::Batch4647InputOnlyEvent>());
        manager.process_queue();
        CHECK_FALSE(listener.event_received);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch4647 input subscriber receives input only event exactly once") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Input, &listener);
        manager.dispatch(std::make_unique<Salix::Batch4647InputOnlyEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch4647 unsubscribing unrelated category leaves application subscription active") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Input, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch4647 unsubscribe then resubscribe restores exactly one application delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch4647 listener unsubscribing itself during first queued event misses second queued event") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) {
            ++calls;
            manager.unsubscribe(Salix::EventCategory::Application, &listener);
        };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 2.
    TEST_CASE("batch4647 listener duplicate subscription during first event does not duplicate second delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) {
            ++calls;
            manager.subscribe(Salix::EventCategory::Application, &listener);
            manager.subscribe(Salix::EventCategory::Application, &listener);
        };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 2);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls == 2.
    TEST_CASE("batch4647 handling first queued event does not mark independent second queued event handled") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int first_calls = 0, second_calls = 0;
        first.on_event_handler = [&](Salix::IEvent& event) {
            ++first_calls;
            if (first_calls == 1) event.handled = true;
        };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 2);
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch4647 two event managers keep category subscriptions completely independent") {
        Salix::EventManager first_manager, second_manager;
        Salix::MockListener first_listener, second_listener;
        int first_calls = 0, second_calls = 0;
        first_listener.on_event_handler = [&](Salix::IEvent&) { ++first_calls; };
        second_listener.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        first_manager.subscribe(Salix::EventCategory::Application, &first_listener);
        second_manager.subscribe(Salix::EventCategory::Input, &second_listener);
        first_manager.dispatch(std::make_unique<Salix::MockEvent>());
        second_manager.dispatch(std::make_unique<Salix::Batch4647InputOnlyEvent>());
        first_manager.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
        second_manager.process_queue();
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch4647 blocked event interleaved before ordinary event never suppresses ordinary delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        CHECK(manager.is_queue_empty());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch4647 repeated empty processing after completed work remains harmless") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        REQUIRE(manager.is_queue_empty());
        CHECK_NOTHROW(manager.process_queue());
        CHECK_NOTHROW(manager.process_queue());
        CHECK(manager.is_queue_empty());
    }
}

TEST_SUITE("Salix::events::EventManagerBatch5147") {
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5147 fresh manager queue remains empty across repeated processing") {
        Salix::EventManager manager;
        CHECK(manager.is_queue_empty());
        CHECK_NOTHROW(manager.process_queue());
        CHECK_NOTHROW(manager.process_queue());
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5147 null unique event dispatch is ignored") {
        Salix::EventManager manager;
        std::unique_ptr<Salix::IEvent> event;
        manager.dispatch(std::move(event));
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch5147 null listener subscription is ignored while event lifecycle still completes") {
        Salix::EventManager manager;
        manager.subscribe(Salix::EventCategory::Application, nullptr);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch5147 duplicate subscription delivers one notification") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch5147 unsubscribe from unrelated category preserves application subscription") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Input, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch5147 unsubscribe null listener never removes valid subscriber") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, nullptr);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch5147 const reference dispatch clones event for queued delivery") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        Salix::MockEvent event;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(event);
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(listener.event_received);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5147 blocked event is discarded before listener notification") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        CHECK(manager.is_queue_empty());
        manager.process_queue();
        CHECK(calls == 0);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): calls == 3.
    TEST_CASE("batch5147 three queued events produce three independent deliveries") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 3);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch5147 handled event stops later listeners and queue still clears") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int first_calls = 0;
        int second_calls = 0;
        first.on_event_handler = [&](Salix::IEvent& event) { ++first_calls; event.handled = true; };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
        CHECK(manager.is_queue_empty());
    }
}

TEST_SUITE("Salix::events::EventManagerBatch5547") {
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5547 fresh queue is empty before and after no op processing") {
        Salix::EventManager manager;
        CHECK(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): manager.is_queue_empty().
    TEST_CASE("batch5547 one queued event makes queue nonempty until processed") {
        Salix::EventManager manager;
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_FALSE): listener.event_received.
    TEST_CASE("batch5547 duplicate subscription followed by one unsubscribe removes listener fully") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK_FALSE(listener.event_received);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_NOTHROW): manager.unsubscribe(Salix::EventCategory::Application, &listener).
    TEST_CASE("batch5547 repeated unsubscribe from same category is harmless") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        CHECK_NOTHROW(manager.unsubscribe(Salix::EventCategory::Application, &listener));
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): a == 1.
    TEST_CASE("batch5547 two listeners receive one unhandled event each") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int a = 0, b = 0;
        first.on_event_handler = [&](Salix::IEvent&) { ++a; };
        second.on_event_handler = [&](Salix::IEvent&) { ++b; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(a == 1);
        CHECK(b == 1);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): a == 1.
    TEST_CASE("batch5547 handled first listener suppresses second listener") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int a = 0, b = 0;
        first.on_event_handler = [&](Salix::IEvent& event) { ++a; event.handled = true; };
        second.on_event_handler = [&](Salix::IEvent&) { ++b; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(a == 1);
        CHECK(b == 0);
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5547 blocked event never occupies queue") {
        Salix::EventManager manager;
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): event.handled.
    TEST_CASE("batch5547 const dispatch leaves original stack event unhandled") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        Salix::MockEvent event;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(event);
        manager.process_queue();
        CHECK(listener.event_received);
        CHECK_FALSE(event.handled);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (REQUIRE_FALSE): manager.is_queue_empty().
    TEST_CASE("batch5547 queue clears after several events with no subscribers") {
        Salix::EventManager manager;
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        REQUIRE_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): second.is_queue_empty().
    TEST_CASE("batch5547 independent managers keep queues and subscriptions isolated") {
        Salix::EventManager first, second;
        Salix::MockListener listener;
        first.subscribe(Salix::EventCategory::Application, &listener);
        second.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK(first.is_queue_empty());
        CHECK_FALSE(second.is_queue_empty());
        second.process_queue();
        CHECK_FALSE(listener.event_received);
    }
}

TEST_SUITE("Salix::events::EventManagerBatch5947") {
    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5947 fresh queue remains empty after no op processing") {
        Salix::EventManager manager;
        CHECK(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5947 null unique event dispatch leaves queue empty") {
        Salix::EventManager manager;
        std::unique_ptr<Salix::IEvent> event;
        manager.dispatch(std::move(event));
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (REQUIRE_FALSE): manager.is_queue_empty().
    TEST_CASE("batch5947 null listener subscription is ignored") {
        Salix::EventManager manager;
        manager.subscribe(Salix::EventCategory::Application, nullptr);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        REQUIRE_FALSE(manager.is_queue_empty());
        manager.process_queue();
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch5947 duplicate subscription produces one notification") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch5947 unrelated category unsubscribe preserves application listener") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Input, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch5947 blocked event never occupies queue or reaches listener") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        CHECK(manager.is_queue_empty());
        manager.process_queue();
        CHECK(calls == 0);
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): original.handled.
    TEST_CASE("batch5947 const dispatch clones event and leaves original unhandled") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        Salix::MockEvent original;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(original);
        manager.process_queue();
        CHECK(listener.event_received);
        CHECK_FALSE(original.handled);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch5947 handled first listener suppresses later listener") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int first_calls = 0, second_calls = 0;
        first.on_event_handler = [&](Salix::IEvent& event) { ++first_calls; event.handled = true; };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 0);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): calls == 3.
    TEST_CASE("batch5947 several queued events are delivered independently") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 3);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK_FALSE): second.is_queue_empty().
    TEST_CASE("batch5947 separate managers keep queue and subscriptions isolated") {
        Salix::EventManager first, second;
        Salix::MockListener listener;
        first.subscribe(Salix::EventCategory::Application, &listener);
        second.dispatch(std::make_unique<Salix::MockEvent>());
        CHECK(first.is_queue_empty());
        CHECK_FALSE(second.is_queue_empty());
        second.process_queue();
        CHECK_FALSE(listener.event_received);
    }
}

TEST_SUITE("Salix::events::EventManagerBatch6047") {
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 0.
    TEST_CASE("batch6047 subscribe then unsubscribe prevents queued notification") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 0);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK_FALSE): listener.event_received.
    TEST_CASE("batch6047 repeated unsubscribe remains harmless") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK_FALSE(listener.event_received);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch6047 listener may resubscribe after complete unsubscribe") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch6047 processing an emptied queue twice never redelivers") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        REQUIRE(calls == 1);
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): calls == 2.
    TEST_CASE("batch6047 null dispatch between valid events does not disturb queue") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        std::unique_ptr<Salix::IEvent> empty;
        manager.dispatch(std::move(empty));
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 2);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Null dispatch is ignored; blocked event is marked handled then discarded without queueing. Subsequent independent events remain eligible.
    // Observable (CHECK): calls == 2.
    TEST_CASE("batch6047 blocked event between valid events is excluded independently") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockBlockingEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 2);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch6047 two unhandled listeners both receive one event") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int first_calls = 0, second_calls = 0;
        first.on_event_handler = [&](Salix::IEvent&) { ++first_calls; };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch6047 middle listener handling suppresses only later listeners") {
        Salix::EventManager manager;
        Salix::MockListener first, second, third;
        int first_calls = 0, second_calls = 0, third_calls = 0;
        first.on_event_handler = [&](Salix::IEvent&) { ++first_calls; };
        second.on_event_handler = [&](Salix::IEvent& event) { ++second_calls; event.handled = true; };
        third.on_event_handler = [&](Salix::IEvent&) { ++third_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.subscribe(Salix::EventCategory::Application, &third);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
        CHECK(third_calls == 0);
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 0.
    TEST_CASE("batch6047 duplicate subscriptions removed by one unsubscribe stay removed") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 0);
    }

    // QA-006 teaching: Each EventManager has independent owned queue and borrowed subscriber map; observing one manager's callback does not prove another manager delivered it.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch6047 independent managers deliver only through their own subscriptions") {
        Salix::EventManager first, second;
        Salix::MockListener first_listener, second_listener;
        int first_calls = 0, second_calls = 0;
        first_listener.on_event_handler = [&](Salix::IEvent&) { ++first_calls; };
        second_listener.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        first.subscribe(Salix::EventCategory::Application, &first_listener);
        second.subscribe(Salix::EventCategory::Application, &second_listener);
        first.dispatch(std::make_unique<Salix::MockEvent>());
        second.dispatch(std::make_unique<Salix::MockEvent>());
        first.process_queue();
        second.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
    }
}

TEST_SUITE("Salix::events::EventManagerBatch6147") {
    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): manager.is_queue_empty().
    TEST_CASE("batch6147 null unsubscribe on absent category is harmless") {
        Salix::EventManager manager;
        manager.unsubscribe(Salix::EventCategory::Application, nullptr);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch6147 queued event sees listener subscribed before processing") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Subscription stores borrowed listener identity per category; duplicate registration is suppressed and erase removes matching pointer only. Queued events see subscriptions at processing time, not enqueue time.
    // Observable (CHECK): calls == 0.
    TEST_CASE("batch6147 queued event does not reach listener unsubscribed before processing") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.unsubscribe(Salix::EventCategory::Application, &listener);
        manager.process_queue();
        CHECK(calls == 0);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: Reference overload clones the event into a unique_ptr before queueing, so stack destruction or later original mutation cannot corrupt queued payload.
    // Observable (CHECK_FALSE): original.handled.
    TEST_CASE("batch6147 two const dispatches clone independently and preserve original") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) { ++calls; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        Salix::MockEvent original;
        manager.dispatch(original);
        manager.dispatch(original);
        manager.process_queue();
        CHECK(calls == 2);
        CHECK_FALSE(original.handled);
    }

    // QA-006 teaching: Once a notified listener sets handled, delivery stops for that event's remaining listeners/categories; each following queued event has independent handled state.
    // Observable (CHECK): calls == 2.
    TEST_CASE("batch6147 listener handling each queued event still receives later queued events") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent& event) { ++calls; event.handled = true; };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 2);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): calls == 1.
    TEST_CASE("batch6147 self unsubscribe during callback prevents delivery of later queued event") {
        Salix::EventManager manager;
        Salix::MockListener listener;
        int calls = 0;
        listener.on_event_handler = [&](Salix::IEvent&) {
            ++calls;
            manager.unsubscribe(Salix::EventCategory::Application, &listener);
        };
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(calls == 1);
        CHECK(manager.is_queue_empty());
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): first_calls == 1.
    TEST_CASE("batch6147 removing later listener during callback still notifies copied current list") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int first_calls = 0, second_calls = 0;
        first.on_event_handler = [&](Salix::IEvent&) {
            ++first_calls;
            manager.unsubscribe(Salix::EventCategory::Application, &second);
        };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.subscribe(Salix::EventCategory::Application, &second);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: process_queue copies the matching category's listener list before callbacks. Subscription changes cannot invalidate current snapshot; later queued events use the updated registration.
    // Observable (CHECK): first_calls == 2.
    TEST_CASE("batch6147 listener added during callback starts with next queued event") {
        Salix::EventManager manager;
        Salix::MockListener first, second;
        int first_calls = 0, second_calls = 0;
        first.on_event_handler = [&](Salix::IEvent&) {
            ++first_calls;
            manager.subscribe(Salix::EventCategory::Application, &second);
        };
        second.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        manager.subscribe(Salix::EventCategory::Application, &first);
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        CHECK(first_calls == 2);
        CHECK(second_calls == 1);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (REQUIRE): manager.is_queue_empty().
    TEST_CASE("batch6147 event processed without listeners is never replayed after later subscription") {
        Salix::EventManager manager;
        manager.dispatch(std::make_unique<Salix::MockEvent>());
        manager.process_queue();
        REQUIRE(manager.is_queue_empty());
        Salix::MockListener listener;
        manager.subscribe(Salix::EventCategory::Application, &listener);
        manager.process_queue();
        CHECK_FALSE(listener.event_received);
    }

    // QA-006 teaching: Dispatch enqueues owned events and process_queue drains them in order, delivering to matching category subscribers; another empty process cannot replay destroyed events.
    // Observable (CHECK): first_calls == 0.
    TEST_CASE("batch6147 independent manager processing order never crosses subscriptions") {
        Salix::EventManager first, second;
        Salix::MockListener first_listener, second_listener;
        int first_calls = 0, second_calls = 0;
        first_listener.on_event_handler = [&](Salix::IEvent&) { ++first_calls; };
        second_listener.on_event_handler = [&](Salix::IEvent&) { ++second_calls; };
        first.subscribe(Salix::EventCategory::Application, &first_listener);
        second.subscribe(Salix::EventCategory::Application, &second_listener);
        first.dispatch(std::make_unique<Salix::MockEvent>());
        second.dispatch(std::make_unique<Salix::MockEvent>());
        second.process_queue();
        CHECK(first_calls == 0);
        CHECK(second_calls == 1);
        first.process_queue();
        CHECK(first_calls == 1);
        CHECK(second_calls == 1);
    }
}
