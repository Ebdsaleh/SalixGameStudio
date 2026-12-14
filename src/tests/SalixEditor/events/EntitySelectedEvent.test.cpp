// QA-006 contract: Selection notifications carry stable GUID identity even if a live Entity pointer is absent.
// QA-006 fixture: BlockGuard restores the shared selection-block flag after each case; omitting it would leak state into other tests.
// QA-006 ownership: EventManager is used here only to prove queued delivery and selection gating of this Editor event.
// Tests for Editor/events/EntitySelectedEvent.
#include "../fixtures/HeadlessGuiFixtures.h"
#include <Editor/events/EntitySelectedEvent.h>
#include <Salix/ecs/Entity.h>
#include <Salix/events/IEventListener.h>
namespace {
using namespace EditorCri;
struct BlockGuard {EntitySelectedEvent e{id(1)};bool old=e.should_block();BlockGuard(){e.set_block(false);}~BlockGuard(){e.set_block(old);}};
struct Listener:IEventListener{int calls=0;SimpleGuid selected=SimpleGuid::invalid();void on_event(IEvent& e)override{++calls;selected=static_cast<EntitySelectedEvent&>(e).selected_id;}};
}
TEST_SUITE("EditorCRI002_EntitySelectedEvent") {
    // QA-006 contract: GUID-only selection must not dereference a Realm-owned Entity; the optional raw pointer remains null.
    TEST_CASE("CRI002 EntitySelectedEvent: stable ID valid without live pointer") {
        BlockGuard g;EntitySelectedEvent e(id(11));CHECK(e.selected_id==id(11));CHECK(e.entity==nullptr);
    }

    // QA-006 contract: When a live Entity is provided, the event preserves both the borrowed pointer and the caller's stable ID.
    TEST_CASE("CRI002 EntitySelectedEvent: live pointer and supplied ID preserved") {
        BlockGuard g;Entity live;EntitySelectedEvent e(id(11),&live);CHECK(e.entity==&live);CHECK(e.selected_id==id(11));
    }

    // QA-006 contract: An invalid GUID is a valid deselection signal; do not invent a selected Entity to replace it.
    TEST_CASE("CRI002 EntitySelectedEvent: invalid ID represents deselection") {
        BlockGuard g;EntitySelectedEvent e(SimpleGuid::invalid());CHECK_FALSE(e.selected_id.is_valid());CHECK(e.entity==nullptr);
    }

    // QA-006 contract: The event's type/name and Editor-only category allow EventManager to route it without treating selection as input.
    TEST_CASE("CRI002 EntitySelectedEvent: event type name and editor category") {
        BlockGuard g;EntitySelectedEvent e(id(11));CHECK(e.get_event_type()==EventType::EditorEntitySelected);CHECK(std::string(e.get_name())=="EditorEntitySelected");CHECK(e.is_in_category(EventCategory::Editor));CHECK_FALSE(e.is_input_event());
    }

    // QA-006 contract: Cloning keeps selection identity and handled state while the payload pointer remains borrowed, not owned.
    TEST_CASE("CRI002 EntitySelectedEvent: clone preserves ID pointer and handled flag") {
        BlockGuard g;Entity live;EntitySelectedEvent e(id(11),&live);e.handled=true;auto clone=e.clone();auto* p=dynamic_cast<EntitySelectedEvent*>(clone.get());REQUIRE(p);CHECK(p!=&e);CHECK(p->selected_id==e.selected_id);CHECK(p->entity==&live);CHECK(p->handled);
    }

    // QA-006 contract: Blocking selection is process-wide for this event type, so separate instances observe the same flag.
    TEST_CASE("CRI002 EntitySelectedEvent: block flag shared across existing and new instances") {
        BlockGuard g;EntitySelectedEvent a(id(11)),b(id(12));a.set_block(true);CHECK(b.should_block());EntitySelectedEvent c(id(13));CHECK(c.should_block());b.set_block(false);CHECK_FALSE(a.should_block());CHECK_FALSE(c.should_block());
    }

    // QA-006 contract: A clone must consult the same shared blocking flag; cloning is not a way to bypass selection suppression.
    TEST_CASE("CRI002 EntitySelectedEvent: clone observes shared block changes") {
        BlockGuard g;EntitySelectedEvent a(id(11));auto b=a.clone();a.set_block(true);CHECK(b->should_block());b->set_block(false);CHECK_FALSE(a.should_block());
    }

    // QA-006 contract: Blocking before dispatch keeps the queue empty and prevents a subscribed Editor listener from seeing the selection.
    TEST_CASE("CRI002 EntitySelectedEvent: blocked event not queued") {
        BlockGuard g;EventManager m;Listener l;m.subscribe(EventCategory::Editor,&l);EntitySelectedEvent e(id(11));e.set_block(true);m.dispatch(e);CHECK(m.is_queue_empty());m.process_queue();CHECK(l.calls==0);
    }

    // QA-006 contract: Without blocking, a queued editor selection is delivered once and retains its original GUID.
    TEST_CASE("CRI002 EntitySelectedEvent: unblocked event delivered with correct identity") {
        BlockGuard g;EventManager m;Listener l;m.subscribe(EventCategory::Editor,&l);EntitySelectedEvent e(id(11));m.dispatch(e);CHECK_FALSE(m.is_queue_empty());m.process_queue();CHECK(l.calls==1);CHECK(l.selected==id(11));CHECK(m.is_queue_empty());
    }

    // QA-006 contract: Reopening the gate affects future dispatches only; it must not resurrect a previously dropped selection.
    TEST_CASE("CRI002 EntitySelectedEvent: blocking then releasing only affects later dispatch") {
        BlockGuard g;EventManager m;Listener l;m.subscribe(EventCategory::Editor,&l);EntitySelectedEvent a(id(11));a.set_block(true);m.dispatch(a);a.set_block(false);EntitySelectedEvent b(id(12));m.dispatch(b);m.process_queue();CHECK(l.calls==1);CHECK(l.selected==id(12));
    }
}

TEST_SUITE("EditorCRI037_EntitySelectedEvent") {
    using namespace EditorCri;

    // QA-006 contract: The virtual IEvent blocking contract gates both dispatch overloads, but an event queued before gating remains deliverable.
    TEST_CASE("CRI037 EntitySelectedEvent: polymorphic gate affects both dispatch overloads but not already queued events") {
        BlockGuard guard;
        Listener listener;
        EventManager manager;
        manager.subscribe(EventCategory::Editor,&listener);
        EntitySelectedEvent first(id(11));
        manager.dispatch(first);
        REQUIRE_FALSE(manager.is_queue_empty());

        auto gate=first.clone();
        gate->set_block(true);
        CHECK(EntitySelectedEvent::block_selection);
        CHECK(first.should_block());
        manager.dispatch(EntitySelectedEvent(id(12)));
        manager.dispatch(std::make_unique<EntitySelectedEvent>(id(13)));

        // The gate is evaluated at dispatch, not retroactively at delivery.
        manager.process_queue();
        CHECK(listener.calls==1);
        CHECK(listener.selected==id(11));
        CHECK(manager.is_queue_empty());

        gate->set_block(false);
        CHECK_FALSE(EntitySelectedEvent::block_selection);
        manager.dispatch(std::make_unique<EntitySelectedEvent>(id(14)));
        manager.process_queue();
        CHECK(listener.calls==2);
        CHECK(listener.selected==id(14));
        CHECK(manager.is_queue_empty());
    }

    // QA-006 contract: Direct access to the exported static gate and IEvent virtual setters must remain synchronized in either direction.
    TEST_CASE("CRI037 EntitySelectedEvent: exported shared flag and virtual accessors agree in both directions") {
        BlockGuard guard;
        EntitySelectedEvent event(id(11));
        IEvent& base=event;
        EntitySelectedEvent::block_selection=true;
        CHECK(base.should_block());
        base.set_block(false);
        CHECK_FALSE(EntitySelectedEvent::block_selection);
        EntitySelectedEvent::block_selection=false;
        base.set_block(true);
        CHECK(EntitySelectedEvent::block_selection);
        CHECK(event.should_block());
        CHECK_FALSE(event.handled);
        CHECK(event.selected_id==id(11));
    }
}
