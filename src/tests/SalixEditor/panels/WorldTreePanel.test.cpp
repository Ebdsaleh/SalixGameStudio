// QA-006 suite contract: World Tree represents authored archetypes and hierarchy, uses full persistent IDs for ImGui identity and selection, and updates YAML/snapshot status through manager. Deferred actions capture original IDs and lifetime; activation changes invalidate stale work. Drop validation rejects missing/self/cyclic/current-parent targets before delegation. UI rename cancel/confirm and creation/purge actions use headless ImGui fixtures, not physical interaction or gameplay scripting.
// Tests for Editor/panels/WorldTreePanel.
#include "../fixtures/HeadlessGuiFixtures.h"
#include <cstring>
#include <Editor/panels/WorldTreePanel.h>
#include <Editor/events/EntitySelectedEvent.h>
#include <Editor/events/ElementSelectedEvent.h>
#include <Editor/events/PropertyValueChangedEvent.h>
#include <Salix/events/sdl/SDLEvent.h>
namespace {
using namespace EditorCri;
struct TreeProbe : WorldTreePanel { void content(){on_panel_gui_update();} ImGuiWindowFlags flags()const{return get_window_flags();} };
struct TreeFixture { PanelContext c; TreeProbe panel; TempRealm file;
    TreeFixture(){c.ctx.editor_realm_manager->load_realm_from_file(file.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 12, name: Original}}}]")); panel.initialize(&c.ctx);}
    EntityArchetype* root(){return c.ctx.editor_realm_manager->get_archetype(id(11));}
    void change(uint64_t entity_id,uint64_t element_id,const char* name,PropertyValue value){PropertyValueChangedEvent e(id(entity_id),id(element_id),"Transform",name,value);panel.on_event(e);}
};
}
TEST_SUITE("EditorCRI002_WorldTreePanel") {
    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): p.get_name()=="World Tree Panel".
    TEST_CASE("CRI002 WorldTreePanel: constructor sets window identity and flags") {
        TreeProbe p; CHECK(p.get_name()=="World Tree Panel"); CHECK(p.get_title()=="World Tree"); CHECK(p.is_panel_derived()); CHECK(p.flags()==ImGuiWindowFlags_None);
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): p.get_visibility().
    TEST_CASE("CRI002 WorldTreePanel: null init preserves existing visibility") {
        TreeProbe p; p.set_visibility(false); p.initialize(nullptr); CHECK_FALSE(p.get_visibility());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): p.get_visibility().
    TEST_CASE("CRI002 WorldTreePanel: initialization restores visibility and unlocked icon") {
        PanelContext c; TreeProbe p; p.set_visibility(false); p.initialize(&c.ctx); CHECK(p.get_visibility()); CHECK(p.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.c.ctx.selected_element_id.is_valid().
    TEST_CASE("CRI002 WorldTreePanel: entity selection updates shared context and clears element") {
        TreeFixture f; f.c.ctx.selected_element_id=id(77); EntitySelectedEvent e(id(11)); f.panel.on_event(e); CHECK(f.c.ctx.selected_entity_id==id(11)); CHECK_FALSE(f.c.ctx.selected_element_id.is_valid());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): f.c.ctx.selected_entity_id==id(11).
    TEST_CASE("CRI002 WorldTreePanel: element event delivered through subscription") {
        TreeFixture f; ElementSelectedEvent e(id(12),id(11)); f.c.events.dispatch(e); f.c.events.process_queue(); CHECK(f.c.ctx.selected_entity_id==id(11)); CHECK(f.c.ctx.selected_element_id==id(12));
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.c.ctx.selected_entity_id.is_valid().
    TEST_CASE("CRI002 WorldTreePanel: deselection clears stable IDs") {
        TreeFixture f; f.c.ctx.selected_entity_id=id(11); f.c.ctx.selected_element_id=id(12); EntitySelectedEvent e(SimpleGuid::invalid()); f.panel.on_event(e); CHECK_FALSE(f.c.ctx.selected_entity_id.is_valid()); CHECK_FALSE(f.c.ctx.selected_element_id.is_valid());
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->elements[0].name=="Renamed".
    TEST_CASE("CRI002 WorldTreePanel: name change updates YAML and dirty states") {
        TreeFixture f; f.change(11,12,"name",std::string("Renamed")); REQUIRE(f.root()); REQUIRE(f.root()->elements.size()==1); CHECK(f.root()->elements[0].name=="Renamed"); CHECK(f.root()->elements[0].data["name"].as<std::string>()=="Renamed"); CHECK(f.root()->state==ArchetypeState::Modified);
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->state==ArchetypeState::UnModified.
    TEST_CASE("CRI002 WorldTreePanel: restoring original name clears modified states") {
        TreeFixture f; f.change(11,12,"name",std::string("Renamed")); f.change(11,12,"name",std::string("Original")); REQUIRE(f.root()); CHECK(f.root()->state==ArchetypeState::UnModified); CHECK(f.root()->elements[0].state==ArchetypeState::UnModified);
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI002 WorldTreePanel: missing IDs and unrelated event do not mutate realm") {
        TreeFixture f; f.change(99,12,"name",std::string("Bad")); f.change(11,99,"name",std::string("Bad")); WindowResizeEvent e(5,5); f.panel.on_event(e); REQUIRE(f.root()); CHECK(f.root()->elements[0].name=="Original"); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI002 WorldTreePanel: offscreen hierarchy drawing preserves the model") {
        GuiFrame g; TreeFixture f; CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.editor_realm_manager->get_realm_size()==1); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }
}



TEST_SUITE("EditorCRI006_WorldTreePanel") {
    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): n["x"].as<float>()==2.
    TEST_CASE("CRI006 WorldTreePanel: position event preserves vector components") {
        TreeFixture f; f.change(11,12,"position",Vector3(2,3,4)); auto n=f.root()->elements[0].data["position"]; CHECK(n["x"].as<float>()==2); CHECK(n["y"].as<float>()==3); CHECK(n["z"].as<float>()==4);
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->elements[0].name=="Original".
    TEST_CASE("CRI006 WorldTreePanel: visibility event changes YAML without replacing name") {
        TreeFixture f; f.change(11,12,"visible",false); CHECK_FALSE(f.root()->elements[0].data["visible"].as<bool>()); CHECK(f.root()->elements[0].name=="Original");
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->elements[0].data["projection_mode"].as<std::string>()=="Orthographic".
    TEST_CASE("CRI006 WorldTreePanel: projection event does not overwrite stored enum string") {
        TreeFixture f; f.root()->elements[0].data["projection_mode"]="Orthographic"; f.change(11,12,"projection_mode",0); CHECK(f.root()->elements[0].data["projection_mode"].as<std::string>()=="Orthographic");
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): f.root()->elements[0].name=="Original".
    TEST_CASE("CRI006 WorldTreePanel: nonstring name event preserves mirrored name") {
        TreeFixture f; f.change(11,12,"name",42); CHECK(f.root()->elements[0].name=="Original");
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): f.c.ctx.editor_realm_manager->realm_is_empty().
    TEST_CASE("CRI006 WorldTreePanel: empty hierarchy renders without new entities") {
        GuiFrame g; TreeFixture f; f.c.ctx.editor_realm_manager->clear_realm(); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.editor_realm_manager->realm_is_empty());
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI006 WorldTreePanel: selected root rendered without changing selection") {
        GuiFrame g; TreeFixture f; EntitySelectedEvent e(id(11)); f.panel.on_event(e); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.selected_entity_id==id(11)); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): g.draw([&]{f.panel.content();})==0.
    TEST_CASE("CRI006 WorldTreePanel: missing manager suppresses content") {
        GuiFrame g; TreeFixture f; f.c.ctx.editor_realm_manager.reset(); CHECK(g.draw([&]{f.panel.content();})==0);
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): f.c.ctx.editor_realm_manager->get_archetype(id(20))->state==ArchetypeState::New.
    TEST_CASE("CRI006 WorldTreePanel: new root rendered with its unsaved state") {
        GuiFrame g; TreeFixture f; auto a=entity(20,"Unsaved"); a.state=ArchetypeState::New; f.c.ctx.editor_realm_manager->add_entity(a); CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.c.ctx.editor_realm_manager->get_archetype(id(20))->state==ArchetypeState::New);
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->state==ArchetypeState::Modified.
    TEST_CASE("CRI006 WorldTreePanel: modified root rendered without clearing dirty state") {
        GuiFrame g; TreeFixture f; f.root()->name="Edited"; f.root()->state=ArchetypeState::Modified; CHECK(g.draw([&]{f.panel.content();})>0); CHECK(f.root()->state==ArchetypeState::Modified); CHECK(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): r[0].id==id(11).
    TEST_CASE("CRI006 WorldTreePanel: multiple root entries stay in model order after rendering") {
        GuiFrame g; TreeFixture f; f.c.ctx.editor_realm_manager->add_entity(entity(20,"Second")); f.c.ctx.editor_realm_manager->add_entity(entity(21,"Third")); CHECK(g.draw([&]{f.panel.content();})>0); const auto& r=f.c.ctx.editor_realm_manager->get_realm(); REQUIRE(r.size()==3); CHECK(r[0].id==id(11)); CHECK(r[1].id==id(20)); CHECK(r[2].id==id(21));
    }
}


namespace {
using namespace EditorCri;
void open_root(GuiFrame& g,TreeFixture& f) {
    g.draw([&]{f.panel.content();}); g.draw([&]{f.panel.content();});
    ImGuiWindow* child=nullptr;
    for(auto* w:g.current->Windows) if(std::string(w->Name).find("WorldTreeContent")!=std::string::npos)child=w;
    REQUIRE(child);
    const ImGuiID seed=child->GetID("11");
    void* ptr=reinterpret_cast<void*>(static_cast<uintptr_t>(11));
    const ImGuiID root_id=ImHashData(&ptr,sizeof(ptr),seed);
    child->StateStorage.SetInt(root_id,1);
    g.draw([&]{f.panel.content();});
    CHECK(child->StateStorage.GetInt(root_id)==1);
}
} // namespace
TEST_SUITE("EditorCRI007_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI007 WorldTreePanel: expanded root renders original component without dirtying snapshot") {
        GuiFrame g; TreeFixture f; open_root(g,f); CHECK(f.root()->elements[0].name=="Original"); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK): f.c.ctx.selected_entity_id==id(11).
    TEST_CASE("CRI007 WorldTreePanel: expanded root renders selected element without replacing owner selection") {
        GuiFrame g; TreeFixture f; ElementSelectedEvent e(id(12),id(11)); f.panel.on_event(e); open_root(g,f); CHECK(f.c.ctx.selected_entity_id==id(11)); CHECK(f.c.ctx.selected_element_id==id(12));
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->elements[0].state==ArchetypeState::Modified.
    TEST_CASE("CRI007 WorldTreePanel: expanded modified element retains dirty state") {
        GuiFrame g; TreeFixture f; f.change(11,12,"name",std::string("Edited")); open_root(g,f); CHECK(f.root()->elements[0].state==ArchetypeState::Modified); CHECK(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): f.root()->elements.back().state==ArchetypeState::New.
    TEST_CASE("CRI007 WorldTreePanel: expanded new component retains unsaved state") {
        GuiFrame g; TreeFixture f; auto a=element("Sprite2D",20); a.state=ArchetypeState::New; f.root()->elements.push_back(a); open_root(g,f); CHECK(f.root()->elements.back().state==ArchetypeState::New); CHECK(f.root()->elements.size()==2);
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): f.c.ctx.editor_realm_manager->get_archetype(id(20))->parent_id==id(11).
    TEST_CASE("CRI007 WorldTreePanel: expanded root traverses child with stable parent reference") {
        GuiFrame g; TreeFixture f; auto a=entity(20,"Child"); a.parent_id=id(11); f.c.ctx.editor_realm_manager->add_child_entity(a); open_root(g,f); REQUIRE(f.c.ctx.editor_realm_manager->get_archetype(id(20))); CHECK(f.c.ctx.editor_realm_manager->get_archetype(id(20))->parent_id==id(11)); CHECK(f.root()->child_ids.size()==1);
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): f.root()->elements[0].id==id(12).
    TEST_CASE("CRI007 WorldTreePanel: expanded hierarchy preserves child and component ordering") {
        GuiFrame g; TreeFixture f; auto a=entity(20,"Child"); a.parent_id=id(11); f.c.ctx.editor_realm_manager->add_child_entity(a); f.root()->elements.push_back(element("BoxCollider",21)); open_root(g,f); REQUIRE(f.root()->elements.size()==2); CHECK(f.root()->elements[0].id==id(12)); CHECK(f.root()->elements[1].id==id(21)); CHECK(f.root()->child_ids[0]==id(20));
    }

    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK): f.c.ctx.editor_realm_manager->get_archetype(id(99))==nullptr.
    TEST_CASE("CRI007 WorldTreePanel: expanded tree tolerates missing child reference") {
        GuiFrame g; TreeFixture f; f.root()->child_ids.push_back(id(99)); open_root(g,f); CHECK(f.c.ctx.editor_realm_manager->get_archetype(id(99))==nullptr); CHECK(f.root()->child_ids[0]==id(99));
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI007 WorldTreePanel: multiple edits on same property restore snapshot and state") {
        TreeFixture f; f.change(11,12,"name",std::string("A")); f.change(11,12,"name",std::string("B")); CHECK(f.root()->elements[0].state==ArchetypeState::Modified); f.change(11,12,"name",std::string("Original")); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): f.root()->elements[0].state==ArchetypeState::New.
    TEST_CASE("CRI007 WorldTreePanel: editing new component does not lose new-state indicator") {
        TreeFixture f; f.root()->elements[0].state=ArchetypeState::New; f.root()->state=ArchetypeState::New; f.change(11,12,"name",std::string("Renamed")); CHECK(f.root()->elements[0].state==ArchetypeState::New); CHECK(f.root()->state==ArchetypeState::New);
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): p.get_name()=="World Tree Panel".
    TEST_CASE("CRI007 WorldTreePanel: entity and property events before initialization are harmless") {
        TreeProbe p; EntitySelectedEvent e(id(11)); p.on_event(e); PropertyValueChangedEvent change(id(11),id(12),"Transform","name",std::string("A")); p.on_event(change); CHECK(p.get_name()=="World Tree Panel");
    }
}


namespace {
using namespace EditorCri;
struct DropFixture {
    PanelContext c; TreeProbe panel; TempRealm file;
    DropFixture(){c.ctx.editor_realm_manager->load_realm_from_file(file.write("Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}, {name: Grandchild, id: 13, parent: 12}, {name: Other, id: 14}]"));panel.initialize(&c.ctx);}
    auto* get(uint64_t n){return c.ctx.editor_realm_manager->get_archetype(id(n));}
    void drop(uint64_t a,uint64_t b){panel.process_entity_drop_for_testing(id(a),id(b));}
};
}
TEST_SUITE("EditorCRI009_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI009 WorldTreePanel: missing dragged ID queues no action") {
        DropFixture f; f.drop(99,14); CHECK(f.c.events.is_queue_empty()); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI009 WorldTreePanel: same parent drop preserves clean model") {
        DropFixture f; f.drop(12,11); CHECK(f.get(12)->parent_id==id(11)); CHECK(f.c.events.is_queue_empty()); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.get(11)->parent_id.is_valid().
    TEST_CASE("CRI009 WorldTreePanel: self drop does not create a cycle") {
        DropFixture f; f.drop(11,11); CHECK_FALSE(f.get(11)->parent_id.is_valid()); CHECK(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.get(11)->parent_id.is_valid().
    TEST_CASE("CRI009 WorldTreePanel: direct descendant drop rejected") {
        DropFixture f; f.drop(11,12); CHECK_FALSE(f.get(11)->parent_id.is_valid()); CHECK(f.get(12)->parent_id==id(11)); CHECK(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.get(11)->parent_id.is_valid().
    TEST_CASE("CRI009 WorldTreePanel: deep descendant drop rejected") {
        DropFixture f; f.drop(11,13); CHECK_FALSE(f.get(11)->parent_id.is_valid()); CHECK(f.get(13)->parent_id==id(12)); CHECK(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI009 WorldTreePanel: missing target leaves original hierarchy intact") {
        DropFixture f; f.drop(12,99); CHECK(f.get(12)->parent_id==id(11)); CHECK(f.c.events.is_queue_empty()); CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.c.events.is_queue_empty().
    TEST_CASE("CRI009 WorldTreePanel: valid drop marks old parent new parent and child modified") {
        DropFixture f; f.drop(12,14); CHECK(f.get(12)->parent_id==id(14)); CHECK(f.get(11)->state==ArchetypeState::Modified); CHECK(f.get(14)->state==ArchetypeState::Modified); CHECK(f.get(12)->state==ArchetypeState::Modified); CHECK_FALSE(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.get(12)->parent_id.is_valid().
    TEST_CASE("CRI009 WorldTreePanel: drop to root keeps child subtree intact") {
        DropFixture f; f.drop(12,0); CHECK_FALSE(f.get(12)->parent_id.is_valid()); CHECK(f.get(13)->parent_id==id(12)); CHECK(f.get(11)->child_ids.empty()); CHECK(f.c.ctx.editor_realm_manager->get_hierarchy().size()==3);
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK): f.get(12)->state==ArchetypeState::New.
    TEST_CASE("CRI009 WorldTreePanel: drop preserves new unsaved entity and parent states") {
        DropFixture f; f.get(12)->state=ArchetypeState::New; f.get(14)->state=ArchetypeState::New; f.drop(12,14); CHECK(f.get(12)->state==ArchetypeState::New); CHECK(f.get(14)->state==ArchetypeState::New); CHECK(f.get(12)->parent_id==id(14));
    }

    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK): p.get_name()=="World Tree Panel".
    TEST_CASE("CRI009 WorldTreePanel: drop before initialization performs no work") {
        TreeProbe p; CHECK_NOTHROW(p.process_entity_drop_for_testing(id(11),id(14))); CHECK(p.get_name()=="World Tree Panel");
    }
}

namespace {
using namespace EditorCri;
void run_tree_commands(TreeFixture& f) {
    auto pending=std::move(f.c.ctx.deferred_commands);
    f.c.ctx.deferred_commands.clear();
    for(auto& command:pending) command();
}
void add_tree_component(const char* type) {
    TreeFixture f;
    SimpleGuid::update_next_id(100000);
    auto count=f.root()->elements.size();
    f.panel.queue_add_element_for_testing(id(11),type);
    REQUIRE(f.c.ctx.deferred_commands.size()==1);
    CHECK(f.root()->elements.size()==count);
    run_tree_commands(f);
    REQUIRE(f.root()->elements.size()==count+1);
    const auto& component=f.root()->elements.back();
    CHECK(component.type_name==type);
    CHECK(component.owner_id==id(11));
    CHECK(component.id.is_valid());
    CHECK(f.c.ctx.selected_entity_id==id(11));
    CHECK_FALSE(f.c.events.is_queue_empty());
}
}
TEST_SUITE("EditorCRI011_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): f.c.ctx.selected_element_id.is_valid().
    TEST_CASE("CRI011 WorldTreePanel: root menu command defers actual creation and selects new root") {
        TreeFixture f; SimpleGuid::update_next_id(100000); f.c.ctx.selected_element_id=id(12); f.panel.queue_add_root_for_testing(); CHECK(f.c.ctx.editor_realm_manager->get_realm_size()==1); run_tree_commands(f); REQUIRE(f.c.ctx.editor_realm_manager->get_realm_size()==2); auto selected=f.c.ctx.selected_entity_id; CHECK(selected!=id(11)); CHECK_FALSE(f.c.ctx.selected_element_id.is_valid()); REQUIRE(f.c.ctx.editor_realm_manager->get_archetype(selected)); CHECK_FALSE(f.c.ctx.editor_realm_manager->get_archetype(selected)->parent_id.is_valid());
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (helper or smoke boundary): Shared helper queues the reflected component, checks count unchanged before draining, then checks one added component with type, owner 11, valid GUID, selected owner and queued event.
    TEST_CASE("CRI011 WorldTreePanel: transform menu adds component to selected owner") {
        add_tree_component("Transform");
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (helper or smoke boundary): Shared helper queues the reflected component, checks count unchanged before draining, then checks one added component with type, owner 11, valid GUID, selected owner and queued event.
    TEST_CASE("CRI011 WorldTreePanel: collider menu adds actual reflected BoxCollider") {
        add_tree_component("BoxCollider");
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (helper or smoke boundary): Shared helper queues the reflected component, checks count unchanged before draining, then checks one added component with type, owner 11, valid GUID, selected owner and queued event.
    TEST_CASE("CRI011 WorldTreePanel: sprite menu adds actual reflected Sprite2D") {
        add_tree_component("Sprite2D");
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (helper or smoke boundary): Shared helper queues the reflected component, checks count unchanged before draining, then checks one added component with type, owner 11, valid GUID, selected owner and queued event.
    TEST_CASE("CRI011 WorldTreePanel: camera menu adds actual reflected Camera") {
        add_tree_component("Camera");
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK): f.root()->elements.size()==1.
    TEST_CASE("CRI011 WorldTreePanel: unknown component type does not change selection or model") {
        TreeFixture f; f.c.ctx.selected_entity_id=id(99); f.panel.queue_add_element_for_testing(id(11),"CRI011Unknown"); run_tree_commands(f); CHECK(f.root()->elements.size()==1); CHECK(f.c.ctx.selected_entity_id==id(99)); CHECK(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): f.c.ctx.editor_realm_manager->get_realm_size()==0.
    TEST_CASE("CRI011 WorldTreePanel: removed owner invalidates deferred command safely") {
        TreeFixture f; f.panel.queue_add_element_for_testing(id(11),"Sprite2D"); f.c.ctx.editor_realm_manager->purge_entity(id(11)); run_tree_commands(f); CHECK(f.c.ctx.editor_realm_manager->get_realm_size()==0);
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): f.root()->has_element_of_type("Camera").
    TEST_CASE("CRI011 WorldTreePanel: queued component commands retain original owners") {
        TreeFixture f; SimpleGuid::update_next_id(100000); f.c.ctx.editor_realm_manager->add_entity(entity(21,"Other")); f.panel.queue_add_element_for_testing(id(11),"Camera"); f.panel.queue_add_element_for_testing(id(21),"Sprite2D"); run_tree_commands(f); CHECK(f.root()->has_element_of_type("Camera")); CHECK(f.c.ctx.editor_realm_manager->get_archetype(id(21))->has_element_of_type("Sprite2D"));
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): r[1].id!=r[2].id.
    TEST_CASE("CRI011 WorldTreePanel: two queued root commands create distinct identities") {
        TreeFixture f; SimpleGuid::update_next_id(100000); f.panel.queue_add_root_for_testing(); f.panel.queue_add_root_for_testing(); run_tree_commands(f); const auto& r=f.c.ctx.editor_realm_manager->get_realm(); REQUIRE(r.size()==3); CHECK(r[1].id!=r[2].id); CHECK(f.c.ctx.selected_entity_id==r[2].id);
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_NOTHROW): p.queue_add_root_for_testing().
    TEST_CASE("CRI011 WorldTreePanel: uninitialized command handlers leave queue untouched") {
        TreeProbe p; CHECK_NOTHROW(p.queue_add_root_for_testing()); CHECK_NOTHROW(p.queue_add_element_for_testing(id(11),"Camera"));
    }
}


TEST_SUITE("EditorCRI013_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->name=="Renamed".
    TEST_CASE("CRI013 WorldTreePanel: entity rename updates model and dirty state") {
        TreeFixture f;f.panel.rename_entity_for_testing(id(11),"Renamed");CHECK(f.root()->name=="Renamed");CHECK(f.root()->state==ArchetypeState::Modified);CHECK(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI013 WorldTreePanel: entity rename restoration clears dirty state") {
        TreeFixture f;f.panel.rename_entity_for_testing(id(11),"Changed");f.panel.rename_entity_for_testing(id(11),"Root");CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());CHECK(f.root()->state==ArchetypeState::UnModified);
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->state==ArchetypeState::New.
    TEST_CASE("CRI013 WorldTreePanel: new entity keeps unsaved indicator when renamed") {
        TreeFixture f;f.root()->state=ArchetypeState::New;f.panel.rename_entity_for_testing(id(11),"New name");CHECK(f.root()->state==ArchetypeState::New);CHECK(f.root()->name=="New name");
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): e->get_name()=="Preview name".
    TEST_CASE("CRI013 WorldTreePanel: entity rename updates existing preview instance") {
        TreeFixture f;f.c.ctx.preview_realm=std::make_unique<Realm>("Preview");auto* e=f.c.ctx.preview_realm->create_entity(id(11),"Root");f.panel.rename_entity_for_testing(id(11),"Preview name");CHECK(e->get_name()=="Preview name");
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.c.events.is_queue_empty().
    TEST_CASE("CRI013 WorldTreePanel: component rename updates YAML and dispatches change") {
        TreeFixture f;f.panel.rename_element_for_testing(id(11),id(12),"Renamed");CHECK(f.root()->elements[0].name=="Renamed");CHECK(f.root()->elements[0].data["name"].as<std::string>()=="Renamed");CHECK_FALSE(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI013 WorldTreePanel: component rename restoration clears owner and component state") {
        TreeFixture f;f.panel.rename_element_for_testing(id(11),id(12),"Changed");f.panel.rename_element_for_testing(id(11),id(12),"Original");CHECK(f.root()->elements[0].state==ArchetypeState::UnModified);CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.root()->elements[0].state==ArchetypeState::New.
    TEST_CASE("CRI013 WorldTreePanel: new component keeps unsaved indicator during rename") {
        TreeFixture f;f.root()->elements[0].state=ArchetypeState::New;f.panel.rename_element_for_testing(id(11),id(12),"New component");CHECK(f.root()->elements[0].state==ArchetypeState::New);CHECK(f.root()->state==ArchetypeState::Modified);
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI013 WorldTreePanel: identical names do not enqueue property changes") {
        TreeFixture f;f.panel.rename_entity_for_testing(id(11),"Root");f.panel.rename_element_for_testing(id(11),id(12),"Original");CHECK(f.c.events.is_queue_empty());CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): f.root()->name=="Root".
    TEST_CASE("CRI013 WorldTreePanel: missing owner and component cannot mutate existing record") {
        TreeFixture f;f.panel.rename_entity_for_testing(id(99),"Absent");f.panel.rename_element_for_testing(id(11),id(99),"Absent");f.panel.rename_element_for_testing(id(99),id(12),"Absent");CHECK(f.root()->name=="Root");CHECK(f.root()->elements[0].name=="Original");CHECK(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_NOTHROW): p.rename_entity_for_testing(id(11),"Absent").
    TEST_CASE("CRI013 WorldTreePanel: rename before initialization is safe") {
        TreeProbe p;CHECK_NOTHROW(p.rename_entity_for_testing(id(11),"Absent"));CHECK_NOTHROW(p.rename_element_for_testing(id(11),id(12),"Absent"));
    }
}

namespace {
using namespace EditorCri;
struct TreeActionFixture {
    TreeFixture f;
    TreeActionFixture(){
        f.c.ctx.editor_realm_manager->load_realm_from_file(f.file.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 21}}}, {name: Child, id: 12, parent: 11, elements: {Transform: {id: 22}}}, {name: Grandchild, id: 13, parent: 12, elements: {Transform: {id: 23}}}, {name: Other, id: 14, elements: {Transform: {id: 24}}}]"));
        SimpleGuid::update_next_id(200000);
    }
    EditorRealmManager& manager(){return *f.c.ctx.editor_realm_manager;}
    void act(uint64_t n,TreeEntityAction a){auto count=manager().get_realm_size();f.panel.queue_entity_action_for_testing(id(n),a);REQUIRE(f.c.ctx.deferred_commands.size()==1);CHECK(manager().get_realm_size()==count);run_tree_commands(f);}
    EntityArchetype* get(uint64_t n){return manager().get_archetype(id(n));}
};
}
TEST_SUITE("EditorCRI014_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): x.manager().get_realm().back().parent_id==id(11).
    TEST_CASE("CRI014 WorldTreePanel: add child command creates a child of original owner") {
        TreeActionFixture x;x.act(11,TreeEntityAction::AddChild);REQUIRE(x.manager().get_realm_size()==5);CHECK(x.manager().get_realm().back().parent_id==id(11));CHECK(x.get(11)->child_ids.size()==2);
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): x.get(12)->parent_id.is_valid().
    TEST_CASE("CRI014 WorldTreePanel: release command detaches only requested child") {
        TreeActionFixture x;x.act(12,TreeEntityAction::Release);CHECK_FALSE(x.get(12)->parent_id.is_valid());CHECK(x.get(13)->parent_id==id(12));
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): x.manager().get_realm().back().parent_id.is_valid().
    TEST_CASE("CRI014 WorldTreePanel: duplicate command creates independent root") {
        TreeActionFixture x;x.act(11,TreeEntityAction::Duplicate);REQUIRE(x.manager().get_realm_size()==5);CHECK(x.manager().get_realm().back().id!=id(11));CHECK_FALSE(x.manager().get_realm().back().parent_id.is_valid());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): x.manager().get_realm().back().parent_id==id(11).
    TEST_CASE("CRI014 WorldTreePanel: duplicate sibling preserves source parent") {
        TreeActionFixture x;x.act(12,TreeEntityAction::DuplicateSibling);REQUIRE(x.manager().get_realm_size()==5);CHECK(x.manager().get_realm().back().parent_id==id(11));
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): x.manager().get_realm_size()==7.
    TEST_CASE("CRI014 WorldTreePanel: duplicate family copies the descendant chain") {
        TreeActionFixture x;x.act(11,TreeEntityAction::DuplicateFamily);CHECK(x.manager().get_realm_size()==7);CHECK(x.get(13)->parent_id==id(12));
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): x.manager().get_realm_size()==6.
    TEST_CASE("CRI014 WorldTreePanel: duplicate family as sibling retains original parent") {
        TreeActionFixture x;x.act(12,TreeEntityAction::DuplicateFamilySibling);CHECK(x.manager().get_realm_size()==6);CHECK(x.get(11)->child_ids.size()==2);
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): x.get(13)->parent_id.is_valid().
    TEST_CASE("CRI014 WorldTreePanel: purge single entity retains and releases its child") {
        TreeActionFixture x;x.act(12,TreeEntityAction::Purge);CHECK(x.get(12)==nullptr);REQUIRE(x.get(13));CHECK_FALSE(x.get(13)->parent_id.is_valid());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): x.get(12)==nullptr.
    TEST_CASE("CRI014 WorldTreePanel: purge descendants retains requested owner") {
        TreeActionFixture x;x.act(11,TreeEntityAction::PurgeDescendants);REQUIRE(x.get(11));CHECK(x.get(11)->child_ids.empty());CHECK(x.get(12)==nullptr);CHECK(x.get(13)==nullptr);CHECK(x.get(14)!=nullptr);
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): x.f.c.ctx.selected_entity_id.is_valid().
    TEST_CASE("CRI014 WorldTreePanel: purge family clears selected descendant and preserves other roots") {
        TreeActionFixture x;x.f.c.ctx.selected_entity_id=id(13);x.f.c.ctx.selected_element_id=id(23);x.act(12,TreeEntityAction::PurgeFamily);CHECK(x.get(12)==nullptr);CHECK(x.get(13)==nullptr);CHECK(x.get(11)!=nullptr);CHECK_FALSE(x.f.c.ctx.selected_entity_id.is_valid());CHECK_FALSE(x.f.c.ctx.selected_element_id.is_valid());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): x.f.c.ctx.selected_entity_id.is_valid().
    TEST_CASE("CRI014 WorldTreePanel: purge bloodline removes selected family but not independent root") {
        TreeActionFixture x;x.f.c.ctx.selected_entity_id=id(11);x.act(13,TreeEntityAction::PurgeBloodline);CHECK(x.manager().get_realm_size()==1);CHECK(x.get(14)!=nullptr);CHECK_FALSE(x.f.c.ctx.selected_entity_id.is_valid());
    }
}

namespace {
using namespace EditorCri;
void drain_tree_context(EditorContext& c) {
    auto pending = std::move(c.deferred_commands);
    c.deferred_commands.clear();
    for (auto& command : pending) command();
}
struct TreePopupFixture {
    GuiFrame gui;
    TreeFixture tree;
    ImGuiWindow* child = nullptr;
    void frame(ImGuiID popup = 0) {
        gui.draw([&] {
            if (popup) ImGui::OpenPopupEx(popup, ImGuiPopupFlags_None);
            tree.panel.content();
        });
    }
    void prepare(bool expanded = false) {
        if (expanded) open_root(gui, tree);
        else { frame(); frame(); }
        for (auto* w : gui.current->Windows)
            if (std::string(w->Name).find("WorldTreeContent") != std::string::npos) child = w;
        REQUIRE(child);
    }
    ImGuiID entity_popup(bool expanded) {
        ImGuiID seed = child->GetID("11");
        if (expanded) {
            void* ptr = reinterpret_cast<void*>(static_cast<uintptr_t>(11));
            seed = ImHashData(&ptr, sizeof(ptr), seed);
        }
        return ImHashStr("EntityContextMenu", 0, seed);
    }
    ImGuiID element_popup(uint64_t component) {
        void* ptr = reinterpret_cast<void*>(static_cast<uintptr_t>(11));
        const ImGuiID root = ImHashData(&ptr, sizeof(ptr), child->GetID("11"));
        const ImGuiID seed = ImHashStr(std::to_string(component).c_str(), 0, root);
        return ImHashStr("ElementContextMenu", 0, seed);
    }
    void open(ImGuiID popup) {
        frame(popup);
        frame();
        REQUIRE(gui.current->OpenPopupStack.Size == 1);
        CHECK(gui.current->OpenPopupStack[0].PopupId == popup);
        auto* window = gui.current->OpenPopupStack[0].Window;
        REQUIRE(window);
        CHECK((window->Flags & ImGuiWindowFlags_Popup) != 0);
        CHECK(window->DC.CursorMaxPos.y > window->DC.CursorStartPos.y);
    }
};
}
TEST_SUITE("EditorCRI016_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): c.ctx.editor_realm_manager->realm_is_empty().
    TEST_CASE("CRI016 WorldTreePanel: destroyed panel cancels pending root creation") {
        PanelContext c;
        {
            TreeProbe panel;
            panel.initialize(&c.ctx);
            panel.queue_add_root_for_testing();
            REQUIRE(c.ctx.deferred_commands.size() == 1);
        }
        drain_tree_context(c.ctx);
        CHECK(c.ctx.editor_realm_manager->realm_is_empty());
        CHECK(c.events.is_queue_empty());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): c.events.is_queue_empty().
    TEST_CASE("CRI016 WorldTreePanel: destroyed panel cancels pending component creation") {
        PanelContext c;
        TempRealm file;
        c.ctx.editor_realm_manager->load_realm_from_file(file.write("Entities: [{name: Root, id: 11}]"));
        {
            TreeProbe panel;
            panel.initialize(&c.ctx);
            panel.queue_add_element_for_testing(id(11), "Camera");
            REQUIRE(c.ctx.deferred_commands.size() == 1);
        }
        drain_tree_context(c.ctx);
        REQUIRE(c.ctx.editor_realm_manager->get_archetype(id(11)));
        CHECK(c.ctx.editor_realm_manager->get_archetype(id(11))->elements.empty());
        CHECK(c.events.is_queue_empty());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI016 WorldTreePanel: destroyed panel cancels pending family purge") {
        PanelContext c;
        TempRealm file;
        c.ctx.editor_realm_manager->load_realm_from_file(file.write("Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}]"));
        {
            TreeProbe panel;
            panel.initialize(&c.ctx);
            panel.queue_entity_action_for_testing(id(11), TreeEntityAction::PurgeFamily);
            REQUIRE(c.ctx.deferred_commands.size() == 1);
        }
        drain_tree_context(c.ctx);
        CHECK(c.ctx.editor_realm_manager->get_realm_size() == 2);
        CHECK_FALSE(c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK): old_context.ctx.editor_realm_manager->realm_is_empty().
    TEST_CASE("CRI016 WorldTreePanel: reinitialization invalidates commands from previous context") {
        PanelContext old_context, new_context;
        TreeProbe panel;
        panel.initialize(&old_context.ctx);
        panel.queue_add_root_for_testing();
        REQUIRE(old_context.ctx.deferred_commands.size() == 1);
        panel.initialize(&new_context.ctx);
        drain_tree_context(old_context.ctx);
        CHECK(old_context.ctx.editor_realm_manager->realm_is_empty());
        CHECK(new_context.ctx.editor_realm_manager->realm_is_empty());
        CHECK(old_context.events.is_queue_empty());
        CHECK(new_context.events.is_queue_empty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI016 WorldTreePanel: missing event manager at execution prevents partial mutation") {
        TreeFixture f;
        f.panel.queue_add_root_for_testing();
        f.panel.queue_add_element_for_testing(id(11), "Camera");
        REQUIRE(f.c.ctx.deferred_commands.size() == 2);
        f.c.ctx.event_manager = nullptr;
        run_tree_commands(f);
        f.c.ctx.event_manager = &f.c.events;
        CHECK(f.c.ctx.editor_realm_manager->get_realm_size() == 1);
        REQUIRE(f.root());
        CHECK(f.root()->elements.size() == 1);
        CHECK(f.c.events.is_queue_empty());
        CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI016 WorldTreePanel: missing realm manager at execution cancels all commands") {
        TreeFixture f;
        f.panel.queue_add_root_for_testing();
        f.panel.queue_add_element_for_testing(id(11), "Camera");
        f.panel.queue_entity_action_for_testing(id(11), TreeEntityAction::Purge);
        REQUIRE(f.c.ctx.deferred_commands.size() == 3);
        auto manager = std::move(f.c.ctx.editor_realm_manager);
        run_tree_commands(f);
        f.c.ctx.editor_realm_manager = std::move(manager);
        CHECK(f.c.ctx.editor_realm_manager->get_realm_size() == 1);
        CHECK(f.root()->elements.size() == 1);
        CHECK_FALSE(f.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.tree.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI016 WorldTreePanel: real empty space popup does not add entity until chosen") {
        TreePopupFixture f;
        f.prepare();
        f.open(f.child->GetID("WorldTreeContextMenu"));
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK(f.tree.c.ctx.editor_realm_manager->get_realm_size() == 1);
        CHECK_FALSE(f.tree.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.tree.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI016 WorldTreePanel: real collapsed entity popup preserves authored selection") {
        TreePopupFixture f;
        f.tree.c.ctx.selected_entity_id = id(11);
        f.prepare();
        f.open(f.entity_popup(false));
        CHECK(f.tree.c.ctx.selected_entity_id == id(11));
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK_FALSE(f.tree.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.tree.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI016 WorldTreePanel: real expanded camera entity popup preserves camera component") {
        TreePopupFixture f;
        auto camera = element("Camera", 21);
        f.tree.root()->elements.push_back(camera);
        f.tree.c.ctx.editor_realm_manager->take_snapshot();
        f.prepare(true);
        f.open(f.entity_popup(true));
        CHECK(f.tree.root()->has_element_of_type("Camera"));
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK_FALSE(f.tree.c.ctx.editor_realm_manager->is_dirty());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): f.tree.c.ctx.editor_realm_manager->is_dirty().
    TEST_CASE("CRI016 WorldTreePanel: real camera component popup does not activate or purge without choice") {
        TreePopupFixture f;
        auto camera = element("Camera", 21);
        camera.allows_duplication = true;
        f.tree.root()->elements.push_back(camera);
        f.tree.c.ctx.editor_realm_manager->take_snapshot();
        f.prepare(true);
        f.open(f.element_popup(21));
        REQUIRE(f.tree.root()->get_element_by_id(id(21)));
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK(f.tree.c.events.is_queue_empty());
        CHECK_FALSE(f.tree.c.ctx.editor_realm_manager->is_dirty());
    }
}

#include "../fixtures/EditorEventFixtures.h"
#include <Editor/events/OnMainCameraChangedEvent.h>
namespace {
using namespace EditorCri;
// This uses the actual ImGui navigation activation path, not a simulated
// MenuItem result. In the vendored ImGui MenuItemEx, PushID(label) wraps
// Selectable(""), so the selectable ID is the hash of the label's ID.
struct TreeMenuActionFixture : TreePopupFixture {
    void activate(const char* label) {
        REQUIRE(gui.current->OpenPopupStack.Size > 0);
        auto* popup = gui.current->OpenPopupStack.back().Window;
        REQUIRE(popup);
        const ImGuiID item = ImHashStr("", 0, popup->GetID(label));
        ImGui::ActivateItemByID(item);
        frame();
    }
    void submenu(const char* label) {
        const int old_depth = gui.current->OpenPopupStack.Size;
        activate(label);
        frame();
        frame();
        REQUIRE(gui.current->OpenPopupStack.Size == old_depth + 1);
        REQUIRE(gui.current->OpenPopupStack.back().Window);
        CHECK((gui.current->OpenPopupStack.back().Window->Flags & ImGuiWindowFlags_ChildMenu) != 0);
    }
    void queue(const char* label) {
        REQUIRE(tree.c.ctx.deferred_commands.empty());
        activate(label);
        REQUIRE(tree.c.ctx.deferred_commands.size() == 1);
    }
    void run() { run_tree_commands(tree); }
    auto& manager() { return *tree.c.ctx.editor_realm_manager; }
    void family() {
        manager().load_realm_from_file(tree.file.write(
            "Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}, {name: Grandchild, id: 13, parent: 12}, {name: Other, id: 14}]"));
        SimpleGuid::update_next_id(300000);
    }
    void camera() {
        auto c = element("Camera", 21);
        c.owner_id = id(11);
        c.allows_duplication = true;
        tree.root()->elements.push_back(c);
        manager().take_snapshot();
        SimpleGuid::update_next_id(300000);
    }
    void entity_menu() { prepare(); open(entity_popup(false)); }
    void camera_menu() { camera(); prepare(true); open(element_popup(21)); }
};
}
TEST_SUITE("EditorCRI017_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.manager().get_archetype(selected)->parent_id.is_valid().
    TEST_CASE("CRI017 WorldTreePanel: actual root popup action creates root only after deferred processing") {
        TreeMenuActionFixture f;
        SimpleGuid::update_next_id(300000);
        f.prepare();
        f.open(f.child->GetID("WorldTreeContextMenu"));
        f.queue("Add Entity##AddRootEntity");
        CHECK(f.manager().get_realm_size() == 1);
        f.run();
        REQUIRE(f.manager().get_realm_size() == 2);
        auto selected = f.tree.c.ctx.selected_entity_id;
        REQUIRE(f.manager().get_archetype(selected));
        CHECK(selected != id(11));
        CHECK_FALSE(f.manager().get_archetype(selected)->parent_id.is_valid());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI017 WorldTreePanel: disabled refresh menu cannot queue model work") {
        TreeMenuActionFixture f;
        f.prepare();
        f.open(f.child->GetID("WorldTreeContextMenu"));
        f.activate("Refresh View##RefreshWorldTree");
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK_FALSE(f.manager().is_dirty());
        CHECK(f.manager().get_realm_size() == 1);
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): f.manager().get_realm_size() == 4.
    TEST_CASE("CRI017 WorldTreePanel: actual entity menu adds child to original root") {
        TreeMenuActionFixture f;
        f.family();
        f.entity_menu();
        f.queue("Add Child Entity##AddChildEntity");
        CHECK(f.manager().get_realm_size() == 4);
        f.run();
        REQUIRE(f.manager().get_realm_size() == 5);
        CHECK(f.manager().get_realm().back().parent_id == id(11));
        REQUIRE(f.tree.root());
        CHECK(f.tree.root()->child_ids.size() == 2);
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): copy.parent_id.is_valid().
    TEST_CASE("CRI017 WorldTreePanel: actual duplicate menu creates detached copy") {
        TreeMenuActionFixture f;
        f.family();
        f.entity_menu();
        f.queue("Duplicate##DuplicateEntity");
        CHECK(f.manager().get_realm_size() == 4);
        f.run();
        REQUIRE(f.manager().get_realm_size() == 5);
        const auto& copy = f.manager().get_realm().back();
        CHECK(copy.id != id(11));
        CHECK_FALSE(copy.parent_id.is_valid());
        CHECK(copy.child_ids.empty());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): f.manager().get_realm_size() == 4.
    TEST_CASE("CRI017 WorldTreePanel: actual family duplicate menu retains original descendants") {
        TreeMenuActionFixture f;
        f.family();
        f.entity_menu();
        f.queue("Duplicate With Children##DuplicateEntityWithChildren");
        CHECK(f.manager().get_realm_size() == 4);
        f.run();
        REQUIRE(f.manager().get_realm_size() == 7);
        CHECK(f.manager().get_archetype(id(12))->parent_id == id(11));
        CHECK(f.manager().get_archetype(id(13))->parent_id == id(12));
        CHECK(f.manager().get_realm()[5].parent_id == f.manager().get_realm()[4].id);
        CHECK(f.manager().get_realm()[6].parent_id == f.manager().get_realm()[5].id);
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): f.manager().get_realm_size() == 4.
    TEST_CASE("CRI017 WorldTreePanel: actual descendants purge menu preserves owner and independent root") {
        TreeMenuActionFixture f;
        f.family();
        f.entity_menu();
        f.queue("Purge Entity Descendants##PurgeEntityDescendants");
        CHECK(f.manager().get_realm_size() == 4);
        f.run();
        CHECK(f.manager().get_realm_size() == 2);
        REQUIRE(f.tree.root());
        CHECK(f.tree.root()->child_ids.empty());
        CHECK(f.manager().get_archetype(id(12)) == nullptr);
        CHECK(f.manager().get_archetype(id(13)) == nullptr);
        CHECK(f.manager().get_archetype(id(14)) != nullptr);
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): f.tree.c.ctx.selected_entity_id.is_valid().
    TEST_CASE("CRI017 WorldTreePanel: actual family purge menu clears selection of removed descendant") {
        TreeMenuActionFixture f;
        f.family();
        f.tree.c.ctx.selected_entity_id = id(13);
        f.entity_menu();
        f.queue("Purge Entity And Family##PurgeEntityAndFamily");
        CHECK(f.manager().get_realm_size() == 4);
        f.run();
        CHECK(f.manager().get_realm_size() == 1);
        CHECK(f.manager().get_archetype(id(14)) != nullptr);
        CHECK_FALSE(f.tree.c.ctx.selected_entity_id.is_valid());
    }

    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI017 WorldTreePanel: actual entity camera menu dispatches selected owner") {
        TreeMenuActionFixture f;
        EditorEventCapture<OnMainCameraChangedEvent> capture;
        f.tree.c.events.subscribe(EventCategory::Editor, &capture);
        f.camera();
        f.entity_menu();
        f.queue("Set As Realm Camera##SetAsRealmCamera");
        CHECK(f.tree.c.events.is_queue_empty());
        f.run();
        f.tree.c.events.process_queue();
        REQUIRE(capture.count() == 1);
        CHECK(capture.at(0).entity_id == id(11));
        CHECK_FALSE(f.manager().is_dirty());
    }

    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI017 WorldTreePanel: actual component camera menu publishes owning entity identity") {
        TreeMenuActionFixture f;
        EditorEventCapture<OnMainCameraChangedEvent> capture;
        f.tree.c.events.subscribe(EventCategory::Editor, &capture);
        f.camera_menu();
        f.queue("Set As Realm Camera##SetAsRealmCamera");
        CHECK(f.tree.c.events.is_queue_empty());
        f.run();
        f.tree.c.events.process_queue();
        REQUIRE(capture.count() == 1);
        CHECK(capture.at(0).entity_id == id(11));
        CHECK_FALSE(f.manager().is_dirty());
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): copy.type_name == "Camera".
    TEST_CASE("CRI017 WorldTreePanel: actual component duplicate menu creates a fresh component ID") {
        TreeMenuActionFixture f;
        f.camera_menu();
        f.queue("Duplicate##DuplicateElement");
        REQUIRE(f.tree.root()->elements.size() == 2);
        f.run();
        REQUIRE(f.tree.root()->elements.size() == 3);
        const auto& copy = f.tree.root()->elements.back();
        CHECK(copy.type_name == "Camera");
        CHECK(copy.owner_id == id(11));
        CHECK(copy.id != id(21));
    }

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): f.tree.root()->elements[0].id == id(12).
    TEST_CASE("CRI017 WorldTreePanel: actual component purge menu removes only selected component") {
        TreeMenuActionFixture f;
        f.camera_menu();
        f.queue("Purge##PurgeElement");
        REQUIRE(f.tree.root()->elements.size() == 2);
        f.run();
        REQUIRE(f.tree.root()->elements.size() == 1);
        CHECK(f.tree.root()->elements[0].id == id(12));
        CHECK(f.tree.root()->get_element_by_id(id(21)) == nullptr);
        CHECK(f.manager().is_dirty());
    }

    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI017 WorldTreePanel: actual rename menu enters edit mode without changing stored name") {
        TreeMenuActionFixture f;
        f.entity_menu();
        f.activate("Rename##RenameEntity");
        CHECK(f.tree.c.ctx.is_editing_property);
        CHECK(f.tree.root()->name == "Root");
        CHECK_FALSE(f.manager().is_dirty());
        CHECK(f.tree.c.ctx.deferred_commands.empty());
    }
}

namespace {
using namespace EditorCri;
void add_through_actual_tree_menu(const char* type, const char* entry, const char* nested = nullptr) {
    TreeMenuActionFixture f;
    SimpleGuid::update_next_id(300000);
    f.entity_menu();
    f.submenu("Add Element##AddElementMenu");
    if (nested) f.submenu(nested);
    REQUIRE(f.tree.root()->elements.size() == 1);
    f.queue(entry);
    CHECK(f.tree.root()->elements.size() == 1);
    f.run();
    REQUIRE(f.tree.root()->elements.size() == 2);
    const auto& component = f.tree.root()->elements.back();
    CHECK(component.type_name == type);
    CHECK(component.owner_id == id(11));
    CHECK(component.id.is_valid());
    CHECK(component.id != id(12));
    CHECK(f.tree.c.ctx.selected_entity_id == id(11));
    CHECK(f.manager().is_dirty());
}
}
TEST_SUITE("EditorCRI017_WorldTreeComponentMenus") {
    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (helper or smoke boundary): Actual menu helper selects the Add Element entry, checks deferred count, drains, and asserts type, owner, fresh GUID, selected owner and dirty snapshot.
    TEST_CASE("CRI017 WorldTreePanel: actual Add Element submenu creates reflected transform") {
        add_through_actual_tree_menu("Transform", "Transform##AddTransform");
    }
    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (helper or smoke boundary): Actual menu helper selects the Add Element entry, checks deferred count, drains, and asserts type, owner, fresh GUID, selected owner and dirty snapshot.
    TEST_CASE("CRI017 WorldTreePanel: actual nested Collider submenu creates reflected box collider") {
        add_through_actual_tree_menu("BoxCollider", "Box Collider##AddBoxCollider", "Collider##AddColliderMenu");
    }
    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (helper or smoke boundary): Actual menu helper selects the Add Element entry, checks deferred count, drains, and asserts type, owner, fresh GUID, selected owner and dirty snapshot.
    TEST_CASE("CRI017 WorldTreePanel: actual Add Element submenu creates reflected sprite") {
        add_through_actual_tree_menu("Sprite2D", "Sprite2D##AddSprite2D");
    }
    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (helper or smoke boundary): Actual menu helper selects the Add Element entry, checks deferred count, drains, and asserts type, owner, fresh GUID, selected owner and dirty snapshot.
    TEST_CASE("CRI017 WorldTreePanel: actual Add Element submenu creates reflected camera") {
        add_through_actual_tree_menu("Camera", "Camera##AddCamera");
    }
}

namespace {
using namespace EditorCri;
struct TreeInteractionFixture : TreeMenuActionFixture {
    ImGuiID node_id(uint64_t n, ImGuiID seed) {
        void* ptr = reinterpret_cast<void*>(static_cast<uintptr_t>(n));
        return ImHashData(&ptr, sizeof(ptr), seed);
    }
    ImGuiID root_seed() { return child->GetID("11"); }
    ImGuiID root_node() { return node_id(11, root_seed()); }
    ImGuiID component_seed() {
        return ImHashStr("12", 0, root_node());
    }
    void child_menu() {
        family();
        prepare(true);
        open(ImHashStr("EntityContextMenu", 0, ImHashStr("12", 0, root_node())));
    }
    void begin_rename(bool component) {
        prepare(component);
        open(component ? element_popup(12) : entity_popup(false));
        activate(component ? "Rename##RenameElement" : "Rename##RenameEntity");
        frame();
        frame();
        REQUIRE(gui.current->ActiveId == ImHashStr("##RenameBox", 0,
            component ? component_seed() : root_seed()));
    }
    void key(ImGuiKey key, bool down) {
        ImGui::GetIO().AddKeyEvent(key, down);
        frame();
    }
    void replace_text(const char* value) {
        auto& io = ImGui::GetIO();
        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        key(ImGuiKey_A, true);
        key(ImGuiKey_A, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        frame();
        io.AddInputCharactersUTF8(value);
        frame();
    }
    void hover_row(bool component) {
        auto pos = child->DC.CursorStartPos;
        const auto& style = ImGui::GetStyle();
        // Use the child window's measured font height; outside Begin/End
        // the global current font size need not match that child.
        const float font_size = child->FontRefSize;
        REQUIRE(font_size > 0.f);
        const float root_height = font_size + 2.0f * style.FramePadding.y;
        pos.x += 100.f;
        pos.y += 4.f + style.ItemSpacing.y + root_height * .5f;
        if (component) pos.y += root_height * .5f + style.ItemSpacing.y + font_size * .5f;
        ImGui::GetIO().AddMousePosEvent(pos.x, pos.y);
        frame();
        REQUIRE(gui.current->HoveredId == (component ? node_id(12, component_seed()) : root_node()));
    }
    void mouse(int button, bool down) {
        ImGui::GetIO().AddMouseButtonEvent(button, down);
        frame();
    }
};
}
TEST_SUITE("EditorCRI018_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Construction and initialization establish panel identity/visibility and borrowed context. Realm activation resets transient interaction; model ownership remains with the editor realm manager.
    // Observable (CHECK_FALSE): f.manager().get_archetype(id(12))->parent_id.is_valid().
    TEST_CASE("CRI018 WorldTreePanel: actual child release menu detaches subtree") {
        TreeInteractionFixture f;
        f.child_menu(); f.queue("Release From Parent##ReleaseFromParent");
        CHECK(f.manager().get_archetype(id(12))->parent_id == id(11));
        f.run();
        CHECK_FALSE(f.manager().get_archetype(id(12))->parent_id.is_valid());
        CHECK(f.manager().get_archetype(id(13))->parent_id == id(12));
        CHECK(f.tree.root()->child_ids.empty());
        CHECK(f.manager().get_hierarchy().size() == 3);
    }
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): copy.parent_id == id(11).
    TEST_CASE("CRI018 WorldTreePanel: actual sibling duplicate menu preserves external parent") {
        TreeInteractionFixture f;
        f.child_menu(); f.queue("Duplicate As Sibling##DuplicateEntityAsSibling"); f.run();
        REQUIRE(f.manager().get_realm_size() == 5);
        const auto& copy = f.manager().get_realm().back();
        CHECK(copy.parent_id == id(11)); CHECK(copy.id != id(12));
        CHECK(copy.child_ids.empty()); CHECK(f.tree.root()->child_ids.size() == 2);
    }
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): copy.parent_id == id(11).
    TEST_CASE("CRI018 WorldTreePanel: actual sibling family duplicate retains both branches") {
        TreeInteractionFixture f;
        f.child_menu(); f.queue("Duplicate Family As Sibling##DuplicateFamilyAsSibling"); f.run();
        REQUIRE(f.manager().get_realm_size() == 6);
        const auto& copy = f.manager().get_realm()[4];
        CHECK(copy.parent_id == id(11)); REQUIRE(copy.child_ids.size() == 1);
        REQUIRE(f.manager().get_archetype(copy.child_ids[0]));
        CHECK(f.manager().get_archetype(copy.child_ids[0])->parent_id == copy.id);
        CHECK(f.manager().get_archetype(id(13))->parent_id == id(12));
    }
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): f.manager().get_archetype(id(13))->parent_id.is_valid().
    TEST_CASE("CRI018 WorldTreePanel: actual single purge menu orphans rather than deletes descendants") {
        TreeInteractionFixture f;
        f.child_menu(); f.queue("Purge##PurgeEntity"); f.run();
        CHECK(f.manager().get_realm_size() == 3);
        CHECK(f.manager().get_archetype(id(12)) == nullptr);
        REQUIRE(f.manager().get_archetype(id(13)));
        CHECK_FALSE(f.manager().get_archetype(id(13))->parent_id.is_valid());
        CHECK(f.tree.root()->child_ids.empty());
    }
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): f.manager().get_realm()[0].id == id(14).
    TEST_CASE("CRI018 WorldTreePanel: actual bloodline purge preserves independent root") {
        TreeInteractionFixture f;
        f.child_menu(); f.queue("Purge Entity Bloodline##PurgeEntityBloodline"); f.run();
        REQUIRE(f.manager().get_realm_size() == 1);
        CHECK(f.manager().get_realm()[0].id == id(14));
    }
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): f.tree.root()->name == "Root".
    TEST_CASE("CRI018 WorldTreePanel: real entity rename confirms typed text on Enter") {
        TreeInteractionFixture f;
        f.begin_rename(false); f.replace_text("Renamed Root");
        CHECK(f.tree.root()->name == "Root");
        f.key(ImGuiKey_Enter, true); f.key(ImGuiKey_Enter, false);
        CHECK(f.tree.root()->name == "Renamed Root");
        CHECK(f.tree.root()->state == ArchetypeState::Modified); CHECK(f.manager().is_dirty());
    }
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI018 WorldTreePanel: real entity rename Escape cancels typed text") {
        TreeInteractionFixture f;
        f.begin_rename(false); f.replace_text("Cancelled");
        f.key(ImGuiKey_Escape, true); f.key(ImGuiKey_Escape, false);
        CHECK(f.tree.root()->name == "Root"); CHECK_FALSE(f.manager().is_dirty());
    }
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.tree.c.events.is_queue_empty().
    TEST_CASE("CRI018 WorldTreePanel: real component rename confirms typed text and mirrored YAML") {
        TreeInteractionFixture f;
        f.begin_rename(true); f.replace_text("New Transform");
        CHECK(f.tree.root()->elements[0].name == "Original");
        f.key(ImGuiKey_Enter, true); f.key(ImGuiKey_Enter, false);
        CHECK(f.tree.root()->elements[0].name == "New Transform");
        CHECK(f.tree.root()->elements[0].data["name"].as<std::string>() == "New Transform");
        CHECK(f.manager().is_dirty()); CHECK_FALSE(f.tree.c.events.is_queue_empty());
    }
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI018 WorldTreePanel: real component rename Escape preserves YAML and clean snapshot") {
        TreeInteractionFixture f;
        f.begin_rename(true); f.replace_text("Cancelled");
        f.key(ImGuiKey_Escape, true); f.key(ImGuiKey_Escape, false);
        CHECK(f.tree.root()->elements[0].name == "Original");
        CHECK(f.tree.root()->elements[0].data["name"].as<std::string>() == "Original");
        CHECK_FALSE(f.manager().is_dirty());
    }
    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.tree.c.ctx.selected_element_id.is_valid().
    TEST_CASE("CRI018 WorldTreePanel: actual entity click clears prior component selection") {
        TreeInteractionFixture f;
        EditorEventCapture<EntitySelectedEvent> capture;
        f.tree.c.events.subscribe(EventCategory::Editor, &capture);
        f.tree.c.ctx.selected_element_id = id(12);
        f.prepare(); f.hover_row(false); f.mouse(0, true); f.mouse(0, false);
        CHECK(f.tree.c.ctx.selected_entity_id == id(11));
        CHECK_FALSE(f.tree.c.ctx.selected_element_id.is_valid());
        f.tree.c.events.process_queue(); REQUIRE(capture.count() == 1);
        CHECK_FALSE(f.manager().is_dirty());
    }
    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI018 WorldTreePanel: actual component click selects component and owner") {
        TreeInteractionFixture f;
        EditorEventCapture<ElementSelectedEvent> capture;
        f.tree.c.events.subscribe(EventCategory::Editor, &capture);
        f.prepare(true); f.hover_row(true); f.mouse(0, true); f.mouse(0, false);
        CHECK(f.tree.c.ctx.selected_entity_id == id(11)); CHECK(f.tree.c.ctx.selected_element_id == id(12));
        f.tree.c.events.process_queue(); REQUIRE(capture.count() == 1);
        CHECK_FALSE(f.manager().is_dirty());
    }
}

#include <Editor/camera/EditorCamera.h>
TEST_SUITE("EditorCRI018_WorldTreeExtraInteractions") {
    using namespace EditorCri;
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (helper or smoke boundary): Actual menu helper selects the Add Element entry, checks deferred count, drains, and asserts type, owner, fresh GUID, selected owner and dirty snapshot.
    TEST_CASE("CRI018 WorldTreePanel: actual nested Script menu creates reflected CppScript") {
        add_through_actual_tree_menu("CppScript", "C++ Script##AddCPPScript", "Script##AddScriptMenu");
    }
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI018 WorldTreePanel: unregistered Python Script menu cannot insert invalid component") {
        TreeMenuActionFixture f;
        REQUIRE(ByteMirror::get_type_info_by_name("PythonScript") == nullptr);
        f.entity_menu();
        f.submenu("Add Element##AddElementMenu");
        f.submenu("Script##AddScriptMenu");
        f.queue("Python Script##AddPythonScript");
        f.run();
        REQUIRE(f.tree.root()->elements.size() == 1);
        CHECK_FALSE(f.manager().is_dirty());
        CHECK(f.tree.c.events.is_queue_empty());
    }
    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.tree.c.ctx.selected_element_id.is_valid().
    TEST_CASE("CRI018 WorldTreePanel: actual entity right click selects owner and opens context menu") {
        TreeInteractionFixture f;
        f.tree.c.ctx.selected_element_id = id(12);
        f.prepare();
        f.hover_row(false);
        f.mouse(1, true);
        CHECK(f.tree.c.ctx.selected_entity_id == id(11));
        CHECK_FALSE(f.tree.c.ctx.selected_element_id.is_valid());
        f.mouse(1, false);
        f.frame();
        REQUIRE(f.gui.current->OpenPopupStack.Size == 1);
        CHECK(f.gui.current->OpenPopupStack[0].PopupId == f.entity_popup(false));
        CHECK_FALSE(f.manager().is_dirty());
    }
    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI018 WorldTreePanel: actual entity double click focuses live preview transform") {
        TreeInteractionFixture f;
        EditorCamera camera;
        camera.initialize(&f.tree.c.ctx);
        camera.get_transform()->set_position(0, 0, 10);
        f.tree.c.ctx.editor_camera = &camera;
        f.tree.c.ctx.preview_realm = std::make_unique<Realm>("Preview");
        auto* live = f.tree.c.ctx.preview_realm->create_entity(id(11), "Root");
        REQUIRE(live);
        live->get_transform()->set_position(2, 3, 4);
        f.prepare();
        f.hover_row(false);
        f.mouse(0, true);
        f.mouse(0, false);
        f.mouse(0, true);
        const auto delta = camera.get_transform()->get_position().to_glm() -
            live->get_transform()->get_world_position().to_glm();
        CHECK(glm::length(delta) == doctest::Approx(3));
        f.mouse(0, false);
        CHECK(f.tree.c.ctx.selected_entity_id == id(11));
        CHECK_FALSE(f.manager().is_dirty());
        f.tree.c.ctx.editor_camera = nullptr;
    }
}


namespace {
using namespace EditorCri;
struct TreeDragFixture : TreeInteractionFixture {
    void roots(){
        manager().load_realm_from_file(tree.file.write(
            "Entities: [{name: First, id: 11}, {name: Second, id: 14}, {name: Third, id: 15}]"));
        prepare();
        REQUIRE(manager().get_hierarchy().size()==3);
    }
    ImVec2 row_position(int index,bool gap=false){
        REQUIRE(child);
        const auto& style=ImGui::GetStyle();
        const float height=child->FontRefSize+2.0f*style.FramePadding.y;
        const float stride=4.f+style.ItemSpacing.y+height+style.ItemSpacing.y;
        auto pos=child->DC.CursorStartPos;
        pos.x+=100.f;
        pos.y+=index*stride+(gap?2.f:4.f+style.ItemSpacing.y+height*.5f);
        return pos;
    }
    void move_to(ImVec2 p){
        ImGui::GetIO().AddMousePosEvent(p.x,p.y);
        frame();
    }
    void hover_root(int index,uint64_t n){
        move_to(row_position(index));
        const ImGuiID seed=n==12?ImHashStr("12",0,root_node()):child->GetID(std::to_string(n).c_str());
        REQUIRE(gui.current->HoveredId==node_id(n,seed));
    }
    void begin_drag(int index,int n){
        hover_root(index,n);
        mouse(0,true);
        auto p=row_position(index);
        p.x+=30.f;
        move_to(p);
        frame();
        REQUIRE(gui.current->DragDropActive);
        const auto* payload=ImGui::GetDragDropPayload();
        REQUIRE(payload);
        REQUIRE(payload->IsDataType("ENTITY_DND_GUID"));
        REQUIRE(payload->DataSize==sizeof(SimpleGuid));
        SimpleGuid carried=SimpleGuid::invalid();
        std::memcpy(&carried,payload->Data,sizeof(carried));
        CHECK(carried==id(n));
    }
    void drop_at(ImVec2 p){
        move_to(p);
        frame();
        mouse(0,false);
        frame();
    }
};
}
TEST_SUITE("EditorCRI022_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.manager().get_archetype(id(11))->parent_id.is_valid().
    TEST_CASE("CRI022 WorldTreePanel: actual drag and drop onto another root defers reparenting"){
        TreeDragFixture f;f.roots();
        f.begin_drag(0,11);
        f.drop_at(f.row_position(1));
        REQUIRE(f.tree.c.ctx.deferred_commands.size()==1);
        CHECK_FALSE(f.manager().get_archetype(id(11))->parent_id.is_valid());
        f.run();
        CHECK(f.manager().get_archetype(id(11))->parent_id==id(14));
        REQUIRE(f.manager().get_archetype(id(14))->child_ids.size()==1);
        CHECK(f.manager().get_archetype(id(14))->child_ids[0]==id(11));
        CHECK(f.manager().get_hierarchy().size()==2);
    }
    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.manager().get_archetype(id(11))->parent_id.is_valid().
    TEST_CASE("CRI022 WorldTreePanel: actual drag and drop onto self cannot change hierarchy"){
        TreeDragFixture f;f.roots();
        f.begin_drag(0,11);
        f.drop_at(f.row_position(0));
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK_FALSE(f.manager().get_archetype(id(11))->parent_id.is_valid());
        CHECK_FALSE(f.manager().is_dirty());
    }
    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI022 WorldTreePanel: actual drag onto empty background does not reparent"){
        TreeDragFixture f;f.roots();
        f.begin_drag(0,11);
        auto pos=f.row_position(2);pos.y+=180.f;
        f.drop_at(pos);
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK(f.manager().get_hierarchy().size()==3);
        CHECK_FALSE(f.manager().is_dirty());
    }
    // QA-006 teaching: Drop preflight resolves full stable IDs and rejects missing, self, descendant or unchanged-parent targets; valid drops delegate hierarchy mutation. Deferred execution must use the originally captured IDs, not later selection.
    // Observable (CHECK_FALSE): f.manager().get_archetype(id(12))->parent_id.is_valid().
    TEST_CASE("CRI022 WorldTreePanel: actual child drag to root gap releases its parent"){
        TreeDragFixture f;
        f.family();f.prepare(true);
        // Root 11 is open; child 12 is collapsed. The next row is root 14.
        f.begin_drag(1,12);
        f.drop_at(f.row_position(2,true));
        REQUIRE(f.tree.c.ctx.deferred_commands.size()==1);
        CHECK(f.manager().get_archetype(id(12))->parent_id==id(11));
        f.run();
        CHECK_FALSE(f.manager().get_archetype(id(12))->parent_id.is_valid());
        CHECK(f.manager().get_archetype(id(13))->parent_id==id(12));
        CHECK(f.tree.root()->child_ids.empty());
        CHECK(f.manager().get_hierarchy().size()==3);
    }
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI022 WorldTreePanel: actual right click in empty tree opens creation menu"){
        TreeDragFixture f;f.roots();
        auto p=f.row_position(2);p.y+=180.f;
        f.move_to(p);f.mouse(1,true);f.mouse(1,false);f.frame();
        REQUIRE(f.gui.current->OpenPopupStack.Size==1);
        CHECK(f.gui.current->OpenPopupStack[0].PopupId==f.child->GetID("WorldTreeContextMenu"));
        CHECK(f.manager().get_realm_size()==3);
        CHECK_FALSE(f.manager().is_dirty());
    }
}

TEST_SUITE("EditorCRI026_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Tree traversal reads current authored roots/components and displays state without adding/removing data or clearing the snapshot. Missing manager or empty hierarchy is a controlled rendering path.
    // Observable (CHECK_FALSE): f.manager().is_dirty().
    TEST_CASE("CRI026 WorldTreePanel: hovering disabled refresh displays explanatory tooltip without mutating realm") {
        TreeMenuActionFixture f;
        f.prepare();
        f.open(f.child->GetID("WorldTreeContextMenu"));
        auto* popup=f.gui.current->OpenPopupStack.back().Window;
        REQUIRE(popup);
        // Refresh is the final row of the popup. CursorMaxPos excludes
        // trailing item spacing, so half a font height locates its center.
        const ImVec2 point(popup->DC.CursorStartPos.x+20.0f,
                           popup->DC.CursorMaxPos.y-popup->FontRefSize*.5f);
        ImGui::GetIO().AddMousePosEvent(point.x,point.y);
        f.frame();f.frame();
        bool shown=false;
        for(auto* w:f.gui.current->Windows) {
            if(w->Active && (w->Flags & ImGuiWindowFlags_Tooltip)) {
                shown=true;
                CHECK(w->DC.CursorMaxPos.x>w->DC.CursorStartPos.x);
            }
        }
        CHECK(shown);
        CHECK(f.tree.c.ctx.deferred_commands.empty());
        CHECK_FALSE(f.manager().is_dirty());
        CHECK(f.manager().get_realm_size()==1);
    }
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK_FALSE): f.c.ctx.editor_realm_manager->get_snapshot()->is_entity_modified(*f.root()).
    TEST_CASE("CRI026 WorldTreePanel: restoring entity name retains pending component modified indicator") {
        TreeFixture f;
        f.panel.rename_entity_for_testing(id(11),"Edited");
        REQUIRE(f.root()->state==ArchetypeState::Modified);
        // A component notification can leave a pending indicator after the
        // underlying data returns to the snapshot. Preserve that indicator
        // until the component itself is reconciled.
        f.root()->elements[0].state=ArchetypeState::Modified;
        f.panel.rename_entity_for_testing(id(11),"Root");
        CHECK(f.root()->name=="Root");
        CHECK_FALSE(f.c.ctx.editor_realm_manager->get_snapshot()->is_entity_modified(*f.root()));
        CHECK(f.root()->state==ArchetypeState::Modified);
        CHECK(f.root()->elements[0].state==ArchetypeState::Modified);
        f.change(11,12,"name",std::string("Original"));
        CHECK(f.root()->elements[0].state==ArchetypeState::UnModified);
        CHECK(f.root()->state==ArchetypeState::UnModified);
    }
}

TEST_SUITE("EditorCRI034_WorldTreePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Authoring changes update the named archetype/YAML field and compare against the clean snapshot. Confirm commits input; cancel keeps stored values. Render/selection alone must not erase dirty state, and unrelated typed fields stay intact.
    // Observable (CHECK): high_popup!=low_popup.
    TEST_CASE("CRI034 WorldTreePanel: high-bit root identity owns its own real context menu and rename") {
        TreeDragFixture f;
        constexpr uint64_t high=4294967307ULL; // 2^32 + 11
        f.manager().load_realm_from_file(f.tree.file.write(
            "Entities: [{name: Low, id: 11}, {name: High, id: 4294967307}]"));
        f.prepare();
        REQUIRE(f.manager().get_hierarchy().size()==2);
        f.hover_root(1,high);
        f.mouse(1,true);
        f.mouse(1,false);
        f.frame();
        REQUIRE(f.gui.current->OpenPopupStack.Size==1);
        // Leaf entity nodes are open and push their tree ID before the
        // context menu is drawn. The rename input uses the outer GUID scope.
        const auto low_popup=f.entity_popup(true);
        const auto high_seed=f.child->GetID("4294967307");
        const auto high_popup=ImHashStr("EntityContextMenu",0,f.node_id(high,high_seed));
        CHECK(high_popup!=low_popup);
        REQUIRE(f.gui.current->OpenPopupStack[0].PopupId==high_popup);
        CHECK(f.tree.c.ctx.selected_entity_id==id(high));
        f.activate("Rename##RenameEntity");
        f.frame();f.frame();
        REQUIRE(f.gui.current->ActiveId==ImHashStr("##RenameBox",0,high_seed));
        f.replace_text("High renamed");
        f.key(ImGuiKey_Enter,true);f.key(ImGuiKey_Enter,false);
        REQUIRE(f.manager().get_archetype(id(high)));
        CHECK(f.manager().get_archetype(id(high))->name=="High renamed");
        CHECK(f.tree.root()->name=="Low");
        CHECK(f.manager().is_dirty());
    }
    // QA-006 teaching: Full 64-bit IDs identify GUI items and selected owner/component; owner change clears stale element selection. Menu/click/headless interaction observes actual model/ID routing, not OS input.
    // Observable (CHECK): low->name=="Original".
    TEST_CASE("CRI034 WorldTreePanel: components sharing low ID bits have independent popup actions") {
        TreeInteractionFixture f;
        constexpr uint64_t high=4294967308ULL; // 2^32 + 12
        auto c=element("Sprite2D",high,"{name: High Sprite}");
        c.name="High Sprite";
        c.owner_id=id(11);
        f.tree.root()->elements.push_back(c);
        f.manager().take_snapshot();
        f.prepare(true);
        const auto low_popup=f.element_popup(12);
        const auto high_popup=f.element_popup(high);
        REQUIRE(low_popup!=high_popup);
        f.open(high_popup);
        f.activate("Rename##RenameElement");
        f.frame();f.frame();
        REQUIRE(f.gui.current->ActiveId==ImHashStr("##RenameBox",0,ImHashStr("4294967308",0,f.root_node())));
        f.replace_text("High Sprite renamed");
        f.key(ImGuiKey_Enter,true);f.key(ImGuiKey_Enter,false);
        auto* low=f.tree.root()->get_element_by_id(id(12));
        auto* renamed=f.tree.root()->get_element_by_id(id(high));
        REQUIRE(low);REQUIRE(renamed);
        CHECK(low->name=="Original");
        CHECK(low->data["name"].as<std::string>()=="Original");
        CHECK(renamed->name=="High Sprite renamed");
        CHECK(renamed->data["name"].as<std::string>()=="High Sprite renamed");
        CHECK(f.manager().is_dirty());
    }
}

#include <Salix/ecs/BoxCollider.h>
#include <stdexcept>

TEST_SUITE("EditorCRI052_WorldTreePanel") {
    using namespace EditorCri;

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): manager.get_realm_size()==original_count.
    TEST_CASE("CRI052 WorldTreePanel: failed default component creation leaves parent unchanged and permits retry") {
        TreeActionFixture fixture;
        auto& manager=fixture.manager();
        REQUIRE(fixture.get(11));
        const auto original_children=fixture.get(11)->child_ids;
        const auto original_state=fixture.get(11)->state;
        const auto original_count=manager.get_realm_size();
        {
            // Fail before allocating the collider, after the factory has
            // already constructed the temporary Transform archetype.
            struct ColliderConstructorGuard {
                ColliderConstructorGuard() {
                    ByteMirror::register_constructor("BoxCollider",[]()->Element* {
                        throw std::runtime_error("Fixture collider construction failed");
                    });
                }
                ~ColliderConstructorGuard() {
                    ByteMirror::register_constructor("BoxCollider",[]()->Element* {
                        return new BoxCollider;
                    });
                }
            } constructor;
            fixture.f.panel.queue_entity_action_for_testing(id(11),TreeEntityAction::AddChild);
            REQUIRE(fixture.f.c.ctx.deferred_commands.size()==1);
            CHECK_THROWS_AS(run_tree_commands(fixture.f),std::runtime_error);
            CHECK(fixture.f.c.ctx.deferred_commands.empty());
            CHECK(manager.get_realm_size()==original_count);
            REQUIRE(fixture.get(11));
            CHECK(fixture.get(11)->child_ids==original_children);
            CHECK(fixture.get(11)->state==original_state);
        }

        fixture.act(11,TreeEntityAction::AddChild);
        REQUIRE(manager.get_realm_size()==original_count+1);
        const auto& child=manager.get_realm().back();
        CHECK(child.parent_id==id(11));
        CHECK(child.has_element_of_type("Transform"));
        CHECK(child.has_element_of_type("BoxCollider"));
        REQUIRE(fixture.get(11));
        REQUIRE(fixture.get(11)->child_ids.size()==original_children.size()+1);
        CHECK(fixture.get(11)->child_ids.back()==child.id);
    }
}

#include <Editor/events/OnChildEntityAddedEvent.h>

TEST_SUITE("EditorCRI053_WorldTreePanel") {
    using namespace EditorCri;

    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): manager.get_realm_size()==count.
    TEST_CASE("CRI053 WorldTreePanel: queued child creations retain separate original parents across selection changes") {
        TreeActionFixture f;
        auto& manager=f.manager();
        const auto count=manager.get_realm_size();
        REQUIRE(f.get(11));
        REQUIRE(f.get(14));
        const auto root_children=f.get(11)->child_ids.size();
        const auto other_children=f.get(14)->child_ids.size();
        EditorEventCapture<OnChildEntityAddedEvent> capture;
        f.f.c.events.subscribe(EventCategory::Editor,&capture);
        f.f.c.ctx.selected_entity_id=id(11);
        f.f.panel.queue_entity_action_for_testing(id(11),TreeEntityAction::AddChild);
        f.f.c.ctx.selected_entity_id=id(14);
        f.f.panel.queue_entity_action_for_testing(id(14),TreeEntityAction::AddChild);
        f.f.c.ctx.selected_entity_id=id(13);
        REQUIRE(f.f.c.ctx.deferred_commands.size()==2);
        CHECK(manager.get_realm_size()==count);
        run_tree_commands(f.f);
        REQUIRE(manager.get_realm_size()==count+2);
        const auto& first=manager.get_realm()[count];
        const auto& second=manager.get_realm()[count+1];
        CHECK(first.id!=second.id);
        CHECK(first.parent_id==id(11));
        CHECK(second.parent_id==id(14));
        CHECK(first.has_element_of_type("Transform"));
        CHECK(second.has_element_of_type("BoxCollider"));
        REQUIRE(f.get(11));
        REQUIRE(f.get(14));
        CHECK(f.get(11)->child_ids.size()==root_children+1);
        CHECK(f.get(14)->child_ids.size()==other_children+1);
        CHECK(f.get(11)->child_ids.back()==first.id);
        CHECK(f.get(14)->child_ids.back()==second.id);
        CHECK(f.f.c.ctx.selected_entity_id==id(13));
        f.f.c.events.process_queue();
        f.f.c.events.unsubscribe(EventCategory::Editor,&capture);
        REQUIRE(capture.count()==2);
        CHECK(capture.at(0).archetype.id==first.id);
        CHECK(capture.at(0).archetype.parent_id==id(11));
        CHECK(capture.at(1).archetype.id==second.id);
        CHECK(capture.at(1).archetype.parent_id==id(14));
    }
}

TEST_SUITE("CRI077h3b1_RealmScope") {
    using namespace EditorCri;
    // QA-006 teaching: Tree actions resolve original owner ID through the manager when deferred work executes. Distinct purge/duplicate modes have different hierarchy scope; failed construction or expired activation cannot change an unrelated entity. Reflected script creation is provisional metadata, not gameplay execution.
    // Observable (CHECK): f.root()->name=="Other Realm".
    TEST_CASE("Old World Tree commands cannot purge an overlapping ID after activation changes") {
        TreeFixture f;
        f.panel.queue_entity_action_for_testing(id(11),TreeEntityAction::Purge);
        REQUIRE(f.c.ctx.deferred_commands.size()==1);
        auto first=std::move(f.c.ctx.editor_realm_manager);
        f.c.ctx.begin_realm_edit_scope();
        f.panel.reset_realm_interaction();
        f.c.ctx.editor_realm_manager=std::make_unique<EditorRealmManager>(&f.c.ctx);
        f.c.ctx.editor_realm_manager->load_realm_from_file(f.file.write("Entities: [{id: 11, name: Other Realm}]"));
        run_tree_commands(f);
        REQUIRE(f.root());CHECK(f.root()->name=="Other Realm");
        REQUIRE(first->get_archetype(id(11)));CHECK(first->get_archetype(id(11))->name=="Root");
        CHECK(f.c.events.is_queue_empty());
        f.panel.queue_entity_action_for_testing(id(11),TreeEntityAction::Purge);
        run_tree_commands(f);
        CHECK(f.c.ctx.editor_realm_manager->realm_is_empty());
        CHECK(first->get_realm_size()==1);
    }
}
