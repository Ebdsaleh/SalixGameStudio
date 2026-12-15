// QA-006: ScryingMirrorPanel is the Editor inspector of authored EntityArchetype/ElementArchetype data, distinct from inspecting live ECS Elements through reflected PropertyHandleLive. It BORROWS EditorContext, RealmManager, event and GUI services.
// Selection is tracked by stable SimpleGuid, not long-lived pointers into resizable archetype vectors. Deferred visibility, media paths and BoxCollider resizing reacquire owner/element IDs at execution, reject deleted or reactivated Realms, and use a weak callback-lifetime token to cancel work after panel destruction.
// Headless GuiFrame exercises real ImGui control state without GPU pixels or an OS picker. File-dialog tests deliver synthetic callbacks; successful results require unchanged activation/owner/property context. Camera presets must preserve authored YAML, preview and dirty snapshot rules, NOT silently overwrite live gameplay Camera during inspection.
// Tests for Editor/panels/ScryingMirrorPanel.
#include "../fixtures/HeadlessGuiFixtures.h"
#include <Editor/panels/ScryingMirrorPanel.h>
#include <Editor/events/EntitySelectedEvent.h>
#include <Editor/events/ElementSelectedEvent.h>
#include <Salix/events/sdl/SDLEvent.h>
namespace {
using namespace EditorCri;
struct MirrorProbe:ScryingMirrorPanel {void content(){on_panel_gui_update();} ImGuiWindowFlags flags()const{return get_window_flags();}};
struct MirrorFixture {PanelContext c; MirrorProbe panel; TempRealm file;
    MirrorFixture(){c.ctx.editor_realm_manager->load_realm_from_file(file.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 12, name: Local}}}]"));panel.initialize(&c.ctx);}
    void select(uint64_t n){EntitySelectedEvent e(id(n));panel.on_event(e);}
    void select_element(uint64_t n,uint64_t owner){ElementSelectedEvent e(id(n),id(owner));panel.on_event(e);}
};
}
TEST_SUITE("EditorCRI002_ScryingMirrorPanel") {
    // QA-006 teaching: Constructor sets stable inspector panel name, title, lock icon geometry and derived flags independently of any Realm.
    TEST_CASE("CRI002 ScryingMirrorPanel: constructor identity and derived flags") {
        MirrorProbe p; CHECK(p.get_name()=="Scrying Mirror Panel"); CHECK(p.get_title()=="Scrying Mirror"); CHECK(p.is_panel_derived()); CHECK(p.flags()==ImGuiWindowFlags_None);
    }

    // QA-006 teaching: initialize(nullptr) must leave existing visibility unchanged, not bind a nonexistent EditorContext.
    TEST_CASE("CRI002 ScryingMirrorPanel: null context leaves hidden state unchanged") {
        MirrorProbe p; p.set_visibility(false); p.initialize(nullptr); CHECK_FALSE(p.get_visibility());
    }

    // QA-006 teaching: Successful initialization uses LockablePanel base setup, shows inspector and subscribes it to Editor-category events.
    TEST_CASE("CRI002 ScryingMirrorPanel: initialize subscribes and restores visibility") {
        MirrorFixture f; CHECK(f.panel.get_visibility()); EntitySelectedEvent e(id(11)); f.c.events.dispatch(e); f.c.events.process_queue(); CHECK(f.panel.get_selected_entity_id_for_testing()==id(11));
    }

    // QA-006 teaching: Selecting a new Entity GUID invalidates previously selected Element ID to prevent editing a component of the old owner.
    TEST_CASE("CRI002 ScryingMirrorPanel: entity selection clears prior element") {
        MirrorFixture f; f.select_element(12,11); f.select(11); CHECK(f.panel.get_selected_entity_id_for_testing()==id(11)); CHECK_FALSE(f.panel.get_selected_element_id_for_testing().is_valid());
    }

    // QA-006 teaching: Element selection retains both owning Entity and concrete Element GUID as one coherent inspected target.
    TEST_CASE("CRI002 ScryingMirrorPanel: element selection keeps owner and element") {
        MirrorFixture f; f.select_element(12,11); CHECK(f.panel.get_selected_entity_id_for_testing()==id(11)); CHECK(f.panel.get_selected_element_id_for_testing()==id(12));
    }

    // QA-006 teaching: Entity deselection clears both stable selection IDs, avoiding stale pointer access.
    TEST_CASE("CRI002 ScryingMirrorPanel: entity deselection clears both IDs") {
        MirrorFixture f; f.select_element(12,11); f.select(0); CHECK_FALSE(f.panel.get_selected_entity_id_for_testing().is_valid()); CHECK_FALSE(f.panel.get_selected_element_id_for_testing().is_valid());
    }

    // QA-006 teaching: Element deselection also clears both IDs rather than retaining an orphaned owner in whole-element mode.
    TEST_CASE("CRI002 ScryingMirrorPanel: element deselection clears both IDs") {
        MirrorFixture f; f.select_element(12,11); f.select_element(0,11); CHECK_FALSE(f.panel.get_selected_entity_id_for_testing().is_valid()); CHECK_FALSE(f.panel.get_selected_element_id_for_testing().is_valid());
    }

    // QA-006 teaching: Unrelated events must not change selected Entity/Element GUIDs or current inspector state.
    TEST_CASE("CRI002 ScryingMirrorPanel: unrelated event leaves selection intact") {
        MirrorFixture f; f.select_element(12,11); WindowResizeEvent e(9,9); f.panel.on_event(e); CHECK(f.panel.get_selected_entity_id_for_testing()==id(11)); CHECK(f.panel.get_selected_element_id_for_testing()==id(12));
    }

    // QA-006 teaching: Idle inspector frame with no selection draws fallback and must not mutate authored Realm data.
    TEST_CASE("CRI002 ScryingMirrorPanel: unselected inspector draws without changing realm") {
        GuiFrame g; MirrorFixture f; CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.deferred_commands.empty()); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Idle selected Transform inspector reads editable fields without writing YAML when ImGui reports no input.
    TEST_CASE("CRI002 ScryingMirrorPanel: selected transform inspector renders without input mutation") {
        GuiFrame g; MirrorFixture f; f.select_element(12,11); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(g.draw([&]{f.panel.content();})>0); auto* a=f.c.ctx.editor_realm_manager->get_archetype(id(11)); REQUIRE(a); CHECK(a->elements[0].data["name"].as<std::string>()=="Local"); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }
}

TEST_SUITE("EditorCRI005_ScryingMirrorPanel") {
    // QA-006 teaching: Unregistered component must render a safe fallback and preserve unknown authored data for later reflection registration.
    TEST_CASE("CRI005 ScryingMirrorPanel: unregistered component can be inspected without changing data") {
        GuiFrame gui; MirrorFixture f;
        auto* a=f.c.ctx.editor_realm_manager->get_archetype(id(11)); REQUIRE(a);
        a->elements.push_back(element("CRI005_Unknown",13,"{name: Unsupported}"));
        f.select_element(13,11); auto before=YAML::Dump(a->elements.back().data);
        CHECK(gui.draw([&]{f.panel.content();})>0);
        CHECK(YAML::Dump(a->elements.back().data)==before);
        CHECK(f.c.ctx.deferred_commands.empty());
    }
    // QA-006 teaching: Missing editor RealmManager suppresses authored inspection before looking up EntityArchetypes.
    TEST_CASE("CRI005 ScryingMirrorPanel: absent realm manager suppresses inspector safely") {
        GuiFrame gui; MirrorFixture f; f.c.ctx.editor_realm_manager.reset();
        f.select(11); CHECK(gui.draw([&]{f.panel.content();})==0);
        CHECK(f.c.ctx.deferred_commands.empty());
    }
}



TEST_SUITE("EditorCRI006_ScryingMirrorPanel") {
    // QA-006 teaching: Whole Entity inspection must preserve selected identity, source YAML and snapshot when no fields are edited.
    TEST_CASE("CRI006 ScryingMirrorPanel: whole entity inspector preserves selection and source") {
        GuiFrame g; MirrorFixture f; f.select(11); auto before=YAML::Dump(f.c.ctx.editor_realm_manager->get_archetype(id(11))->elements[0].data); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.panel.get_selected_entity_id_for_testing()==id(11)); CHECK(YAML::Dump(f.c.ctx.editor_realm_manager->get_archetype(id(11))->elements[0].data)==before);
    }

    // QA-006 teaching: Stale Entity GUID renders safe fallback instead of selecting another Entity or dereferencing a deleted record.
    TEST_CASE("CRI006 ScryingMirrorPanel: stale entity selection renders fallback") {
        GuiFrame g; MirrorFixture f; f.select(99); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.deferred_commands.empty());
    }

    // QA-006 teaching: Stale Element GUID must not redirect a write to a different Element stored at a reused vector position.
    TEST_CASE("CRI006 ScryingMirrorPanel: stale element selection does not edit other element") {
        GuiFrame g; MirrorFixture f; f.select_element(99,11); CHECK(g.draw([&]{f.panel.content();})>0); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Live-inspection mode must not write authored YAML through Editor-only property handle paths.
    TEST_CASE("CRI006 ScryingMirrorPanel: live mode avoids YAML inspector mutations") {
        GuiFrame g; MirrorFixture f; f.select(11); f.c.ctx.data_mode=EditorDataMode::Live; CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.deferred_commands.empty()); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Hidden panel skips inspectable content without changing selection or pending authored state.
    TEST_CASE("CRI006 ScryingMirrorPanel: hidden content is suppressed") {
        GuiFrame g; MirrorFixture f; f.select(11); f.panel.set_visibility(false); CHECK(g.draw([&]{f.panel.content();})==0); CHECK(f.panel.get_selected_entity_id_for_testing()==id(11));
    }

    // QA-006 teaching: Collider inspection is safe without a sibling Sprite2D and must not invent dimensions.
    TEST_CASE("CRI006 ScryingMirrorPanel: box collider inspector without sprite remains unchanged") {
        GuiFrame g; MirrorFixture f; auto* a=f.c.ctx.editor_realm_manager->get_archetype(id(11)); REQUIRE(a); a->elements.push_back(element("BoxCollider",13,"{name: Bounds}")); a->elements.back().owner_id=a->id; f.c.ctx.editor_realm_manager->take_snapshot(); f.select_element(13,11); CHECK(g.draw([&]{f.panel.content();})>0); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: With authored Sprite2D width/height available, inspector may display a resize action without applying it on draw.
    TEST_CASE("CRI006 ScryingMirrorPanel: collider with authored sprite dimensions draws resize controls") {
        GuiFrame g; MirrorFixture f; auto* a=f.c.ctx.editor_realm_manager->get_archetype(id(11)); REQUIRE(a); a->elements.push_back(element("BoxCollider",13,"{name: Bounds}")); a->elements.back().owner_id=a->id; a->elements.push_back(element("Sprite2D",14,"{name: Image, width: 64, height: 32}")); a->elements.back().owner_id=a->id; f.select_element(13,11); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.deferred_commands.empty()); CHECK(a->elements.back().data["width"].as<int>()==64);
    }

    // QA-006 teaching: Unknown component type in whole inspector cannot prevent later supported components from rendering.
    TEST_CASE("CRI006 ScryingMirrorPanel: whole inspector skips unknown components and continues") {
        GuiFrame g; MirrorFixture f; auto* a=f.c.ctx.editor_realm_manager->get_archetype(id(11)); REQUIRE(a); a->elements.insert(a->elements.begin(),element("CRI006Unknown",13)); f.select(11); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(a->elements.size()==2); CHECK(f.c.ctx.deferred_commands.empty());
    }

    // QA-006 teaching: Locking inspector suppresses actual edit writes while permitting safe visible read-only content.
    TEST_CASE("CRI006 ScryingMirrorPanel: locked inspector renders without writing") {
        GuiFrame g; MirrorFixture f; f.select(11); f.panel.lock(); for(int i=0;i<2;++i)g.frame([&]{ImGui::SetNextWindowSize(ImVec2(600,400),ImGuiCond_Always); f.panel.on_gui_update();}); CHECK(f.panel.is_locked()); CHECK(g.current->DisabledStackSize==0); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Switching between two Entity selections must preserve each archetype's independent data.
    TEST_CASE("CRI006 ScryingMirrorPanel: switching selection between entities preserves both archetypes") {
        GuiFrame g; MirrorFixture f; auto a=entity(20,"Second"); a.elements.push_back(element("Transform",21,"{name: Other}")); f.c.ctx.editor_realm_manager->add_entity(a); f.select(11); CHECK(g.draw([&]{f.panel.content();})>0); f.select_element(21,20); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.editor_realm_manager->get_archetype(id(20))->elements[0].name=="Transform"); CHECK(f.panel.get_selected_element_id_for_testing()==id(21));
    }
}

#include <Salix/gui/DialogBox.h>
#include <Salix/gui/IGui.h>
#include <Salix/reflection/PropertyHandleYaml.h>
#include <Editor/events/PropertyValueChangedEvent.h>
namespace {
using namespace EditorCri;
struct MediaFixture {
    MirrorFixture f; TempRealm temp;
    std::filesystem::path old_root=Salix::g_project_root_path;
    struct Listener:IEventListener {
        int calls=0; SimpleGuid owner=SimpleGuid::invalid(),component=SimpleGuid::invalid();
        PropertyValue value=0; bool reload=false; std::string name;
        void on_event(IEvent& event) override {
            if(event.get_event_type()!=EventType::EditorPropertyValueChanged)return;
            auto& e=static_cast<PropertyValueChangedEvent&>(event);
            ++calls; owner=e.entity_id; component=e.element_id; value=e.new_value; reload=e.requires_reload;name=e.property_name;
        }
    } listener;
    MediaFixture(){
        Salix::g_project_root_path=std::filesystem::path(temp.path()).parent_path();
        auto* a=f.c.ctx.editor_realm_manager->get_archetype(id(11)); REQUIRE(a);
        auto e=element("Sprite2D",21,"{texture_path: old.png, width: 80, height: 40}");e.owner_id=a->id;a->elements.push_back(e);
        f.c.events.subscribe(EventCategory::Editor,&listener); f.select_element(21,11);
        for(std::string key:{"SelectImageFile","SelectAudioFile","SelectSourceFile","SelectFile"}){
            std::string title=key; REQUIRE(f.c.gui.create_dialog(key,title,Salix::DialogType::File,false));
        }
    }
    ~MediaFixture(){Salix::g_project_root_path=old_root;}
    ElementArchetype* sprite(){auto* a=f.c.ctx.editor_realm_manager->get_archetype(id(11));return a?a->get_element_by_id(id(21)):nullptr;}
    Salix::DialogBox* choose(UIHint hint,const char* key){
        auto* s=sprite();REQUIRE(s);Property p{};p.name="texture_path";p.type=PropertyType::String;p.hint=hint;
        PropertyHandleYaml h(p,&s->data);
        f.panel.select_media_for_testing(h,s,ByteMirror::get_type_info_by_name("Sprite2D"));
        CHECK(f.c.gui.shown_dialog==key);auto* d=f.c.gui.get_dialog(key);REQUIRE(d);return d;
    }
    void result(Salix::DialogBox* d,bool ok){Salix::FileDialogResult r{};r.is_ok=ok;r.file_path_name=temp.write("fixture");d->get_callback()(r);}
    void drain(){auto& q=f.c.ctx.deferred_commands;for(auto& cmd:q)cmd();q.clear();f.c.events.process_queue();}
};
}
TEST_SUITE("EditorCRI009_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Image-file UIHint selects matching dialog key and image extension filter; no physical picker is executed.
    TEST_CASE("CRI009 ScryingMirrorPanel: image selector configures image filters") {
        MediaFixture m; auto* d=m.choose(UIHint::ImageFile,"SelectImageFile"); CHECK(d->get_filters().find(".png")!=std::string::npos); CHECK(d->get_default_path()==Salix::g_project_root_path.string());
    }

    // QA-006 teaching: Audio-file UIHint selects audio filter and separate dialog key rather than using image extensions.
    TEST_CASE("CRI009 ScryingMirrorPanel: audio selector configures audio filters") {
        MediaFixture m; auto* d=m.choose(UIHint::AudioFile,"SelectAudioFile"); CHECK(d->get_filters().find(".wav")!=std::string::npos);
    }

    // QA-006 teaching: Source-file UIHint selects C++ source filter and dedicated dialog key.
    TEST_CASE("CRI009 ScryingMirrorPanel: source selector configures source filters") {
        MediaFixture m; auto* d=m.choose(UIHint::SourceFile,"SelectSourceFile"); CHECK(d->get_filters().find(".cpp")!=std::string::npos);
    }

    // QA-006 teaching: Generic file hint uses all-files filter without inventing a property-specific extension.
    TEST_CASE("CRI009 ScryingMirrorPanel: generic selector configures all files") {
        MediaFixture m; auto* d=m.choose(UIHint::FilePath,"SelectFile"); CHECK(d->get_filters().find("All Files")!=std::string::npos);
    }

    // QA-006 teaching: Cancelled dialog result must not enqueue any file path mutation into authored Element.
    TEST_CASE("CRI009 ScryingMirrorPanel: cancelled dialog does not queue mutation") {
        MediaFixture m; auto* d=m.choose(UIHint::ImageFile,"SelectImageFile"); m.result(d,false); CHECK(m.f.c.ctx.deferred_commands.empty()); CHECK(m.listener.calls==0);
    }

    // QA-006 teaching: Accepted result captures original owner/element/property identity rather than applying to whatever is selected later.
    TEST_CASE("CRI009 ScryingMirrorPanel: accepted file applies to original owner despite changed selection") {
        MediaFixture m; auto* d=m.choose(UIHint::ImageFile,"SelectImageFile"); m.f.select(99); m.result(d,true); REQUIRE(m.f.c.ctx.deferred_commands.size()==1); m.drain(); CHECK(m.listener.calls==1); CHECK(m.listener.owner==id(11)); CHECK(m.listener.component==id(21)); CHECK(m.listener.reload); CHECK(m.listener.name=="texture_path"); CHECK(std::get<std::string>(m.listener.value)=="fixture.realm");
    }

    // QA-006 teaching: Removing target component before callback execution invalidates the deferred file update safely.
    TEST_CASE("CRI009 ScryingMirrorPanel: removed component invalidates deferred file selection safely") {
        MediaFixture m; auto* d=m.choose(UIHint::ImageFile,"SelectImageFile"); m.result(d,true); m.f.c.ctx.editor_realm_manager->purge_element(id(11),id(21)); m.drain(); CHECK(m.listener.calls==0); CHECK(m.sprite()==nullptr);
    }

    // QA-006 teaching: Collider fit converts pixel dimensions via configured pixels-per-unit to world-space extents and retains unrelated depth.
    TEST_CASE("CRI009 ScryingMirrorPanel: collider resize computes world units and preserves depth") {
        MediaFixture m; auto c=element("BoxCollider",22,"{size: {x: 1,y: 1,z: 2}}"); c.owner_id=id(11); m.f.panel.resize_collider_for_testing(&c,m.sprite()); m.f.c.events.process_queue(); REQUIRE(m.listener.calls==1); auto v=std::get<Vector3>(m.listener.value); CHECK(v.x==doctest::Approx(.8)); CHECK(v.y==doctest::Approx(.4)); CHECK(v.z==2); CHECK(m.listener.component==id(22));
    }

    // QA-006 teaching: Invalid PPU falls back safely; fitted collider depth is clamped to intended minimum rather than becoming zero/nonfinite.
    TEST_CASE("CRI009 ScryingMirrorPanel: collider resize falls back for invalid pixel scale and clamps depth") {
        MediaFixture m; m.f.c.renderer.ppu=0; auto c=element("BoxCollider",22,"{size: {x: 1,y: 1,z: 0}}"); m.f.panel.resize_collider_for_testing(&c,m.sprite()); m.f.c.events.process_queue(); REQUIRE(m.listener.calls==1); auto v=std::get<Vector3>(m.listener.value); CHECK(v.x==doctest::Approx(.8)); CHECK(v.z==doctest::Approx(.1));
    }

    // QA-006 teaching: Missing or zero source texture dimensions cannot trigger an invalid collider fit command.
    TEST_CASE("CRI009 ScryingMirrorPanel: collider resize ignores missing or zero dimensions") {
        MediaFixture m; auto c=element("BoxCollider",22,"{size: {x: 1,y: 1,z: 1}}"); auto s=element("Sprite2D",21,"{width: 0, height: 40}"); m.f.panel.resize_collider_for_testing(&c,&s); m.f.panel.resize_collider_for_testing(&c,nullptr); m.f.c.events.process_queue(); CHECK(m.listener.calls==0);
    }
}

#include <Salix/ecs/Camera.h>
namespace {
using namespace EditorCri;
struct InspectorCameraFixture {
    MirrorFixture f;
    InspectorCameraFixture(){f.c.ctx.preview_realm=std::make_unique<Realm>("Preview");}
    Camera* camera(uint64_t n){auto* e=f.c.ctx.preview_realm->create_entity(id(n),"Camera");auto* c=e->add_element<Camera>();REQUIRE(c);return c;}
    void activate(uint64_t n,bool value=true){auto e=element("Camera",201,"{active: false}");e.owner_id=id(n);e.data["active"]=value;Property p{};p.name="active";p.type=PropertyType::Bool;PropertyHandleYaml h(p,&e.data);f.panel.activate_camera_for_testing(e,h);}
    SimpleGuid main(){return f.c.ctx.preview_realm->get_main_camera_entity_id();}
};
}
TEST_SUITE("EditorCRI011_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Activating a Camera component selects matching live Camera through current preview Realm by stable entity identity.
    TEST_CASE("CRI011 ScryingMirrorPanel: activation sets main live camera identity") {
        InspectorCameraFixture f;auto* c=f.camera(11);c->deactivate();f.activate(11);CHECK(f.main()==id(11));CHECK(c->get_is_active());
    }

    // QA-006 teaching: Selecting another Camera deactivates the former active component to keep one selected preview camera.
    TEST_CASE("CRI011 ScryingMirrorPanel: activating second camera deactivates first") {
        InspectorCameraFixture f;auto* a=f.camera(11);auto* b=f.camera(12);f.activate(11);f.activate(12);CHECK_FALSE(a->get_is_active());CHECK(b->get_is_active());CHECK(f.main()==id(12));
    }

    // QA-006 teaching: An Entity without Camera cannot become active preview Camera through inspector checkbox.
    TEST_CASE("CRI011 ScryingMirrorPanel: activation ignores entities without camera") {
        InspectorCameraFixture f;auto* a=f.camera(11);f.activate(11);f.f.c.ctx.preview_realm->create_entity(id(12),"Other");f.activate(12);CHECK(f.main()==id(11));CHECK(a->get_is_active());
    }

    // QA-006 teaching: Missing runtime Entity owner must make Camera activation a no-op, not choose an unrelated component.
    TEST_CASE("CRI011 ScryingMirrorPanel: activation ignores missing live owner") {
        InspectorCameraFixture f;auto* a=f.camera(11);f.activate(11);f.activate(99);CHECK(f.main()==id(11));CHECK(a->get_is_active());
    }

    // QA-006 teaching: False camera activation leaves prior selected main Camera identity unchanged.
    TEST_CASE("CRI011 ScryingMirrorPanel: false activation does not replace existing main camera") {
        InspectorCameraFixture f;auto* a=f.camera(11);f.camera(12);f.activate(11);f.activate(12,false);CHECK(f.main()==id(11));CHECK(a->get_is_active());
    }

    // QA-006 teaching: Absent preview Realm is a safe state; inspector cannot dereference preview camera graph.
    TEST_CASE("CRI011 ScryingMirrorPanel: absent preview realm is safe") {
        InspectorCameraFixture f;f.f.c.ctx.preview_realm.reset();CHECK_NOTHROW(f.activate(11));CHECK(f.f.c.ctx.preview_realm==nullptr);
    }

    // QA-006 teaching: Selecting one Camera deactivates additional previously active cameras in preview Realm.
    TEST_CASE("CRI011 ScryingMirrorPanel: camera activation deactivates additional active cameras") {
        InspectorCameraFixture f;auto* a=f.camera(11);auto* b=f.camera(12);auto* c=f.camera(13);a->activate();b->activate();f.activate(13);CHECK_FALSE(a->get_is_active());CHECK_FALSE(b->get_is_active());CHECK(c->get_is_active());
    }

    // QA-006 teaching: Selecting same Camera twice must preserve active state without clearing selection.
    TEST_CASE("CRI011 ScryingMirrorPanel: same camera can be selected twice without losing active state") {
        InspectorCameraFixture f;auto* a=f.camera(11);f.activate(11);f.activate(11);CHECK(a->get_is_active());CHECK(f.main()==id(11));
    }

    // QA-006 teaching: Dialog result delivered after panel destruction must see expired weak token and enqueue no update.
    TEST_CASE("CRI011 ScryingMirrorPanel: dialog result after panel destruction never queues an update") {
        MediaFixture m;auto p=std::make_unique<ScryingMirrorPanel>();p->initialize(&m.f.c.ctx);Property prop{};prop.name="texture_path";prop.type=PropertyType::String;prop.hint=UIHint::ImageFile;PropertyHandleYaml h(prop,&m.sprite()->data);p->select_media_for_testing(h,m.sprite(),ByteMirror::get_type_info_by_name("Sprite2D"));auto* d=m.f.c.gui.get_dialog("SelectImageFile");REQUIRE(d);p.reset();m.result(d,true);CHECK(m.f.c.ctx.deferred_commands.empty());
    }

    // QA-006 teaching: Deferred media callback after panel destructor must not access freed Pimpl or EditorContext pointers.
    TEST_CASE("CRI011 ScryingMirrorPanel: deferred media callback after panel destruction is inert") {
        MediaFixture m;auto p=std::make_unique<ScryingMirrorPanel>();p->initialize(&m.f.c.ctx);Property prop{};prop.name="texture_path";prop.type=PropertyType::String;prop.hint=UIHint::ImageFile;PropertyHandleYaml h(prop,&m.sprite()->data);p->select_media_for_testing(h,m.sprite(),ByteMirror::get_type_info_by_name("Sprite2D"));auto* d=m.f.c.gui.get_dialog("SelectImageFile");REQUIRE(d);m.result(d,true);REQUIRE(m.f.c.ctx.deferred_commands.size()==1);p.reset();m.drain();CHECK(m.listener.calls==0);
    }
}

namespace {
using namespace EditorCri;
struct VisibilityFixture {
    MirrorFixture f;
    VisibilityFixture(){f.c.ctx.preview_realm=std::make_unique<Realm>("Preview");f.c.ctx.preview_realm->create_entity(id(11),"Root");}
    auto* model(){return f.c.ctx.editor_realm_manager->get_archetype(id(11));}
    auto* live(){return f.c.ctx.preview_realm->get_entity_by_id(id(11));}
    void queue(bool visible){f.panel.queue_visibility_for_testing(id(11),visible);}
    void drain(){auto q=std::move(f.c.ctx.deferred_commands);f.c.ctx.deferred_commands.clear();for(auto& command:q)command();}
};
}
TEST_SUITE("EditorCRI013_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Visibility widget command is queued, not immediately applied during the ImGui frame.
    TEST_CASE("CRI013 ScryingMirrorPanel: visibility command is deferred until frame processing") {
        VisibilityFixture v;v.queue(false);REQUIRE(v.f.c.ctx.deferred_commands.size()==1);CHECK(v.model()->is_visible);CHECK(v.live()->is_visible());v.drain();CHECK_FALSE(v.model()->is_visible);CHECK_FALSE(v.live()->is_visible());
    }

    // QA-006 teaching: Toggling persisted Entity visibility marks authored record Modified and updates preview only at deferred execution.
    TEST_CASE("CRI013 ScryingMirrorPanel: visibility toggle marks saved entity modified") {
        VisibilityFixture v;v.queue(false);v.drain();CHECK(v.model()->state==ArchetypeState::Modified);CHECK(v.f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Restoring visibility to snapshot baseline can clear dirty state, unlike permanently accumulating Modified flags.
    TEST_CASE("CRI013 ScryingMirrorPanel: restored visibility clears dirty state") {
        VisibilityFixture v;v.queue(false);v.drain();v.queue(true);v.drain();CHECK(v.model()->is_visible);CHECK(v.live()->is_visible());CHECK_FALSE(v.f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: New unsaved Entity remains New even after visibility edit rather than falsely claiming persisted identity.
    TEST_CASE("CRI013 ScryingMirrorPanel: visibility of unsaved entity preserves New state") {
        VisibilityFixture v;v.model()->state=ArchetypeState::New;v.queue(false);v.drain();CHECK(v.model()->state==ArchetypeState::New);CHECK_FALSE(v.model()->is_visible);
    }

    // QA-006 teaching: Growing archetype vector before queued visibility executes must not invalidate GUID-based target relookup.
    TEST_CASE("CRI013 ScryingMirrorPanel: reallocated archetype vector does not invalidate queued visibility") {
        VisibilityFixture v;v.queue(false);for(uint64_t n=50;n<90;++n)v.f.c.ctx.editor_realm_manager->add_entity(entity(n));v.drain();CHECK_FALSE(v.model()->is_visible);CHECK_FALSE(v.live()->is_visible());
    }

    // QA-006 teaching: Removing owner before queued visibility executes must cancel it instead of modifying another record.
    TEST_CASE("CRI013 ScryingMirrorPanel: removed owner cannot receive queued visibility update") {
        VisibilityFixture v;v.queue(false);v.f.c.ctx.editor_realm_manager->purge_entity(id(11));v.drain();CHECK(v.model()==nullptr);
    }

    // QA-006 teaching: No preview Realm still permits authored visibility edit without dereferencing runtime object.
    TEST_CASE("CRI013 ScryingMirrorPanel: missing preview realm still updates authored visibility") {
        VisibilityFixture v;v.f.c.ctx.preview_realm.reset();v.queue(false);v.drain();CHECK_FALSE(v.model()->is_visible);
    }

    // QA-006 teaching: Changing selected Entity after queueing visibility must not redirect command away from captured owner GUID.
    TEST_CASE("CRI013 ScryingMirrorPanel: changed selection cannot redirect queued visibility") {
        VisibilityFixture v;v.f.c.ctx.editor_realm_manager->add_entity(entity(21));v.queue(false);v.f.select(21);v.drain();CHECK_FALSE(v.model()->is_visible);CHECK(v.f.c.ctx.editor_realm_manager->get_archetype(id(21))->is_visible);
    }

    // QA-006 teaching: Destroyed inspector cancels pending visibility work through callback-lifetime guard.
    TEST_CASE("CRI013 ScryingMirrorPanel: destroyed panel cannot execute queued visibility callback") {
        VisibilityFixture v;auto p=std::make_unique<ScryingMirrorPanel>();p->initialize(&v.f.c.ctx);p->queue_visibility_for_testing(id(11),false);REQUIRE(v.f.c.ctx.deferred_commands.size()==1);p.reset();v.drain();CHECK(v.model()->is_visible);CHECK(v.live()->is_visible());
    }

    // QA-006 teaching: Uninitialized inspector cannot submit visibility work when EditorContext is absent.
    TEST_CASE("CRI013 ScryingMirrorPanel: uninitialized inspector cannot queue visibility command") {
        ScryingMirrorPanel p;CHECK_NOTHROW(p.queue_visibility_for_testing(id(11),false));
    }
}

namespace {
using namespace EditorCri;
struct ResizeQueueFixture {
    MediaFixture m;
    ResizeQueueFixture(){auto* owner=m.f.c.ctx.editor_realm_manager->get_archetype(id(11));REQUIRE(owner);auto c=element("BoxCollider",22,"{size: {x: 1,y: 1,z: 2}}");c.owner_id=id(11);owner->elements.push_back(c);}
    void queue(){m.f.panel.queue_collider_resize_for_testing(id(11),id(22),id(21));}
    auto* owner(){return m.f.c.ctx.editor_realm_manager->get_archetype(id(11));}
    void drain(){m.drain();}
};
}
TEST_SUITE("EditorCRI014_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Queued collider fit dispatches only on deferred command processing, not during button draw.
    TEST_CASE("CRI014 ScryingMirrorPanel: queued collider resize dispatches only after deferred execution") {
        ResizeQueueFixture x;x.queue();REQUIRE(x.m.f.c.ctx.deferred_commands.size()==1);CHECK(x.m.listener.calls==0);x.drain();REQUIRE(x.m.listener.calls==1);CHECK(x.m.listener.component==id(22));auto v=std::get<Vector3>(x.m.listener.value);CHECK(v.x==doctest::Approx(.8));CHECK(v.y==doctest::Approx(.4));CHECK(v.z==2);
    }

    // QA-006 teaching: Component-vector reallocation between request and dispatch requires reacquiring collider/source IDs.
    TEST_CASE("CRI014 ScryingMirrorPanel: collider resize reacquires pointers after component vector grows") {
        ResizeQueueFixture x;x.queue();for(uint64_t n=100;n<150;++n)x.owner()->elements.push_back(element("Transform",n));x.drain();REQUIRE(x.m.listener.calls==1);CHECK(x.m.listener.component==id(22));
    }

    // QA-006 teaching: Entity-vector reallocation before deferred fit requires reacquiring owner instead of caching stale pointer.
    TEST_CASE("CRI014 ScryingMirrorPanel: collider resize reacquires owner after realm vector grows") {
        ResizeQueueFixture x;x.queue();for(uint64_t n=100;n<150;++n)x.m.f.c.ctx.editor_realm_manager->add_entity(entity(n));x.drain();CHECK(x.m.listener.calls==1);CHECK(x.m.listener.owner==id(11));
    }

    // QA-006 teaching: Purged target BoxCollider causes queued resize to abort without applying to a replacement.
    TEST_CASE("CRI014 ScryingMirrorPanel: removed target collider cancels queued resize") {
        ResizeQueueFixture x;x.queue();x.m.f.c.ctx.editor_realm_manager->purge_element(id(11),id(22));x.drain();CHECK(x.m.listener.calls==0);
    }

    // QA-006 teaching: Purged source Sprite2D texture makes queued resize invalid and must safely abort.
    TEST_CASE("CRI014 ScryingMirrorPanel: removed texture cancels queued resize") {
        ResizeQueueFixture x;x.queue();x.m.f.c.ctx.editor_realm_manager->purge_element(id(11),id(21));x.drain();CHECK(x.m.listener.calls==0);
    }

    // QA-006 teaching: Purged owner Entity invalidates pending collider resize before any write.
    TEST_CASE("CRI014 ScryingMirrorPanel: removed owner cancels queued resize") {
        ResizeQueueFixture x;x.queue();x.m.f.c.ctx.editor_realm_manager->purge_entity(id(11));x.drain();CHECK(x.m.listener.calls==0);
    }

    // QA-006 teaching: Selection change cannot hijack an already queued resize for a different owner.
    TEST_CASE("CRI014 ScryingMirrorPanel: changed selection cannot redirect resize") {
        ResizeQueueFixture x;x.queue();x.m.f.select(99);x.drain();CHECK(x.m.listener.calls==1);CHECK(x.m.listener.owner==id(11));
    }

    // QA-006 teaching: Deferred fit uses current loaded texture dimensions rather than stale values captured when button was pressed.
    TEST_CASE("CRI014 ScryingMirrorPanel: queued resize uses current texture dimensions") {
        ResizeQueueFixture x;x.queue();x.m.sprite()->data["width"]=200;x.m.sprite()->data["height"]=50;x.drain();REQUIRE(x.m.listener.calls==1);auto v=std::get<Vector3>(x.m.listener.value);CHECK(v.x==doctest::Approx(2));CHECK(v.y==doctest::Approx(.5));
    }

    // QA-006 teaching: Queued resize for an Element that is not a BoxCollider must reject without modifying unrelated component.
    TEST_CASE("CRI014 ScryingMirrorPanel: non collider target rejects queued resize") {
        ResizeQueueFixture x;x.queue();x.owner()->get_element_by_id(id(22))->type_name="Transform";x.drain();CHECK(x.m.listener.calls==0);
    }

    // QA-006 teaching: Uninitialized panel cannot enqueue collider resize without a valid EditorContext/Realm.
    TEST_CASE("CRI014 ScryingMirrorPanel: uninitialized panel cannot queue resize") {
        ScryingMirrorPanel p;CHECK_NOTHROW(p.queue_collider_resize_for_testing(id(11),id(22),id(21)));
    }
}

namespace {
using namespace EditorCri;
struct MirrorInputFixture {
    GuiFrame gui;
    MirrorFixture& f;
    explicit MirrorInputFixture(MirrorFixture& fixture):f(fixture){}
    void frame(){gui.draw([&]{f.panel.content();});}
    ImGuiWindow* window(){
        auto* w=ImGui::FindWindowByName("CRI002 offscreen host");
        REQUIRE(w);return w;
    }
    void show(){frame();frame();ImGui::FocusWindow(window());frame();}
    void activate(ImGuiID id){ImGui::ActivateItemByID(id);frame();}
    ImGuiID component_seed(ElementArchetype* e){
        REQUIRE(e);
        return window()->GetID(static_cast<void*>(e));
    }
    void resize(ElementArchetype* collider){
        const auto seed=component_seed(collider);
        int n=static_cast<int>(collider->id.get_value());
        activate(ImHashStr("Apply Resize",0,ImHashData(&n,sizeof(n),seed)));
    }
};
}
TEST_SUITE("EditorCRI020_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Headless ImGui visibility checkbox queues authored and preview update for current Entity GUID.
    TEST_CASE("CRI020 ScryingMirrorPanel: actual visibility checkbox queues authored and preview update"){
        VisibilityFixture v;v.f.select(11);
        MirrorInputFixture ui(v.f);ui.show();
        ui.activate(ui.window()->GetID("Visible"));
        REQUIRE(v.f.c.ctx.deferred_commands.size()==1);
        CHECK(v.model()->is_visible);CHECK(v.live()->is_visible());
        v.drain();
        CHECK_FALSE(v.model()->is_visible);CHECK_FALSE(v.live()->is_visible());
        CHECK(v.f.c.ctx.editor_realm_manager->is_dirty());
    }
    // QA-006 teaching: Two explicit checkbox toggles restore snapshot visibility baseline and can clear dirty state.
    TEST_CASE("CRI020 ScryingMirrorPanel: second actual visibility toggle restores clean snapshot"){
        VisibilityFixture v;v.f.select(11);
        MirrorInputFixture ui(v.f);ui.show();
        auto id=ui.window()->GetID("Visible");
        ui.activate(id);REQUIRE(v.f.c.ctx.deferred_commands.size()==1);v.drain();
        CHECK_FALSE(v.model()->is_visible);
        ui.frame();ui.activate(id);REQUIRE(v.f.c.ctx.deferred_commands.size()==1);v.drain();
        CHECK(v.model()->is_visible);CHECK(v.live()->is_visible());
        CHECK_FALSE(v.f.c.ctx.editor_realm_manager->is_dirty());
    }
    // QA-006 teaching: Element-only inspection must not expose whole-Entity visibility command as a component setter.
    TEST_CASE("CRI020 ScryingMirrorPanel: element-only view cannot queue whole entity visibility"){
        VisibilityFixture v;v.f.select_element(12,11);
        MirrorInputFixture ui(v.f);ui.show();
        ui.activate(ui.window()->GetID("Visible"));
        CHECK(v.f.c.ctx.deferred_commands.empty());
        CHECK(v.model()->is_visible);CHECK(v.live()->is_visible());
    }
    // QA-006 teaching: Actual Apply Resize widget submits deferred texture-based fit and does not synchronously mutate BoxCollider.
    TEST_CASE("CRI020 ScryingMirrorPanel: actual Apply Resize button defers texture-based collider update"){
        ResizeQueueFixture x;x.m.f.select_element(22,11);
        MirrorInputFixture ui(x.m.f);ui.show();
        ui.resize(x.owner()->get_element_by_id(id(22)));
        REQUIRE(x.m.f.c.ctx.deferred_commands.size()==1);
        CHECK(x.m.listener.calls==0);
        x.drain();REQUIRE(x.m.listener.calls==1);
        CHECK(x.m.listener.owner==id(11));CHECK(x.m.listener.component==id(22));
        auto v=std::get<Vector3>(x.m.listener.value);
        CHECK(v.x==doctest::Approx(.8));CHECK(v.y==doctest::Approx(.4));CHECK(v.z==2);
    }
    // QA-006 teaching: If no texture sibling exists, UI cannot queue a collider fit based on fabricated sizes.
    TEST_CASE("CRI020 ScryingMirrorPanel: no texture sibling means actual resize control cannot queue work"){
        ResizeQueueFixture x;
        x.m.f.c.ctx.editor_realm_manager->purge_element(id(11),id(21));
        x.m.f.select_element(22,11);
        MirrorInputFixture ui(x.m.f);ui.show();
        ui.resize(x.owner()->get_element_by_id(id(22)));
        CHECK(x.m.f.c.ctx.deferred_commands.empty());
        CHECK(x.m.listener.calls==0);
    }
}

namespace {
using namespace EditorCri;
ImGuiID inspector_widget(MirrorInputFixture& ui,ElementArchetype* e,const char* label) {
    REQUIRE(e);
    return ImHashStr(label,0,ImHashStr(e->type_name.c_str(),0,ui.component_seed(e)));
}
}
TEST_SUITE("EditorCRI022_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Reflected component visibility checkbox emits a typed property event for selected Element, not whole Entity.
    TEST_CASE("CRI022 ScryingMirrorPanel: actual reflected visibility checkbox emits component property event") {
        MediaFixture f;
        auto* e=f.sprite();REQUIRE(e);
        e->data["visible"]=true;
        MirrorInputFixture ui(f.f);ui.show();
        ui.activate(inspector_widget(ui,e,"##visible"));
        CHECK_FALSE(e->data["visible"].as<bool>());
        f.f.c.events.process_queue();
        REQUIRE(f.listener.calls==1);
        CHECK(f.listener.owner==id(11));
        CHECK(f.listener.component==id(21));
        CHECK(f.listener.name=="visible");
        CHECK_FALSE(std::get<bool>(f.listener.value));
    }
    // QA-006 teaching: Image browse widget opens registered dialog for selected Sprite2D but keeps existing path until callback.
    TEST_CASE("CRI022 ScryingMirrorPanel: actual media browse widget opens image dialog for selected sprite") {
        MediaFixture f;
        MirrorInputFixture ui(f.f);ui.show();
        ui.activate(inspector_widget(ui,f.sprite(),"...####texture_path"));
        CHECK(f.f.c.gui.shown_dialog=="SelectImageFile");
        auto* d=f.f.c.gui.get_dialog("SelectImageFile");
        REQUIRE(d);
        REQUIRE(d->get_callback());
        CHECK(f.f.c.ctx.deferred_commands.empty());
        CHECK(f.sprite()->data["texture_path"].as<std::string>()=="old.png");
    }
    // QA-006 teaching: Camera-active checkbox chooses the matching preview Camera rather than updating arbitrary selected Entity.
    TEST_CASE("CRI022 ScryingMirrorPanel: actual camera active checkbox selects corresponding preview camera") {
        InspectorCameraFixture f;
        auto* camera=f.camera(11);camera->deactivate();
        auto* owner=f.f.c.ctx.editor_realm_manager->get_archetype(id(11));REQUIRE(owner);
        auto e=element("Camera",21,"{active: false}");
        e.owner_id=id(11);owner->elements.push_back(e);
        f.f.select_element(21,11);
        MirrorInputFixture ui(f.f);ui.show();
        ui.activate(inspector_widget(ui,owner->get_element_by_id(id(21)),"##active"));
        CHECK(owner->get_element_by_id(id(21))->data["active"].as<bool>());
        CHECK(f.main()==id(11));
        CHECK(camera->get_is_active());
        CHECK_FALSE(f.f.c.events.is_queue_empty());
    }
}

TEST_SUITE("EditorCRI023_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Removing current source texture must reset fit selector to a surviving eligible sprite instead of keeping stale choice.
    TEST_CASE("CRI023 ScryingMirrorPanel: removing selected texture resets resize selector to surviving sibling") {
        ResizeQueueFixture x;
        x.m.sprite()->name="First Texture";
        auto second=element("Sprite2D",23,"{width: 150, height: 90}");
        second.owner_id=id(11);second.name="Second Texture";
        x.owner()->elements.push_back(second);
        x.m.f.select_element(22,11);
        MirrorInputFixture ui(x.m.f);ui.show();
        auto* collider=x.owner()->get_element_by_id(id(22));
        REQUIRE(collider);
        int n=22;
        const auto seed=ImHashData(&n,sizeof(n),ui.component_seed(collider));
        ui.activate(ImHashStr("Select Texture",0,seed));ui.frame();
        REQUIRE(ui.gui.current->OpenPopupStack.Size==1);
        auto* popup=ui.gui.current->OpenPopupStack.back().Window;
        REQUIRE(popup);
        ui.activate(ImHashStr("Second Texture",0,popup->GetID(1)));
        REQUIRE(ui.gui.current->OpenPopupStack.Size==0);
        ui.resize(collider);
        REQUIRE(x.m.f.c.ctx.deferred_commands.size()==1);
        x.drain();
        REQUIRE(x.m.listener.calls==1);
        auto first_result=std::get<Vector3>(x.m.listener.value);
        CHECK(first_result.x==doctest::Approx(1.5));
        CHECK(first_result.y==doctest::Approx(.9));

        x.m.f.c.ctx.editor_realm_manager->purge_element(id(11),id(23));
        ui.frame();ui.frame();
        collider=x.owner()->get_element_by_id(id(22));
        REQUIRE(collider);
        ui.resize(collider);
        REQUIRE(x.m.f.c.ctx.deferred_commands.size()==1);
        x.drain();
        REQUIRE(x.m.listener.calls==2);
        auto remaining=std::get<Vector3>(x.m.listener.value);
        CHECK(remaining.x==doctest::Approx(.8));
        CHECK(remaining.y==doctest::Approx(.4));
        CHECK(remaining.z==2);
    }
}

namespace {
using namespace EditorCri;
struct PreviewTextureFit {
    AssetManager assets;
    ResizeQueueFixture x;
    Sprite2D* sprite=nullptr;
    PreviewTextureFit(){
        auto& ctx=x.m.f.c.ctx;
        assets.initialize(&x.m.f.c.renderer);
        ctx.preview_realm=std::make_unique<Realm>("Preview");
        auto* owner=ctx.preview_realm->create_entity(id(11),"Root");
        REQUIRE(owner);
        sprite=owner->add_element<Sprite2D>();
        REQUIRE(sprite);
        sprite->set_id(id(21));
        sprite->load_texture(&assets,"old.png");
        REQUIRE(sprite->get_texture());
        REQUIRE(owner->get_element_by_id(id(21))==sprite);
    }
    ~PreviewTextureFit(){x.m.f.c.ctx.preview_realm.reset();assets.shutdown();}
    void check_fit(){
        REQUIRE(x.m.listener.calls==1);
        CHECK(x.m.listener.owner==id(11));
        CHECK(x.m.listener.component==id(22));
        CHECK(x.m.listener.name=="size");
        auto size=std::get<Vector3>(x.m.listener.value);
        CHECK(size.x==doctest::Approx(.8));
        CHECK(size.y==doctest::Approx(.4));
        CHECK(size.z==2);
    }
};
}
TEST_SUITE("EditorCRI025_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Loaded texture dimensions take precedence over out-of-date authored width/height when fitting Collider.
    TEST_CASE("CRI025 ScryingMirrorPanel: collider fit uses loaded texture instead of stale authored dimensions") {
        PreviewTextureFit f;
        f.x.m.sprite()->data["width"]=500;
        f.x.m.sprite()->data["height"]=300;
        const auto before=YAML::Dump(f.x.m.sprite()->data);
        f.x.queue();f.x.drain();f.check_fit();
        CHECK(YAML::Dump(f.x.m.sprite()->data)==before);
    }
    // QA-006 teaching: Apply Resize works with current loaded texture even when serialized dimension hints are absent.
    TEST_CASE("CRI025 ScryingMirrorPanel: actual resize widget accepts loaded texture without serialized dimensions") {
        PreviewTextureFit f;
        f.x.m.sprite()->data.remove("width");
        f.x.m.sprite()->data.remove("height");
        const auto before=YAML::Dump(f.x.m.sprite()->data);
        f.x.m.f.select_element(22,11);
        MirrorInputFixture ui(f.x.m.f);ui.show();
        ui.resize(f.x.owner()->get_element_by_id(id(22)));
        REQUIRE(f.x.m.f.c.ctx.deferred_commands.size()==1);
        f.x.drain();f.check_fit();
        CHECK(YAML::Dump(f.x.m.sprite()->data)==before);
    }
    // QA-006 teaching: If authored texture path changes while loaded preview still points to older image, deferred fit refuses stale dimensions.
    TEST_CASE("CRI025 ScryingMirrorPanel: changed authored path rejects stale loaded texture during deferred fit") {
        PreviewTextureFit f;
        f.x.queue();
        f.x.m.sprite()->data["texture_path"]="new.png";
        f.x.drain();
        CHECK(f.x.m.listener.calls==0);
        CHECK(f.sprite->get_texture_path()=="old.png");
    }
    // QA-006 teaching: Matching preview texture not loaded means fit must fail safely instead of falling back to invalid legacy hints.
    TEST_CASE("CRI025 ScryingMirrorPanel: unloaded matching preview cannot fit using legacy dimensions") {
        PreviewTextureFit f;
        f.sprite->load_texture(nullptr,"old.png");
        REQUIRE(f.sprite->get_texture()==nullptr);
        f.x.queue();f.x.drain();
        CHECK(f.x.m.listener.calls==0);
    }
    // QA-006 teaching: Malformed legacy width/height values cannot become collider extents when preview is unavailable.
    TEST_CASE("CRI025 ScryingMirrorPanel: malformed legacy dimensions fail safely without preview") {
        ResizeQueueFixture x;
        x.m.sprite()->data["width"]=YAML::Load("[invalid]");
        x.queue();CHECK_NOTHROW(x.drain());
        CHECK(x.m.listener.calls==0);
    }
    // QA-006 teaching: Missing preview Entity with matching ID falls back to explicit legacy dimensions without cross-Entity resource access.
    TEST_CASE("CRI025 ScryingMirrorPanel: preview without matching entity retains legacy sizing") {
        ResizeQueueFixture x;
        x.m.f.c.ctx.preview_realm=std::make_unique<Realm>("Preview");
        x.queue();x.drain();
        REQUIRE(x.m.listener.calls==1);
        auto size=std::get<Vector3>(x.m.listener.value);
        CHECK(size.x==doctest::Approx(.8));
        CHECK(size.y==doctest::Approx(.4));
        CHECK(size.z==2);
    }
    // QA-006 teaching: Missing preview component with matching ID uses safe authored legacy sizing rather than assuming a texture exists.
    TEST_CASE("CRI025 ScryingMirrorPanel: preview without matching component retains legacy sizing") {
        ResizeQueueFixture x;
        x.m.f.c.ctx.preview_realm=std::make_unique<Realm>("Preview");
        x.m.f.c.ctx.preview_realm->create_entity(id(11),"Root");
        x.queue();x.drain();
        REQUIRE(x.m.listener.calls==1);
        auto size=std::get<Vector3>(x.m.listener.value);
        CHECK(size.x==doctest::Approx(.8));
        CHECK(size.y==doctest::Approx(.4));
    }
}

#include <Salix/ecs/CameraPresets.h>
#include <Salix/reflection/EnumRegistry.h>
#include <Salix/serialization/YamlConverters.h>
#include <Editor/panels/WorldTreePanel.h>
#include <Editor/panels/RealmDesignerPanel.h>
#include <Editor/management/RealmLoader.h>

namespace {
using namespace EditorCri;
struct PresetInspectorFixture {
    MirrorFixture f;
    WorldTreePanel tree;
    RealmDesignerPanel designer;
    PresetInspectorFixture() {
        EnumRegistry::register_all_enums();
        f.c.ctx.editor_realm_manager->load_realm_from_file(f.file.write(
            "Entities: [{name: Rig, id: 11, elements: {"
            "Transform: {id: 12, allows_duplication: false, position: {x: 3, y: 5, z: 7}, rotation: {x: 0, y: 0, z: 0}, scale: {x: 1, y: 1, z: 1}}, "
            "Camera: {id: 21, projection_mode: Perspective, orthographic_size: 24, active: true}}}]"));
        tree.initialize(&f.c.ctx);
        designer.initialize(&f.c.ctx);
        REQUIRE(f.c.ctx.preview_realm);
        auto* live = f.c.ctx.preview_realm->create_entity(id(11), "Rig");
        REQUIRE(live);
        live->get_transform()->set_id(id(12));
        live->get_transform()->set_position(3,5,7);
        auto* c = live->add_element<Camera>();
        REQUIRE(c);
        c->set_id(id(21));
        c->set_orthographic_size(24);
        f.c.ctx.preview_realm->set_active_camera_entity(id(11));
        f.c.events.process_queue();
        f.select_element(21,11);
    }
    EntityArchetype* owner() { return f.c.ctx.editor_realm_manager->get_archetype(id(11)); }
    ElementArchetype* authored_camera() { return owner()->get_element_by_id(id(21)); }
    ElementArchetype* authored_transform() { return owner()->get_element_by_id(id(12)); }
    Entity* live() { return f.c.ctx.preview_realm->get_entity_by_id(id(11)); }
    bool apply(CameraPreset preset) { return f.panel.apply_camera_preset_for_testing(id(11),id(21),preset); }
};
}
TEST_SUITE("EditorCRI074p_ScryingMirrorPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Camera preset writes named enum and rotation YAML, updates matching preview and marks authored snapshot dirty.
    TEST_CASE("preset updates named YAML enum and rotation then preview and dirty state") {
        PresetInspectorFixture x;
        CHECK_FALSE(x.f.c.ctx.editor_realm_manager->is_dirty());
        REQUIRE(x.apply(CameraPreset::Isometric));
        CHECK(x.authored_camera()->data["projection_mode"].as<std::string>() == "Orthographic");
        auto r = x.authored_transform()->data["rotation"].as<Vector3>();
        CHECK(r.x == doctest::Approx(-35.2643897f));
        CHECK(r.y == doctest::Approx(45));
        CHECK(r.z == 0);
        CHECK(x.live()->get_element<Camera>()->get_projection_mode() == ProjectionMode::Perspective);
        x.f.c.events.process_queue();
        auto* c = x.live()->get_element<Camera>();
        CHECK(c->get_projection_mode() == ProjectionMode::Orthographic);
        CHECK(x.live()->get_transform()->get_rotation() == r);
        CHECK(x.live()->get_transform()->get_position() == Vector3(3,5,7));
        CHECK(c->get_orthographic_size() == doctest::Approx(24));
        CHECK(c->get_is_active());
        CHECK(x.authored_camera()->data["orthographic_size"].as<float>() == 24);
        CHECK(x.f.c.ctx.editor_realm_manager->is_dirty());
        CHECK(x.authored_camera()->state == ArchetypeState::Modified);
        CHECK(x.authored_transform()->state == ArchetypeState::Modified);
    }

    // QA-006 teaching: Returning Camera preset to its original fields restores clean snapshot equivalence.
    TEST_CASE("returning to initial preset restores clean snapshot") {
        PresetInspectorFixture x;
        REQUIRE(x.apply(CameraPreset::Dimetric2To1));
        x.f.c.events.process_queue();
        REQUIRE(x.apply(CameraPreset::Perspective));
        x.f.c.events.process_queue();
        CHECK_FALSE(x.f.c.ctx.editor_realm_manager->is_dirty());
        CHECK(x.owner()->state == ArchetypeState::UnModified);
        CHECK(x.live()->get_transform()->get_rotation() == Vector3(0,0,0));
    }

    // QA-006 teaching: Custom/invalid/wrong Camera selections must not partially mutate authored YAML or preview state.
    TEST_CASE("custom invalid and wrong selection leave authored and preview state intact") {
        PresetInspectorFixture x;
        CHECK_FALSE(x.apply(CameraPreset::Custom));
        CHECK_FALSE(x.apply(static_cast<CameraPreset>(99)));
        CHECK_FALSE(x.f.panel.apply_camera_preset_for_testing(id(99),id(21),CameraPreset::Isometric));
        CHECK_FALSE(x.f.panel.apply_camera_preset_for_testing(id(11),id(12),CameraPreset::Isometric));
        CHECK(x.f.c.events.is_queue_empty());
        CHECK_FALSE(x.f.c.ctx.editor_realm_manager->is_dirty());
        CHECK(x.live()->get_element<Camera>()->get_projection_mode() == ProjectionMode::Perspective);
    }

    // QA-006 teaching: Missing Transform or live-inspector mode rejects preset application without half-updating Camera fields.
    TEST_CASE("missing transform or live inspector mode rejects preset without partial edits") {
        PresetInspectorFixture x;
        x.f.c.ctx.data_mode = EditorDataMode::Live;
        CHECK_FALSE(x.apply(CameraPreset::Isometric));
        x.f.c.ctx.data_mode = EditorDataMode::Yaml;
        x.authored_transform()->type_name = "Other";
        CHECK_FALSE(x.apply(CameraPreset::Isometric));
        CHECK(x.authored_camera()->data["projection_mode"].as<std::string>() == "Perspective");
        CHECK(x.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Preset-authored YAML fields survive export and independent RealmLoader readback, not just transient UI state.
    TEST_CASE("preset authored fields survive YAML export and real RealmLoader reload") {
        PresetInspectorFixture x;
        REQUIRE(x.apply(CameraPreset::Dimetric2To1));
        x.f.c.events.process_queue();
        YAML::Node out;
        YAML::Node entity;
        entity["id"] = 11;
        entity["name"] = "Rig";
        for (auto& elem : x.owner()->elements) {
            YAML::Node data = YAML::Clone(elem.data);
            data["id"] = elem.id.get_value();
            entity["elements"][elem.type_name] = data;
        }
        out["Entities"].push_back(entity);
        TempRealm saved;
        auto loaded = load_archetypes_from_file(saved.write(YAML::Dump(out)));
        REQUIRE(loaded.size() == 1);
        auto* c = loaded[0].get_element_by_id(id(21));
        auto* t = loaded[0].get_element_by_id(id(12));
        REQUIRE(c);
        REQUIRE(t);
        CHECK(c->data["projection_mode"].as<std::string>() == "Orthographic");
        CHECK(t->data["rotation"].as<Vector3>() == Vector3(-30,45,0));
        CHECK(c->data["orthographic_size"].as<float>() == 24);
    }

    // QA-006 teaching: Rendering preset dropdown does not implicitly apply a choice without explicit user activation.
    TEST_CASE("camera selector renders without automatically applying any preset") {
        GuiFrame gui;
        PresetInspectorFixture x;
        CHECK(gui.draw([&]{x.f.panel.content();}) > 0);
        CHECK(gui.draw([&]{x.f.panel.content();}) > 0);
        CHECK(x.f.c.events.is_queue_empty());
        CHECK_FALSE(x.f.c.ctx.editor_realm_manager->is_dirty());
    }
}

TEST_SUITE("CRI077h3b1_RealmScope") {
    using namespace EditorCri;
    // QA-006 teaching: Dialog result from old Realm activation cannot affect a different Realm or a later return to same Realm identity.
    TEST_CASE("Old file dialog result cannot reach a different Realm or a later activation of the same Realm") {
        MediaFixture m;
        auto* dialog=m.choose(UIHint::ImageFile,"SelectImageFile");
        auto stale=dialog->get_callback();
        REQUIRE(stale);
        m.f.c.ctx.begin_realm_edit_scope();
        m.f.panel.reset_realm_interaction();
        CHECK_FALSE(m.f.panel.get_selected_entity_id_for_testing().is_valid());
        CHECK_FALSE(m.f.panel.get_selected_element_id_for_testing().is_valid());
        Salix::FileDialogResult result{};result.is_ok=true;result.file_path_name=m.temp.write("fixture");
        stale(result);
        CHECK(m.f.c.ctx.deferred_commands.empty());
        m.f.c.ctx.begin_realm_edit_scope(); // A -> B -> A
        stale(result);
        CHECK(m.f.c.ctx.deferred_commands.empty());
        CHECK(m.listener.calls==0);
        dialog=m.choose(UIHint::ImageFile,"SelectImageFile");
        m.result(dialog,true);
        REQUIRE(m.f.c.ctx.deferred_commands.size()==1);
        m.drain();
        CHECK(m.listener.calls==1);CHECK(m.listener.owner==id(11));CHECK(m.listener.component==id(21));
    }

    // QA-006 teaching: Already enqueued media and visibility callbacks expire when EditorContext/Realm activation changes, preventing stale commands.
    TEST_CASE("Already queued file dialog and visibility work expire with their activation") {
        MediaFixture m;
        auto* dialog=m.choose(UIHint::ImageFile,"SelectImageFile");
        m.result(dialog,true);
        m.f.panel.queue_visibility_for_testing(id(11),false);
        REQUIRE(m.f.c.ctx.deferred_commands.size()==2);
        m.f.c.ctx.begin_realm_edit_scope();
        m.drain();
        CHECK(m.listener.calls==0);
        CHECK(m.f.c.ctx.editor_realm_manager->get_archetype(id(11))->is_visible);
        CHECK(m.sprite()->data["texture_path"].as<std::string>()=="old.png");
    }
}
