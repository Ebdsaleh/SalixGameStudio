// Tests for Editor/events/OnMainCameraChangedEvent.h.
#include "../fixtures/EditorEventFixtures.h"
#include <Editor/events/OnMainCameraChangedEvent.h>
#include <Editor/panels/RealmPortalPanel.h>
#include <Salix/ecs/Camera.h>
namespace {
using namespace EditorCri;
// Fixture: The fixture constructs a Realm and portal around a disposable panel context. It creates camera-bearing entities and sends selection events through the queued Editor event path; no renderer, native window or user project is acquired.
struct MainCameraEventFixture {
    PanelContext c; Realm realm; RealmPortalPanel portal;
    MainCameraEventFixture(){c.ctx.active_realm=&realm;portal.initialize(&c.ctx);}
    Camera* add(uint64_t n){auto* camera=realm.create_entity(id(n),"Camera")->add_element<Camera>();REQUIRE(camera);return camera;}
    void select(uint64_t n){c.events.dispatch(OnMainCameraChangedEvent(id(n)));c.events.process_queue();}
};
}
// Test contract: OnMainCameraChangedEvent identifies the selected authoring camera by stable entity ID. The integration fixture binds a disposable Realm to RealmPortalPanel so queue delivery, active-camera ownership and invalid deselection can be observed without a real window.
TEST_SUITE("EditorCRI014_OnMainCameraChangedEvent") {
    using namespace EditorCri;
    using Capture=EditorEventCapture<OnMainCameraChangedEvent>;
    using Fixture=EditorEventFixture<OnMainCameraChangedEvent>;
    // Why: The camera-selection payload preserves a full-width owner ID so an authored camera can be reselected after reload.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: camera notification preserves full-width owner ID") {
        OnMainCameraChangedEvent e(id(0x100000001ULL));CHECK(e.entity_id==id(0x100000001ULL));
    }

    // Why: An invalid ID is the explicit deselection sentinel; it is not a real camera with identifier zero.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: invalid camera ID represents deselection") {
        OnMainCameraChangedEvent e(SimpleGuid::invalid());CHECK_FALSE(e.entity_id.is_valid());
    }

    // Why: Camera-switch events are Editor notifications, allowing portal subscribers to ignore unrelated input.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: metadata identifies Editor camera change") {
        OnMainCameraChangedEvent e(id(11));CHECK(e.get_event_type()==EventType::EditorOnMainCameraChanged);CHECK(std::string(e.get_name())=="EditorOnMainCameraChanged");CHECK(e.is_in_category(EventCategory::Editor));CHECK_FALSE(e.is_input_event());
    }

    // Why: Cloning carries camera identity and handled status without sharing mutable event metadata.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: clone retains camera identity and handled status") {
        OnMainCameraChangedEvent e(id(11));e.handled=true;auto c=e.clone();auto* p=dynamic_cast<OnMainCameraChangedEvent*>(c.get());REQUIRE(p);CHECK(p->entity_id==id(11));CHECK(p->handled);p->entity_id=id(12);CHECK(e.entity_id==id(11));
    }

    // Why: Queue delivery must use the selection at dispatch time even if the producer subsequently edits its event object.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: queued clone retains original camera after caller changes event") {
        Fixture f;OnMainCameraChangedEvent e(id(11));f.context.events.dispatch(e);e.entity_id=id(12);f.drain();REQUIRE(f.capture.count()==1);CHECK(f.capture.at(0).entity_id==id(11));
    }

    // Why: Cross-owner portal fixture: queued selection activates the real Camera and records the same identity in Realm and RealmPortalPanel.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: queued portal camera selection activates correct live camera") {
        MainCameraEventFixture f;auto* a=f.add(11);f.select(11);CHECK(a->get_is_active());CHECK(f.realm.get_main_camera_entity_id()==id(11));CHECK(f.portal.get_game_camera_for_testing()==a);
    }

    // Why: Cross-owner portal fixture: switching to another camera deactivates the old component and selects the new one atomically.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: queued switch activates second camera and deactivates first") {
        MainCameraEventFixture f;auto* a=f.add(11);auto* b=f.add(12);f.select(11);f.select(12);CHECK_FALSE(a->get_is_active());CHECK(b->get_is_active());CHECK(f.portal.get_game_camera_for_testing()==b);
    }

    // Why: Cross-owner portal fixture: invalid selection clears both active-camera pointer and persistent Realm selection.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: queued deselection clears active pointer and identity") {
        MainCameraEventFixture f;auto* a=f.add(11);f.select(11);f.select(0);CHECK_FALSE(a->get_is_active());CHECK_FALSE(f.realm.get_main_camera_entity_id().is_valid());CHECK(f.portal.get_game_camera_for_testing()==nullptr);
    }

    // Why: Cross-owner portal fixture: with no active Realm, an invalid request cannot discard the portal's previous usable camera.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: camera change without active realm leaves previous selection intact") {
        MainCameraEventFixture f;auto* a=f.add(11);f.select(11);f.c.ctx.active_realm=nullptr;f.select(99);CHECK(f.portal.get_game_camera_for_testing()==a);CHECK(f.realm.get_main_camera_entity_id()==id(11));
    }

    // Why: Camera change is never a keyboard input event; only subscribers to the Editor category should receive it.
    TEST_CASE("CRI014 OnMainCameraChangedEvent: camera event dispatch excludes keyboard category") {
        Capture c;EventManager m;m.subscribe(EventCategory::Keyboard,&c);m.dispatch(OnMainCameraChangedEvent(id(11)));m.process_queue();CHECK(c.count()==0);CHECK(m.is_queue_empty());
    }
}
