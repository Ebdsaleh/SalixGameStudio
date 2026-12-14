// QA-006 contract: A family-add event snapshots ordered authored archetypes, including nested YAML component data.
// QA-006 fixture: EventManager is intentionally used as an integration delivery probe; this file primarily owns the family event payload contract.
// QA-006 risk: Queued events must not retain mutable YAML nodes or pointers into an Editor Realm that may change before dispatch.
// Tests for Editor/events/OnEntityFamilyAddedEvent.h.
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/events/OnEntityFamilyAddedEvent.h>
#include <Salix/events/EventManager.h>
#include <Salix/events/IEventListener.h>



TEST_SUITE("EditorCRI006_OnEntityFamilyAddedEvent") {
    using namespace EditorCri;
    // QA-006 contract: An empty family should be representable and not synthesize a root or child archetype.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: empty family payload remains empty") {
        OnEntityFamilyAddedEvent e({}); CHECK(e.archetypes.empty());
    }

    // QA-006 contract: The payload must preserve parent/child GUID relationships and vector order rather than reparenting on event creation.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: family preserves parent and child ordering") {
        auto a=entity(11,"Parent"); auto b=entity(12,"Child"); a.child_ids={b.id}; b.parent_id=a.id; OnEntityFamilyAddedEvent e({a,b}); REQUIRE(e.archetypes.size()==2); CHECK(e.archetypes[0].child_ids[0]==id(12)); CHECK(e.archetypes[1].parent_id==id(11));
    }

    // QA-006 contract: Event construction owns an independent vector; clearing the caller's source cannot erase queued additions.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: copy of input vector survives source clear") {
        std::vector<EntityArchetype> source{entity(11,"Parent"),entity(12,"Child")}; OnEntityFamilyAddedEvent e(source); source.clear(); REQUIRE(e.archetypes.size()==2); CHECK(e.archetypes[1].name=="Child");
    }

    // QA-006 contract: Element identifiers and their owning Entity ID survive snapshot construction for later consumer resolution.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: payload keeps component IDs and owner") {
        auto a=entity(11); auto b=element("Transform",12); b.owner_id=a.id; a.elements.push_back(b); OnEntityFamilyAddedEvent e({a}); REQUIRE(e.archetypes.size()==1); REQUIRE(e.archetypes[0].elements.size()==1); CHECK(e.archetypes[0].elements[0].id==id(12)); CHECK(e.archetypes[0].elements[0].owner_id==id(11));
    }

    // QA-006 contract: Authored state and visibility flags must not be silently reset when a family crosses the event boundary.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: family state and visibility survive event construction") {
        auto a=entity(11); a.state=ArchetypeState::New; a.is_visible=false; OnEntityFamilyAddedEvent e({a}); REQUIRE(e.archetypes.size()==1); CHECK(e.archetypes[0].state==ArchetypeState::New); CHECK_FALSE(e.archetypes[0].is_visible);
    }

    // QA-006 contract: Cloning preserves all family members and the event's handled bit for deferred dispatch.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: clone preserves family data and handled state") {
        OnEntityFamilyAddedEvent e({entity(11,"First"),entity(12,"Second")}); e.handled=true; auto copy=e.clone(); auto* p=dynamic_cast<OnEntityFamilyAddedEvent*>(copy.get()); REQUIRE(p); REQUIRE(p->archetypes.size()==2); CHECK(p->archetypes[0].id==id(11)); CHECK(p->archetypes[1].name=="Second"); CHECK(p->handled);
    }

    // QA-006 contract: Edits and additions to a cloned family vector cannot mutate the original event's retained archetypes.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: clone vector structure is independent") {
        OnEntityFamilyAddedEvent e({entity(11,"Original")}); auto copy=e.clone(); auto* p=dynamic_cast<OnEntityFamilyAddedEvent*>(copy.get()); REQUIRE(p); p->archetypes[0].name="Edited"; p->archetypes.push_back(entity(12)); REQUIRE(e.archetypes.size()==1); CHECK(e.archetypes[0].name=="Original");
    }

    // QA-006 contract: Family addition is Editor-category metadata; it must not be misclassified as raw input.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: family addition is editor not input event") {
        OnEntityFamilyAddedEvent e({}); CHECK(e.get_event_type()==EventType::EditorOnEntityFamilyAdded); CHECK(std::string(e.get_name())=="EditorOnEntityFamilyAdded"); CHECK(e.is_in_category(EventCategory::Editor)); CHECK_FALSE(e.is_input_event());
    }

    // QA-006 contract: EventManager clones a queued payload, allowing the original temporary event to die before processing.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: queued family survives destruction of source event") {
        struct Listener:IEventListener{std::vector<SimpleGuid> ids;void on_event(IEvent& e)override{for(auto& a:static_cast<OnEntityFamilyAddedEvent&>(e).archetypes)ids.push_back(a.id);}} listener; EventManager manager; manager.subscribe(EventCategory::Editor,&listener); {OnEntityFamilyAddedEvent e({entity(11),entity(12)});manager.dispatch(e);} manager.process_queue(); REQUIRE(listener.ids.size()==2); CHECK(listener.ids[0]==id(11)); CHECK(listener.ids[1]==id(12));
    }

    // QA-006 contract: Input-only subscribers must not receive family-add notifications; category-based routing is significant.
    TEST_CASE("CRI006 OnEntityFamilyAddedEvent: event dispatch to unrelated category does not deliver family") {
        struct Listener:IEventListener{int calls=0;void on_event(IEvent&)override{++calls;}} listener; EventManager manager; manager.subscribe(EventCategory::Input,&listener); OnEntityFamilyAddedEvent e({entity(11)}); manager.dispatch(e); manager.process_queue(); CHECK(listener.calls==0); CHECK(manager.is_queue_empty());
    }
}

namespace {
using namespace EditorCri;
EntityArchetype authored_family_member() {
    auto a=entity(11,"Family");
    auto t=element("Transform",21,"{position: {x: 3, y: 4, z: 5}, extra: [one, two]}");
    t.owner_id=a.id;
    a.elements.push_back(t);
    return a;
}
struct FamilyPayloadListener : IEventListener {
    int calls=0;
    int x=0;
    void on_event(IEvent& event) override {
        REQUIRE(event.get_event_type()==EventType::EditorOnEntityFamilyAdded);
        REQUIRE(std::string(event.get_name())=="EditorOnEntityFamilyAdded");
        auto& family=static_cast<OnEntityFamilyAddedEvent&>(event);
        REQUIRE(family.archetypes.size()==1);
        REQUIRE(family.archetypes[0].elements.size()==1);
        x=family.archetypes[0].elements[0].data["position"]["x"].as<int>();
        ++calls;
    }
};
}
TEST_SUITE("EditorCRI031_OnEntityFamilyAddedEvent") {
    using namespace EditorCri;
    // QA-006 contract: Deep-copy the nested YAML map and sequence so later source edits do not rewrite the event snapshot.
    TEST_CASE("CRI031 OnEntityFamilyAddedEvent: construction detaches nested YAML from authored family") {
        auto a=authored_family_member();
        OnEntityFamilyAddedEvent event({a});
        a.elements[0].data["position"]["x"]=99;
        a.elements[0].data["extra"].push_back("three");
        CHECK(event.archetypes[0].elements[0].data["position"]["x"].as<int>()==3);
        CHECK(event.archetypes[0].elements[0].data["extra"].size()==2);
        event.archetypes[0].elements[0].data["position"]["y"]=77;
        CHECK(a.elements[0].data["position"]["y"].as<int>()==4);
    }
    // QA-006 contract: A polymorphic clone owns a separate YAML graph and handled flag, not a shared mutable node alias.
    TEST_CASE("CRI031 OnEntityFamilyAddedEvent: clone owns independent nested YAML and handled state") {
        OnEntityFamilyAddedEvent event({authored_family_member()});
        event.handled=true;
        auto clone=event.clone();
        auto* copied=dynamic_cast<OnEntityFamilyAddedEvent*>(clone.get());
        REQUIRE(copied);
        CHECK(copied->handled);
        copied->archetypes[0].elements[0].data["position"]["x"]=88;
        CHECK(event.archetypes[0].elements[0].data["position"]["x"].as<int>()==3);
        event.archetypes[0].elements[0].data["extra"].push_back("three");
        CHECK(copied->archetypes[0].elements[0].data["extra"].size()==2);
    }
    // QA-006 contract: Copy assignment must detach nested authored properties while preserving handled state and member order.
    TEST_CASE("CRI031 OnEntityFamilyAddedEvent: copy assignment detaches payload and preserves handled state") {
        OnEntityFamilyAddedEvent original({authored_family_member()});
        original.handled=true;
        OnEntityFamilyAddedEvent assigned(std::vector<EntityArchetype>{});
        assigned=original;
        REQUIRE(assigned.archetypes.size()==1);
        CHECK(assigned.handled);
        assigned.archetypes[0].elements[0].data["position"]["x"]=42;
        CHECK(original.archetypes[0].elements[0].data["position"]["x"].as<int>()==3);
        const auto before=YAML::Dump(assigned.archetypes[0].elements[0].data);
        auto& same=assigned;
        assigned=same;
        CHECK(YAML::Dump(assigned.archetypes[0].elements[0].data)==before);
        CHECK(assigned.handled);
    }
    // QA-006 contract: Dispatch must preserve the captured YAML values even when both the source archetype and original event are edited before processing.
    TEST_CASE("CRI031 OnEntityFamilyAddedEvent: queued clone retains authored values despite later source edits") {
        FamilyPayloadListener listener;
        EventManager manager;
        manager.subscribe(EventCategory::Editor,&listener);
        auto a=authored_family_member();
        OnEntityFamilyAddedEvent event({a});
        manager.dispatch(event);
        a.elements[0].data["position"]["x"]=80;
        event.archetypes[0].elements[0].data["position"]["x"]=90;
        manager.process_queue();
        CHECK(listener.calls==1);
        CHECK(listener.x==3);
        CHECK(manager.is_queue_empty());
    }
    // QA-006 contract: Owned rvalue event submission must keep a stable snapshot after the originating Realm archetype changes.
    TEST_CASE("CRI031 OnEntityFamilyAddedEvent: queued owned event survives mutation of originating realm data") {
        FamilyPayloadListener listener;
        EventManager manager;
        manager.subscribe(EventCategory::Editor,&listener);
        auto a=authored_family_member();
        manager.dispatch(std::make_unique<OnEntityFamilyAddedEvent>(std::vector<EntityArchetype>{a}));
        a.elements[0].data["position"]["x"]=100;
        manager.process_queue();
        CHECK(listener.calls==1);
        CHECK(listener.x==3);
        CHECK(manager.is_queue_empty());
    }
}
