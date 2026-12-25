// Tests for Editor/events/OnRootEntityAddedEvent.h.
#include "../fixtures/EditorEventFixtures.h"
#include <Editor/events/OnRootEntityAddedEvent.h>
#include <Editor/panels/RealmDesignerPanel.h>

// Contract: OnRootEntityAddedEvent carries an EntityArchetype value payload. Header/queue checks are distinct from real EditorRealmManager producer cases and the queued RealmDesignerPanel consumer case. Vector independence below is not a guarantee of deep YAML-node isolation; cross-owner placement remains a named QA-006 decision.
TEST_SUITE("EditorCRI014_OnRootEntityAddedEvent") {
    using namespace EditorCri;
    using Capture=EditorEventCapture<OnRootEntityAddedEvent>;
    using Fixture=EditorEventFixture<OnRootEntityAddedEvent>;
    // Why: A root addition payload retains stable ID, display name and invalid parent, so subscribers can build hierarchy without recomputing identity.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: root payload preserves authored identity name and invalid parent") {
        auto a=entity(11,"Root");OnRootEntityAddedEvent e(a);CHECK(e.archetype.id==id(11));CHECK(e.archetype.name=="Root");CHECK_FALSE(e.archetype.parent_id.is_valid());
    }

    // Why: Visibility, display order and unsaved/new status travel with the authored snapshot; panels must not invent defaults.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: root payload preserves visibility order and unsaved status") {
        auto a=entity(11);a.is_visible=false;a.display_order=9;a.state=ArchetypeState::New;OnRootEntityAddedEvent e(a);CHECK_FALSE(e.archetype.is_visible);CHECK(e.archetype.display_order==9);CHECK(e.archetype.state==ArchetypeState::New);
    }

    // Attach one Transform archetype with owner 11 and YAML position.x=3; the event must carry that element count, owner and value. This checks payload access, not reflection application, a live Transform or isolation after nested YAML mutation.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: root payload carries reflected component properties") {
        auto a=entity(11);auto t=element("Transform",21,"{position: {x: 3,y: 4,z: 5}}");t.owner_id=a.id;a.elements.push_back(t);OnRootEntityAddedEvent e(a);REQUIRE(e.archetype.elements.size()==1);CHECK(e.archetype.elements[0].owner_id==id(11));CHECK(e.archetype.elements[0].data["position"]["x"].as<int>()==3);
    }

    // Clone an already handled root event and verify its concrete type, ID 11, name Root and handled flag. This checks copied metadata; the clone is not delivered through the queue in this case.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: clone retains root metadata and handled status") {
        OnRootEntityAddedEvent e(entity(11,"Root"));e.handled=true;auto copy=e.clone();auto* p=dynamic_cast<OnRootEntityAddedEvent*>(copy.get());REQUIRE(p);CHECK(p->archetype.id==id(11));CHECK(p->archetype.name=="Root");CHECK(p->handled);CHECK(p->get_event_type()==EventType::EditorOnRootEntityAdded);
    }

    // Clear the CLONE element vector and require the original event still to contain one element. This proves independent vector structure for that operation, not independent nested YAML-node storage or a deep property snapshot.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: cloned root vector structure independent from source") {
        auto a=entity(11);a.elements.push_back(element("Transform",21));OnRootEntityAddedEvent e(a);auto copy=e.clone();auto* p=dynamic_cast<OnRootEntityAddedEvent*>(copy.get());REQUIRE(p);p->archetype.elements.clear();CHECK(e.archetype.elements.size()==1);
    }

    // Destroy the stack event before draining the queue. One captured event must still expose ID 11 and name Created, proving payload lifetime across this producer scope without involving a borrowed live Entity pointer.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: queued root payload survives source event destruction") {
        Fixture f;{OnRootEntityAddedEvent e(entity(11,"Created"));f.context.events.dispatch(e);}f.drain();REQUIRE(f.capture.count()==1);CHECK(f.capture.at(0).archetype.name=="Created");CHECK(f.capture.at(0).archetype.id==id(11));
    }

    // Use the real manager rather than manually dispatching a notification: the root is queryable before drain, then exactly one root event carries its ID/name. The shared fixture keeps the producer-to-event contract visible without a native GUI.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: manager addition produces actual root notification") {
        Fixture f;f.root(11);REQUIRE(f.manager().get_archetype(id(11)));f.drain();REQUIRE(f.capture.count()==1);CHECK(f.capture.at(0).archetype.id==id(11));CHECK(f.capture.at(0).archetype.name=="Root");
    }

    // Captures accumulate across drains: after one root and then a child under it, root-notification count stays one and child 12 has parent 11. This distinguishes root from child insertion; it does not require the absence of all other Editor notifications.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: child insertion does not emit another root notification") {
        Fixture f;f.root(11);f.drain();f.child(12,11);f.drain();CHECK(f.capture.count()==1);CHECK(f.manager().get_archetype(id(12))->parent_id==id(11));
    }

    // Real manager -> EventManager queue -> initialized RealmDesignerPanel: preview entity 11 is absent before drain and is a named root afterward. This is a producer/queue/consumer integration check with a rendering probe, not proof of a rendered World Tree or native pixels.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: actual queued root event creates corresponding preview entity") {
        PanelContext c;RealmDesignerPanel p;p.initialize(&c.ctx);auto a=entity(11,"Live root");c.ctx.editor_realm_manager->add_entity(a);CHECK(c.ctx.preview_realm->get_entity_by_id(id(11))==nullptr);c.events.process_queue();auto* live=c.ctx.preview_realm->get_entity_by_id(id(11));REQUIRE(live);CHECK(live->get_name()=="Live root");CHECK(live->is_root());
    }

    // Check root-event metadata and dispatch it to a capture subscribed only to Input. The drained capture must stay empty, directly checking category exclusion rather than merely inferring it from the event name.
    TEST_CASE("CRI014 OnRootEntityAddedEvent: root addition metadata excludes input subscribers") {
        OnRootEntityAddedEvent e(entity(11));CHECK(std::string(e.get_name())=="EditorOnRootEntityAdded");CHECK(e.is_in_category(EventCategory::Editor));CHECK_FALSE(e.is_input_event());Capture c;EventManager m;m.subscribe(EventCategory::Input,&c);m.dispatch(e);m.process_queue();CHECK(c.count()==0);
    }
}
