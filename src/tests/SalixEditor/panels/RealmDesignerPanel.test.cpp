// QA-006 suite contract: Designer borrows editor context/preview realm and owns an offscreen target. Allocation must succeed before replacing the old target or changing projection/viewport; failed allocation is retryable. Authored events resolve stable IDs and update preview only within the appropriate data mode. Planar authoring shares resolved geometry, keeps editable unsupported content and reports incompleteness, picks reverse stable draw order by geometry rather than texture alpha, and restricts gizmo edits to permitted fields. Mock/probe and headless ImGui/ImGuizmo interaction checks differ from native pixels.
// Tests for Editor/panels/RealmDesignerPanel.
#include "../fixtures/HeadlessGuiFixtures.h"
#include <cfloat>
#include <cmath>
#include <stdexcept>
#include <Editor/panels/RealmDesignerPanel.h>
#include <Editor/events/OnRootEntityAddedEvent.h>
#include <Editor/events/OnEntityAddedEvent.h>
#include <Editor/events/OnChildEntityAddedEvent.h>
#include <Editor/events/OnEntityFamilyAddedEvent.h>
#include <Editor/events/OnEntityPurgedEvent.h>
#include <Editor/events/OnElementAddedEvent.h>
#include <Editor/events/PropertyValueChangedEvent.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
namespace {
using namespace EditorCri;
struct DesignerFixture { PanelContext c; RealmDesignerPanel panel; DesignerFixture(){panel.initialize(&c.ctx);}
    Entity* live(uint64_t n){return c.ctx.preview_realm->get_entity_by_id(id(n));}
    void add(uint64_t n){OnRootEntityAddedEvent e(entity(n,"Root"));panel.on_event(e);}
};
}
TEST_SUITE("EditorCRI002_RealmDesignerPanel") {
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK_FALSE): p.is_locked().
    TEST_CASE("CRI002 RealmDesignerPanel: default identity framebuffer and viewport") {
        RealmDesignerPanel p; CHECK(p.get_name()=="Realm Designer"); CHECK(p.get_framebuffer_id()==0); CHECK(p.get_viewport_size().x==1280); CHECK(p.get_viewport_size().y==720); CHECK(p.get_visibility()); CHECK_FALSE(p.is_locked());
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): p.get_framebuffer_id()==0.
    TEST_CASE("CRI002 RealmDesignerPanel: missing renderer prevents preview creation") {
        PanelContext c; c.init.renderer=nullptr; RealmDesignerPanel p; p.initialize(&c.ctx); CHECK(p.get_framebuffer_id()==0); CHECK(c.renderer.creates==0); CHECK(c.ctx.preview_realm==nullptr);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): f.panel.get_framebuffer_id()==73.
    TEST_CASE("CRI002 RealmDesignerPanel: initializes framebuffer and preview with requested dimensions") {
        DesignerFixture f; CHECK(f.panel.get_framebuffer_id()==73); CHECK(f.c.renderer.creates==1); CHECK(f.c.renderer.width==1280); CHECK(f.c.renderer.height==720); REQUIRE(f.c.ctx.preview_realm); CHECK(f.c.ctx.preview_realm->get_name()=="Preview");
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): p.get_framebuffer_id()==0.
    TEST_CASE("CRI002 RealmDesignerPanel: failed framebuffer creation reported as zero") {
        PanelContext c; c.renderer.result=0; RealmDesignerPanel p; p.initialize(&c.ctx); CHECK(p.get_framebuffer_id()==0); CHECK(c.renderer.creates==1);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK_FALSE): f.panel.is_locked().
    TEST_CASE("CRI002 RealmDesignerPanel: hidden render does not start render pass") {
        DesignerFixture f; f.panel.lock(); f.panel.set_visibility(false); f.panel.on_render(); f.panel.on_gui_update(); CHECK(f.c.renderer.begins==0); CHECK(f.panel.is_locked()); f.panel.unlock(); CHECK_FALSE(f.panel.is_locked());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(11)->get_name()=="Root".
    TEST_CASE("CRI002 RealmDesignerPanel: root addition instantiates the authored identity") {
        DesignerFixture f; f.add(11); REQUIRE(f.live(11)); CHECK(f.live(11)->get_name()=="Root"); CHECK(f.live(11)->get_transform()!=nullptr);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK_FALSE): f.c.events.is_queue_empty().
    TEST_CASE("CRI002 RealmDesignerPanel: entity added as child is linked to live parent") {
        DesignerFixture f; f.add(11); auto a=entity(12,"Child"); a.parent_id=id(11); OnEntityAddedEvent e(a); f.panel.on_event(e); REQUIRE(f.live(12)); CHECK(f.live(12)->get_parent()==f.live(11)); CHECK_FALSE(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(12)->get_parent()==f.live(11).
    TEST_CASE("CRI002 RealmDesignerPanel: family creation establishes parent links") {
        DesignerFixture f; auto a=entity(11,"Parent"); auto b=entity(12,"Child"); b.parent_id=id(11); OnEntityFamilyAddedEvent e({a,b}); f.panel.on_event(e); REQUIRE(f.live(11)); REQUIRE(f.live(12)); CHECK(f.live(12)->get_parent()==f.live(11));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): t->get_position().x==doctest::Approx(3).
    TEST_CASE("CRI002 RealmDesignerPanel: property event mutates preview transform but live mode ignores it") {
        DesignerFixture f; f.add(11); auto* e=f.live(11); REQUIRE(e); auto* t=e->get_transform(); REQUIRE(t); PropertyValueChangedEvent event(id(11),t->get_id(),"Transform","position",Vector3(3,4,5)); f.panel.on_event(event); CHECK(t->get_position().x==doctest::Approx(3)); f.c.ctx.data_mode=EditorDataMode::Live; PropertyValueChangedEvent other(id(11),t->get_id(),"Transform","position",Vector3(9,9,9)); f.panel.on_event(other); CHECK(t->get_position().x==doctest::Approx(3));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): live->get_all_elements().size()==n.
    TEST_CASE("CRI002 RealmDesignerPanel: unknown component and absent parent do not add elements") {
        DesignerFixture f; f.add(11); auto* live=f.live(11); REQUIRE(live); auto n=live->get_all_elements().size(); OnElementAddedEvent unknown(id(11),element("CRI002_Unknown",80)); f.panel.on_event(unknown); OnElementAddedEvent absent(id(99),element("Transform",81)); f.panel.on_event(absent); CHECK(live->get_all_elements().size()==n); CHECK(live->get_element_by_id(id(80))==nullptr);
    }
}

TEST_SUITE("EditorCRI005_RealmDesignerPanel") {
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): c.renderer.creates==0.
    TEST_CASE("CRI005 RealmDesignerPanel: missing GUI prevents framebuffer and preview creation") {
        PanelContext c; c.ctx.gui=nullptr; RealmDesignerPanel p; p.initialize(&c.ctx);
        CHECK(c.renderer.creates==0); CHECK(c.ctx.preview_realm==nullptr);
    }
    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(12)->get_parent()==nullptr.
    TEST_CASE("CRI005 RealmDesignerPanel: child event with missing parent does not dispatch invalid hierarchy") {
        DesignerFixture f; auto a=entity(12,"Orphan"); a.parent_id=id(99);
        OnChildEntityAddedEvent e(a); f.panel.on_event(e);
        REQUIRE(f.live(12)); CHECK(f.live(12)->get_parent()==nullptr);
        CHECK(f.c.events.is_queue_empty());
    }
    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK_FALSE): f.c.events.is_queue_empty().
    TEST_CASE("CRI005 RealmDesignerPanel: child event with valid parent retains hierarchy notification") {
        DesignerFixture f; f.c.ctx.preview_realm->create_entity(id(11),"Parent");
        auto a=entity(12,"Child"); a.parent_id=id(11);
        OnChildEntityAddedEvent e(a); f.panel.on_event(e);
        REQUIRE(f.live(12)); CHECK(f.live(12)->get_parent()==f.live(11));
        CHECK_FALSE(f.c.events.is_queue_empty());
    }
}

#include <Editor/events/OnHierarchyChangedEvent.h>
#include <Editor/events/OnEntityFamilyPurgedEvent.h>
#include <Salix/events/sdl/SDLEvent.h>
#include <Salix/ecs/BoxCollider.h>

TEST_SUITE("EditorCRI006_RealmDesignerPanel") {
    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK_FALSE): f.c.events.is_queue_empty().
    TEST_CASE("CRI006 RealmDesignerPanel: reparent notification links existing preview objects") {
        DesignerFixture f; f.add(11); f.add(12); OnHierarchyChangedEvent e(id(12),id(11)); f.panel.on_event(e); REQUIRE(f.live(12)); CHECK(f.live(12)->get_parent()==f.live(11)); CHECK_FALSE(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(12)->get_parent()==nullptr.
    TEST_CASE("CRI006 RealmDesignerPanel: release notification makes child a root") {
        DesignerFixture f; f.add(11); f.add(12); f.live(12)->set_parent(f.live(11)); OnHierarchyChangedEvent e(id(12),SimpleGuid::invalid()); f.panel.on_event(e); CHECK(f.live(12)->get_parent()==nullptr);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(12)->get_parent()==f.live(11).
    TEST_CASE("CRI006 RealmDesignerPanel: family event resolves child before parent ordering") {
        DesignerFixture f; auto a=entity(11,"Parent"); auto b=entity(12,"Child"); b.parent_id=a.id; OnEntityFamilyAddedEvent e({b,a}); f.panel.on_event(e); REQUIRE(f.live(12)); CHECK(f.live(12)->get_parent()==f.live(11));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(11)->get_parent()==nullptr.
    TEST_CASE("CRI006 RealmDesignerPanel: family with missing parent retains root") {
        DesignerFixture f; auto a=entity(11,"Orphan"); a.parent_id=id(99); OnEntityFamilyAddedEvent e({a}); f.panel.on_event(e); REQUIRE(f.live(11)); CHECK(f.live(11)->get_parent()==nullptr);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK_FALSE): f.live(12)->is_purged().
    TEST_CASE("CRI006 RealmDesignerPanel: purge event flags only requested independent entity") {
        DesignerFixture f; f.add(11); f.add(12); OnEntityPurgedEvent e(id(11)); f.panel.on_event(e); REQUIRE(f.live(11)); CHECK(f.live(11)->is_purged()); CHECK_FALSE(f.live(12)->is_purged());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK_FALSE): f.live(13)->is_purged().
    TEST_CASE("CRI006 RealmDesignerPanel: family purge ignores missing ID and flags present members") {
        DesignerFixture f; f.add(11); f.add(12); f.add(13); OnEntityFamilyPurgedEvent e({id(11),id(99),id(12)}); f.panel.on_event(e); CHECK(f.live(11)->is_purged()); CHECK(f.live(12)->is_purged()); CHECK_FALSE(f.live(13)->is_purged());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK_FALSE): f.c.events.is_queue_empty().
    TEST_CASE("CRI006 RealmDesignerPanel: valid new collider assigned authored ID") {
        DesignerFixture f; f.add(11); auto a=element("BoxCollider",91,"{}"); OnElementAddedEvent e(id(11),a); f.panel.on_event(e); REQUIRE(f.live(11)); auto* added=f.live(11)->get_element_by_id(id(91)); REQUIRE(added); CHECK(dynamic_cast<BoxCollider*>(added)!=nullptr); CHECK_FALSE(f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): t->get_position()==Vector3(1,2,3).
    TEST_CASE("CRI006 RealmDesignerPanel: unrecognised property leaves existing position unchanged") {
        DesignerFixture f; f.add(11); auto* t=f.live(11)->get_transform(); t->set_position(1,2,3); PropertyValueChangedEvent e(id(11),t->get_id(),"Transform","not_a_property",Vector3(7,8,9)); f.panel.on_event(e); CHECK(t->get_position()==Vector3(1,2,3));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): t->get_position()==Vector3(1,2,3).
    TEST_CASE("CRI006 RealmDesignerPanel: missing entity and element property updates leave live state alone") {
        DesignerFixture f; f.add(11); auto* t=f.live(11)->get_transform(); t->set_position(1,2,3); PropertyValueChangedEvent a(id(99),t->get_id(),"Transform","position",Vector3(7,8,9)); PropertyValueChangedEvent b(id(11),id(99),"Transform","position",Vector3(7,8,9)); f.panel.on_event(a); f.panel.on_event(b); CHECK(t->get_position()==Vector3(1,2,3));
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): f.panel.get_framebuffer_id()==73.
    TEST_CASE("CRI006 RealmDesignerPanel: unrelated event leaves framebuffer and realm intact") {
        DesignerFixture f; f.add(11); WindowResizeEvent e(20,30); f.panel.on_event(e); f.panel.on_gui_render(); CHECK(f.panel.get_framebuffer_id()==73); CHECK(f.live(11)!=nullptr); CHECK(f.c.renderer.begins==0);
    }
}

#include <Editor/camera/EditorCamera.h>
#include <Salix/ecs/Sprite2D.h>
namespace {
using namespace EditorCri;
struct DesignerViewportFixture {
    GuiFrame gui; DesignerFixture f; EditorCamera camera;
    DesignerViewportFixture() { camera.initialize(&f.c.ctx); f.c.ctx.editor_camera=&camera; f.c.ctx.grid_settings.size=2; f.c.ctx.grid_settings.major_division=1; f.c.ctx.grid_settings.minor_division=.5f; }
    void frame(int width=600,int height=400) { gui.frame([&]{ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always); ImGui::SetNextWindowSize(ImVec2((float)width,(float)height),ImGuiCond_Always); f.panel.on_gui_update();}); }
};

TEST_SUITE("EditorCRI007_RealmDesignerPanel") {
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): v.f.c.renderer.deletes>=1.
    TEST_CASE("CRI007 RealmDesignerPanel: viewport resize recreates framebuffer with positive dimensions") {
        DesignerViewportFixture v; v.f.c.renderer.result=74; v.frame(); CHECK(v.f.c.renderer.deletes>=1); CHECK(v.f.c.renderer.creates>=2); CHECK(v.f.panel.get_viewport_size().x>0); CHECK(v.f.panel.get_viewport_size().x<1280);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): v.camera.get_projection_matrix()[0][0]!=before.
    TEST_CASE("CRI007 RealmDesignerPanel: second viewport size changes camera projection") {
        DesignerViewportFixture v; v.frame(600,400); auto before=v.camera.get_projection_matrix()[0][0]; v.frame(800,300); CHECK(v.camera.get_projection_matrix()[0][0]!=before);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): calls[0]==1.
    TEST_CASE("CRI007 RealmDesignerPanel: YAML viewport drains sync commands in insertion order") {
        DesignerViewportFixture v; std::vector<int> calls; v.f.c.ctx.sync_queue.push_back([&]{calls.push_back(1);}); v.f.c.ctx.sync_queue.push_back([&]{calls.push_back(2);}); v.frame(); REQUIRE(calls.size()==2); CHECK(calls[0]==1); CHECK(calls[1]==2); CHECK(v.f.c.ctx.sync_queue.empty()); v.frame(); CHECK(calls.size()==2);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): calls==0.
    TEST_CASE("CRI007 RealmDesignerPanel: live viewport does not drain YAML sync commands") {
        DesignerViewportFixture v; v.f.c.ctx.data_mode=EditorDataMode::Live; int calls=0; v.f.c.ctx.sync_queue.push_back([&]{++calls;}); v.frame(); CHECK(calls==0); CHECK(v.f.c.ctx.sync_queue.size()==1);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): calls==0.
    TEST_CASE("CRI007 RealmDesignerPanel: hidden viewport does not resize or drain commands") {
        DesignerViewportFixture v; v.f.panel.set_visibility(false); int calls=0; v.f.c.ctx.sync_queue.push_back([&]{++calls;}); v.frame(); CHECK(calls==0); CHECK(v.f.c.renderer.creates==1);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): v.f.c.renderer.creates==1.
    TEST_CASE("CRI007 RealmDesignerPanel: missing renderer during update leaves viewport unchanged") {
        DesignerViewportFixture v; v.f.c.init.renderer=nullptr; v.frame(); CHECK(v.f.c.renderer.creates==1); CHECK(v.f.panel.get_viewport_size().x==1280); CHECK(v.gui.current->StyleVarStack.Size==0);
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): v.f.c.renderer.begins==1.
    TEST_CASE("CRI007 RealmDesignerPanel: headless empty preview renders balanced pass") {
        DesignerViewportFixture v; v.f.c.ctx.grid_settings.snap_enabled=false; v.f.panel.on_render(); CHECK(v.f.c.renderer.begins==1); CHECK(v.f.c.renderer.ends==1); CHECK(v.f.c.renderer.clears==1); CHECK(v.f.c.renderer.camera==&v.camera);
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK): v.f.c.renderer.lines==1.
    TEST_CASE("CRI007 RealmDesignerPanel: grid disabled draws only picking ray") {
        DesignerViewportFixture v; v.f.c.ctx.grid_settings.snap_enabled=false; v.f.panel.on_render(); CHECK(v.f.c.renderer.lines==1); CHECK(v.f.c.renderer.ends==1);
    }

    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): v.f.c.renderer.begins==v.f.c.renderer.ends.
    TEST_CASE("CRI007 RealmDesignerPanel: grid enabled draws major and minor lines") {
        DesignerViewportFixture v; v.f.c.ctx.grid_settings.snap_enabled=true; v.f.panel.on_render(); CHECK(v.f.c.renderer.lines>11); CHECK(v.f.c.renderer.begins==v.f.c.renderer.ends);
    }

    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): major==11.
    TEST_CASE("CRI007 RealmDesignerPanel: grid without minor divisions draws fewer lines") {
        DesignerViewportFixture v; v.f.c.ctx.grid_settings.snap_enabled=true; v.f.c.ctx.grid_settings.minor_division=1; v.f.panel.on_render(); const auto major=v.f.c.renderer.lines; CHECK(major==11); v.f.c.renderer.lines=0; v.f.c.ctx.grid_settings.minor_division=.5f; v.f.panel.on_render(); CHECK(v.f.c.renderer.lines>major);
    }
}
}


namespace {
using namespace EditorCri;
struct DesignerSprites {
    AssetManager assets; DesignerViewportFixture viewport;
    DesignerSprites(){assets.initialize(&viewport.f.c.renderer);viewport.f.c.ctx.grid_settings.snap_enabled=false;}
    Sprite2D* sprite(uint64_t n,const char* path){return add_textured_sprite(*viewport.f.c.ctx.preview_realm,assets,n,path);}
    void render(){viewport.f.panel.on_render(); CHECK(viewport.f.c.renderer.begins==viewport.f.c.renderer.ends);}
    auto& draws(){return viewport.f.c.renderer.sprites;}
};
}
TEST_SUITE("EditorCRI009_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): v.draws()[0].texture==s->get_texture().
    TEST_CASE("CRI009 RealmDesignerPanel: textured sprite produces expected scaled model matrix") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].texture==s->get_texture()); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(.8)); CHECK(v.draws()[0].matrix[1][1]==doctest::Approx(.4));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): v.draws()[0].texture==b->get_texture().
    TEST_CASE("CRI009 RealmDesignerPanel: sorting layers control texture draw order") {
        DesignerSprites v; auto* a=v.sprite(21,"a.png"); auto* b=v.sprite(22,"b.png"); a->sorting_layer=7; b->sorting_layer=-2; v.render(); REQUIRE(v.draws().size()==2); CHECK(v.draws()[0].texture==b->get_texture()); CHECK(v.draws()[1].texture==a->get_texture());
    }

    // QA-006 teaching: Panel visibility, lock/focus and transient selection state gate frame interaction. Hidden/locked or unavailable preview paths must not retain a stale gizmo selection block.
    // Observable (CHECK): v.draws()[0].texture!=s->get_texture().
    TEST_CASE("CRI009 RealmDesignerPanel: hidden entity excludes textured sprite") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->get_owner()->set_visible(false); v.sprite(22,"b.png"); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].texture!=s->get_texture());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): s->get_owner()->is_visible().
    TEST_CASE("CRI009 RealmDesignerPanel: hidden component is excluded independently of entity") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->set_visibility(false); v.render(); CHECK(v.draws().empty()); CHECK(s->get_owner()->is_visible());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): s->get_texture()==nullptr.
    TEST_CASE("CRI009 RealmDesignerPanel: component with no texture is excluded") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->load_texture(&v.assets,""); CHECK(s->get_texture()==nullptr); v.render(); CHECK(v.draws().empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): v.draws()[0].matrix[0][0]==doctest::Approx(-.8).
    TEST_CASE("CRI009 RealmDesignerPanel: flip flags reverse local matrix axes") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->flip_h=true; s->flip_v=true; v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(-.8)); CHECK(v.draws()[0].matrix[1][1]==doctest::Approx(-.4));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): m[3][0]==doctest::Approx(5).
    TEST_CASE("CRI009 RealmDesignerPanel: sprite offset combines with entity position") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->get_owner()->get_transform()->set_position(3,4,5); s->offset=Vector2(2,-1); v.render(); REQUIRE(v.draws().size()==1); const auto& m=v.draws()[0].matrix; CHECK(m[3][0]==doctest::Approx(5)); CHECK(m[3][1]==doctest::Approx(3)); CHECK(m[3][2]==doctest::Approx(5));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): v.draws()[0].matrix[3][0]==doctest::Approx(.4).
    TEST_CASE("CRI009 RealmDesignerPanel: pivot shifts local geometry before translation") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->pivot=Vector2(0,1); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[3][0]==doctest::Approx(.4)); CHECK(v.draws()[0].matrix[3][1]==doctest::Approx(-.2));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): v.draws()[0].matrix[0][1]==doctest::Approx(.8).
    TEST_CASE("CRI009 RealmDesignerPanel: local rotation and tint reach renderer") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->local_rotation=90; s->color=Color(.2f,.3f,.4f,.5f); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][1]==doctest::Approx(.8)); CHECK(v.draws()[0].matrix[1][0]==doctest::Approx(-.4)); CHECK(v.draws()[0].color==s->color);
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): v.draws()[0].matrix[0][0]==doctest::Approx(1.6).
    TEST_CASE("CRI009 RealmDesignerPanel: entity scale only applied when full entity transform requested") {
        DesignerSprites v; auto* s=v.sprite(21,"a.png"); s->get_owner()->get_transform()->set_scale(2,3,1); s->use_entity_rotation=true; v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(1.6)); CHECK(v.draws()[0].matrix[1][1]==doctest::Approx(1.2)); v.draws().clear(); s->use_entity_rotation=false; v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(.8));
    }
}

namespace {
using namespace EditorCri;
struct PickingFixture {
    DesignerViewportFixture v;
    PickingFixture() {
        v.camera.set_2D_mode(false);
        v.camera.get_transform()->set_position(0,0,10);
        v.camera.get_transform()->set_rotation(0,0,0);
        v.camera.set_viewport_size(400,400);
        v.camera.set_orthographic_size(10);
    }
    void add(uint64_t n,float x,float y,float z,bool collider=true,uint64_t parent=0) {
        auto a=entity(n,"Pick");
        a.parent_id=id(parent);
        auto t=element("Transform",1000+n,"{position: {x: 0,y: 0,z: 0}, rotation: {x: 0,y: 0,z: 0}, scale: {x: 1,y: 1,z: 1}}");
        t.owner_id=a.id;t.data["position"]["x"]=x;t.data["position"]["y"]=y;t.data["position"]["z"]=z;a.elements.push_back(t);
        if(collider){auto c=element("BoxCollider",2000+n,"{size: {x: 2,y: 2,z: 2}}");c.owner_id=a.id;a.elements.push_back(c);}
        if(parent)v.f.c.ctx.editor_realm_manager->add_child_entity(a);else v.f.c.ctx.editor_realm_manager->add_entity(a);
        auto* live=v.f.c.ctx.preview_realm->create_entity(id(n),"Pick");live->get_transform()->set_position(x,y,z);
    }
    void pick(ProjectionMode mode,float x=200,float y=200,bool twice=false) {
        v.camera.set_projection_mode(mode);
        v.f.panel.pick_at_for_testing(ImVec2(x,y),ImVec2(0,0),ImVec2(400,400),twice);
    }
    SimpleGuid selected(){return v.f.c.ctx.selected_entity_id;}
};
}
TEST_SUITE("EditorCRI011_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.selected()==id(11).
    TEST_CASE("CRI011 RealmDesignerPanel: orthographic central collider selects authored entity") {
        PickingFixture f; f.add(11,0,0,0); f.pick(ProjectionMode::Orthographic); CHECK(f.selected()==id(11)); CHECK(f.v.f.c.ctx.selected_entity==f.v.f.live(11));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK_FALSE): f.selected().is_valid().
    TEST_CASE("CRI011 RealmDesignerPanel: orthographic miss clears selection") {
        PickingFixture f; f.add(11,0,0,0); f.v.f.c.ctx.selected_entity_id=id(11); f.pick(ProjectionMode::Orthographic,390,390); CHECK_FALSE(f.selected().is_valid()); CHECK(f.v.f.c.ctx.selected_entity==nullptr);
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.selected()==id(12).
    TEST_CASE("CRI011 RealmDesignerPanel: orthographic overlapping colliders select closest depth") {
        PickingFixture f; f.add(11,0,0,-2); f.add(12,0,0,2); f.pick(ProjectionMode::Orthographic); CHECK(f.selected()==id(12));
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK): f.selected()==id(11).
    TEST_CASE("CRI011 RealmDesignerPanel: perspective central ray selects authored collider") {
        PickingFixture f; f.add(11,0,0,0); f.pick(ProjectionMode::Perspective); CHECK(f.selected()==id(11));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): f.selected().is_valid().
    TEST_CASE("CRI011 RealmDesignerPanel: perspective ray misses off-axis collider") {
        PickingFixture f; f.add(11,100,0,0); f.pick(ProjectionMode::Perspective); CHECK_FALSE(f.selected().is_valid());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.selected()==id(12).
    TEST_CASE("CRI011 RealmDesignerPanel: perspective overlap selects closest hit") {
        PickingFixture f; f.add(11,0,0,-2); f.add(12,0,0,2); f.pick(ProjectionMode::Perspective); CHECK(f.selected()==id(12));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK_FALSE): f.selected().is_valid().
    TEST_CASE("CRI011 RealmDesignerPanel: collider-free entity is not selected by either projection") {
        PickingFixture f; f.add(11,0,0,0,false); f.pick(ProjectionMode::Perspective); CHECK_FALSE(f.selected().is_valid()); f.pick(ProjectionMode::Orthographic); CHECK_FALSE(f.selected().is_valid());
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK): f.selected()==id(12).
    TEST_CASE("CRI011 RealmDesignerPanel: parent transform contributes to child's pick location") {
        PickingFixture f; f.add(11,3,0,0,false); f.add(12,-3,0,0,true,11); f.pick(ProjectionMode::Orthographic); CHECK(f.selected()==id(12));
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK): f.selected()==id(11).
    TEST_CASE("CRI011 RealmDesignerPanel: double click focuses selected live transform") {
        PickingFixture f; f.add(11,0,0,0); f.pick(ProjectionMode::Orthographic,200,200,true); CHECK(f.selected()==id(11)); CHECK(glm::length(f.v.camera.get_transform()->get_position().to_glm())==doctest::Approx(3));
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): f.selected()==id(77).
    TEST_CASE("CRI011 RealmDesignerPanel: invalid viewport and uninitialized panel do not change selection") {
        PickingFixture f; f.v.f.c.ctx.selected_entity_id=id(77); f.v.f.panel.pick_at_for_testing(ImVec2(0,0),ImVec2(0,0),ImVec2(0,0)); CHECK(f.selected()==id(77)); RealmDesignerPanel p; CHECK_NOTHROW(p.pick_at_for_testing(ImVec2(1,1),ImVec2(0,0),ImVec2(10,10)));
    }
}

#include <glm/gtc/matrix_transform.hpp>
namespace {
using namespace EditorCri;
struct GizmoFixture {
    PickingFixture pick;
    DesignerViewportFixture& v=pick.v;
    struct Listener:IEventListener {
        std::map<std::string,PropertyValue> values;SimpleGuid owner=SimpleGuid::invalid(),component=SimpleGuid::invalid();
        void on_event(IEvent& e) override {if(e.get_event_type()!=EventType::EditorPropertyValueChanged)return;auto& change=static_cast<PropertyValueChangedEvent&>(e);values[change.property_name]=change.new_value;owner=change.entity_id;component=change.element_id;}
    } listener;
    GizmoFixture(){auto a=entity(11,"Gizmo");auto t=element("Transform",1011,"{position: {x: 0,y: 0,z: 0}, rotation: {x: 0,y: 0,z: 0}, scale: {x: 1,y: 1,z: 1}}");t.owner_id=a.id;a.elements.push_back(t);v.f.c.ctx.editor_realm_manager->add_entity(a);v.f.c.events.process_queue();REQUIRE(v.f.live(11));REQUIRE(v.f.live(11)->get_transform());v.f.c.ctx.selected_entity_id=id(11);v.f.c.events.subscribe(EventCategory::Editor,&listener);}
    Transform* transform(){return v.f.live(11)->get_transform();}
    void apply(float x,float y,float z){v.f.panel.apply_gizmo_matrix_for_testing(glm::translate(glm::mat4(1),glm::vec3(x,y,z)));}
};
}
TEST_SUITE("EditorCRI013_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): p.x==doctest::Approx(3).
    TEST_CASE("CRI013 RealmDesignerPanel: gizmo translation applies live world coordinates") {
        GizmoFixture f;f.apply(3,4,5);auto p=f.transform()->get_world_position();CHECK(p.x==doctest::Approx(3));CHECK(p.y==doctest::Approx(4));CHECK(p.z==doctest::Approx(5));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): s.x==doctest::Approx(2).
    TEST_CASE("CRI013 RealmDesignerPanel: gizmo scale applies all world axes") {
        GizmoFixture f;auto m=glm::scale(glm::mat4(1),glm::vec3(2,3,4));f.v.f.panel.apply_gizmo_matrix_for_testing(m);auto s=f.transform()->get_world_scale();CHECK(s.x==doctest::Approx(2));CHECK(s.y==doctest::Approx(3));CHECK(s.z==doctest::Approx(4));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): actual[0][0]==doctest::Approx(m[0][0]).
    TEST_CASE("CRI013 RealmDesignerPanel: gizmo rotation changes live world basis") {
        GizmoFixture f;auto m=glm::rotate(glm::mat4(1),glm::radians(45.f),glm::vec3(0,0,1));f.v.f.panel.apply_gizmo_matrix_for_testing(m);auto actual=f.transform()->get_model_matrix();CHECK(actual[0][0]==doctest::Approx(m[0][0]));CHECK(actual[0][1]==doctest::Approx(m[0][1]));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): std::get<Vector3>(f.listener.values.at("position")).x==doctest::Approx(3).
    TEST_CASE("CRI013 RealmDesignerPanel: gizmo dispatches local transform property updates") {
        GizmoFixture f;f.apply(3,4,5);f.v.f.c.events.process_queue();REQUIRE(f.listener.values.size()==3);CHECK(std::get<Vector3>(f.listener.values.at("position")).x==doctest::Approx(3));CHECK(f.listener.values.count("rotation")==1);CHECK(f.listener.values.count("scale")==1);CHECK(f.listener.owner==id(11));CHECK(f.listener.component==id(1011));
    }

    // QA-006 teaching: Panel visibility, lock/focus and transient selection state gate frame interaction. Hidden/locked or unavailable preview paths must not retain a stale gizmo selection block.
    // Observable (CHECK): f.transform()->get_position()==Vector3(0,0,0).
    TEST_CASE("CRI013 RealmDesignerPanel: locked designer rejects manipulated matrix") {
        GizmoFixture f;f.v.f.panel.lock();f.apply(3,4,5);CHECK(f.transform()->get_position()==Vector3(0,0,0));CHECK(f.v.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.transform()->get_position()==Vector3(0,0,0).
    TEST_CASE("CRI013 RealmDesignerPanel: live data mode does not mutate authored preview") {
        GizmoFixture f;f.v.f.c.ctx.data_mode=EditorDataMode::Live;f.apply(3,4,5);CHECK(f.transform()->get_position()==Vector3(0,0,0));CHECK(f.v.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.transform()->get_position()==Vector3(0,0,0).
    TEST_CASE("CRI013 RealmDesignerPanel: missing selected identity produces no transform update") {
        GizmoFixture f;f.v.f.c.ctx.selected_entity_id=id(99);f.apply(3,4,5);CHECK(f.transform()->get_position()==Vector3(0,0,0));CHECK(f.v.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.transform()->get_position().x==doctest::Approx(3).
    TEST_CASE("CRI013 RealmDesignerPanel: missing authored transform suppresses property events") {
        GizmoFixture f;f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11))->elements.clear();f.apply(3,4,5);CHECK(f.transform()->get_position().x==doctest::Approx(3));CHECK(f.v.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(11)->get_parent()==nullptr.
    TEST_CASE("CRI013 RealmDesignerPanel: stale hierarchy event with absent entity does not assert") {
        DesignerFixture f;f.add(11);OnHierarchyChangedEvent event(id(99),id(11));CHECK_NOTHROW(f.panel.on_event(event));CHECK(f.live(11)->get_parent()==nullptr);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.live(12)->get_parent()==f.live(11).
    TEST_CASE("CRI013 RealmDesignerPanel: missing hierarchy target preserves current parent") {
        DesignerFixture f;f.add(11);f.add(12);f.live(12)->set_parent(f.live(11));OnHierarchyChangedEvent event(id(12),id(99));f.panel.on_event(event);CHECK(f.live(12)->get_parent()==f.live(11));
    }
}

#include "../fixtures/EditorEventFixtures.h"
namespace {
using namespace EditorCri;
bool contains_designer_texture(int n){auto* d=ImGui::GetDrawData();if(!d)return false;for(int i=0;i<d->CmdListsCount;++i)for(const auto& cmd:d->CmdLists[i]->CmdBuffer)if(cmd.GetTexID()==ImTextureID(n))return true;return false;}
struct ReloadFixture {
    DesignerSprites v;
    Sprite2D* sprite;
    EditorEventCapture<PropertyValueChangedEvent> capture;
    ReloadFixture():sprite(v.sprite(21,"old.png")){
        v.viewport.f.c.init.asset_manager=&v.assets;
        v.viewport.f.c.events.subscribe(EventCategory::Editor,&capture);
    }
    void change(const char* path,bool reload){PropertyValueChangedEvent e(id(21),sprite->get_id(),"Sprite2D","texture_path",std::string(path),reload);v.viewport.f.panel.on_event(e);}
};
}
TEST_SUITE("EditorCRI014_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): v.gui.current->StyleVarStack.Size==0.
    TEST_CASE("CRI014 RealmDesignerPanel: visible framebuffer is submitted as image in headless viewport") {
        DesignerViewportFixture v;v.f.c.renderer.framebuffer_texture=ImTextureID(77);v.frame();v.frame();CHECK(contains_designer_texture(77));CHECK(v.gui.current->StyleVarStack.Size==0);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK_FALSE): v.f.c.ctx.selected_entity_id.is_valid().
    TEST_CASE("CRI014 RealmDesignerPanel: locked viewport still submits framebuffer without selection") {
        DesignerViewportFixture v;v.f.c.renderer.framebuffer_texture=ImTextureID(77);v.f.panel.lock();v.frame();v.frame();CHECK(contains_designer_texture(77));CHECK(v.f.panel.is_locked());CHECK_FALSE(v.f.c.ctx.selected_entity_id.is_valid());
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK_FALSE): v.f.c.ctx.selected_entity_id.is_valid().
    TEST_CASE("CRI014 RealmDesignerPanel: live viewport presents framebuffer without authored selection") {
        DesignerViewportFixture v;v.f.c.ctx.data_mode=EditorDataMode::Live;v.f.c.renderer.framebuffer_texture=ImTextureID(77);v.frame();v.frame();CHECK(contains_designer_texture(77));CHECK_FALSE(v.f.c.ctx.selected_entity_id.is_valid());
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): v.f.c.renderer.begins==0.
    TEST_CASE("CRI014 RealmDesignerPanel: missing preview realm cannot start render pass") {
        DesignerViewportFixture v;v.f.c.ctx.preview_realm.reset();v.f.panel.on_render();CHECK(v.f.c.renderer.begins==0);CHECK(v.f.c.renderer.ends==0);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): v.f.c.renderer.begins==0.
    TEST_CASE("CRI014 RealmDesignerPanel: live mode without active realm cannot start render pass") {
        DesignerViewportFixture v;v.f.c.ctx.data_mode=EditorDataMode::Live;v.f.c.ctx.active_realm=nullptr;v.f.panel.on_render();CHECK(v.f.c.renderer.begins==0);CHECK(v.f.c.renderer.ends==0);
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.sprite->texture_path=="new.png".
    TEST_CASE("CRI014 RealmDesignerPanel: texture reload applies reflected path and reloads synthetic texture") {
        ReloadFixture f;f.change("new.png",true);CHECK(f.sprite->texture_path=="new.png");REQUIRE(f.sprite->get_texture());CHECK(f.sprite->get_texture_width()==80);CHECK(f.sprite->get_texture_height()==40);CHECK(f.v.viewport.f.c.renderer.texture_loads==2);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): e.entity_id==id(21).
    TEST_CASE("CRI014 RealmDesignerPanel: reload emits width and height derived property notifications") {
        ReloadFixture f;f.change("new.png",true);f.v.viewport.f.c.events.process_queue();REQUIRE(f.capture.count()==2);std::map<std::string,int> dims;for(size_t i=0;i<f.capture.count();++i){auto& e=f.capture.at(i);CHECK(e.entity_id==id(21));CHECK(e.element_id==f.sprite->get_id());dims[e.property_name]=std::get<int>(e.new_value);}CHECK(dims.at("width")==80);CHECK(dims.at("height")==40);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.sprite->texture_path=="new.png".
    TEST_CASE("CRI014 RealmDesignerPanel: nonreload property change does not reload texture or derive dimensions") {
        ReloadFixture f;f.change("new.png",false);CHECK(f.sprite->texture_path=="new.png");CHECK(f.v.viewport.f.c.renderer.texture_loads==1);CHECK(f.v.viewport.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.sprite->get_texture_width()==80.
    TEST_CASE("CRI014 RealmDesignerPanel: read-only derived width notification does not change live dimensions") {
        ReloadFixture f;PropertyValueChangedEvent e(id(21),f.sprite->get_id(),"Sprite2D","width",999);f.v.viewport.f.panel.on_event(e);CHECK(f.sprite->get_texture_width()==80);CHECK(f.v.viewport.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.sprite->get_texture()==nullptr.
    TEST_CASE("CRI014 RealmDesignerPanel: reload to empty texture clears live size and derived values") {
        ReloadFixture f;f.sprite->load_texture(&f.v.assets,"");f.change("",true);f.v.viewport.f.c.events.process_queue();CHECK(f.sprite->get_texture()==nullptr);REQUIRE(f.capture.count()==2);for(size_t i=0;i<f.capture.count();++i)CHECK(std::get<int>(f.capture.at(i).new_value)==0);
    }
}

namespace {
using namespace EditorCri;
struct DesignerHierarchyFixture {
    DesignerFixture f;
    TempRealm file;
    EditorEventCapture<PropertyValueChangedEvent> changes;
    DesignerHierarchyFixture() {
        f.c.ctx.editor_realm_manager->load_realm_from_file(file.write(
            "Entities: [{name: Root, id: 11, elements: {Transform: {id: 1011}}}, "
            "{name: Child, id: 12, parent: 11, elements: {Transform: {id: 1012}}}, "
            "{name: Grandchild, id: 13, parent: 12, elements: {Transform: {id: 1013}}}, "
            "{name: Target, id: 14, elements: {Transform: {id: 1014}}}, "
            "{name: Other, id: 15, elements: {Transform: {id: 1015}}}]"));
        OnEntityFamilyAddedEvent added(f.c.ctx.editor_realm_manager->get_realm());
        f.panel.on_event(added);
        REQUIRE(f.live(11));
        REQUIRE(f.live(12));
        REQUIRE(f.live(13));
        REQUIRE(f.live(14));
        REQUIRE(f.live(15));
        REQUIRE(f.live(12)->get_parent() == f.live(11));
        REQUIRE(f.live(13)->get_parent() == f.live(12));
        f.c.events.subscribe(EventCategory::Editor, &changes);
    }
    void move(uint64_t owner, uint64_t target) {
        OnHierarchyChangedEvent event(id(owner), id(target));
        f.panel.on_event(event);
    }
    void drain() { f.c.events.process_queue(); }
    void check_properties(uint64_t owner) {
        std::map<std::string, Vector3> values;
        for (size_t i = 0; i < changes.count(); ++i) {
            auto& e = changes.at(i);
            if (e.entity_id != id(owner)) continue;
            CHECK(e.element_id == id(1000 + owner));
            CHECK(e.element_type_name == "Transform");
            REQUIRE(std::holds_alternative<Vector3>(e.new_value));
            values.emplace(e.property_name, std::get<Vector3>(e.new_value));
        }
        REQUIRE(values.size() == 3);
        auto* t = f.live(owner)->get_transform();
        REQUIRE(t);
        CHECK(values.at("position") == t->get_position());
        CHECK(values.at("rotation") == t->get_rotation());
        CHECK(values.at("scale") == t->get_scale());
    }
};
}
TEST_SUITE("EditorCRI016_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): x.f.live(11)->get_parent() == x.f.live(14).
    TEST_CASE("CRI016 RealmDesignerPanel: moving authored root preserves live descendant chain") {
        DesignerHierarchyFixture x;
        x.move(11, 14);
        CHECK(x.f.live(11)->get_parent() == x.f.live(14));
        CHECK(x.f.live(12)->get_parent() == x.f.live(11));
        CHECK(x.f.live(13)->get_parent() == x.f.live(12));
        CHECK(x.f.live(15)->get_parent() == nullptr);
        x.drain();
        REQUIRE(x.changes.count() == 9);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (check_properties): 11.
    TEST_CASE("CRI016 RealmDesignerPanel: moved root publishes all local transform properties") {
        DesignerHierarchyFixture x;
        x.f.live(11)->get_transform()->set_position(2, 3, 4);
        x.f.live(14)->get_transform()->set_position(5, 6, 7);
        x.move(11, 14);
        x.drain();
        x.check_properties(11);
        x.check_properties(12);
        x.check_properties(13);
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): x.f.live(12)->get_parent() == x.f.live(14).
    TEST_CASE("CRI016 RealmDesignerPanel: reparenting child publishes only its subtree") {
        DesignerHierarchyFixture x;
        x.move(12, 14);
        x.drain();
        REQUIRE(x.changes.count() == 6);
        x.check_properties(12);
        x.check_properties(13);
        CHECK(x.f.live(12)->get_parent() == x.f.live(14));
        CHECK(x.f.live(11)->get_parent() == nullptr);
        for (size_t i = 0; i < x.changes.count(); ++i)
            CHECK(x.changes.at(i).entity_id != id(11));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): x.f.live(12)->get_parent() == nullptr.
    TEST_CASE("CRI016 RealmDesignerPanel: releasing child publishes subtree transforms") {
        DesignerHierarchyFixture x;
        x.move(12, 0);
        x.drain();
        REQUIRE(x.changes.count() == 6);
        CHECK(x.f.live(12)->get_parent() == nullptr);
        CHECK(x.f.live(13)->get_parent() == x.f.live(12));
        x.check_properties(12);
        x.check_properties(13);
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): x.changes.at(i).entity_id != id(12).
    TEST_CASE("CRI016 RealmDesignerPanel: absent authored transform does not suppress descendant synchronization") {
        DesignerHierarchyFixture x;
        auto* child = x.f.c.ctx.editor_realm_manager->get_archetype(id(12));
        REQUIRE(child);
        child->elements.clear();
        x.move(11, 14);
        x.drain();
        REQUIRE(x.changes.count() == 6);
        x.check_properties(11);
        x.check_properties(13);
        for (size_t i = 0; i < x.changes.count(); ++i)
            CHECK(x.changes.at(i).entity_id != id(12));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): x.f.live(16)->get_parent() == x.f.live(13).
    TEST_CASE("CRI016 RealmDesignerPanel: live only descendants do not publish nonexistent authored components") {
        DesignerHierarchyFixture x;
        x.f.add(16);
        REQUIRE(x.f.live(16));
        x.f.live(16)->set_parent(x.f.live(13));
        x.move(11, 14);
        x.drain();
        REQUIRE(x.changes.count() == 9);
        CHECK(x.f.live(16)->get_parent() == x.f.live(13));
        for (size_t i = 0; i < x.changes.count(); ++i)
            CHECK(x.changes.at(i).entity_id != id(16));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): x.f.live(11)->get_parent() == nullptr.
    TEST_CASE("CRI016 RealmDesignerPanel: descendant target cannot cause preview cycle") {
        DesignerHierarchyFixture x;
        x.move(11, 13);
        CHECK(x.f.live(11)->get_parent() == nullptr);
        CHECK(x.f.live(12)->get_parent() == x.f.live(11));
        CHECK(x.f.live(13)->get_parent() == x.f.live(12));
        CHECK(x.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): x.f.live(11)->get_parent() == nullptr.
    TEST_CASE("CRI016 RealmDesignerPanel: live mode ignores authored hierarchy notification") {
        DesignerHierarchyFixture x;
        x.f.c.ctx.data_mode = EditorDataMode::Live;
        x.move(11, 14);
        CHECK(x.f.live(11)->get_parent() == nullptr);
        CHECK(x.f.live(12)->get_parent() == x.f.live(11));
        CHECK(x.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): x.f.live(11)->get_parent() == nullptr.
    TEST_CASE("CRI016 RealmDesignerPanel: missing model service prevents preview reparent") {
        DesignerHierarchyFixture x;
        auto manager = std::move(x.f.c.ctx.editor_realm_manager);
        x.move(11, 14);
        x.f.c.ctx.editor_realm_manager = std::move(manager);
        CHECK(x.f.live(11)->get_parent() == nullptr);
        CHECK(x.f.c.events.is_queue_empty());
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): x.f.live(11)->get_parent() == nullptr.
    TEST_CASE("CRI016 RealmDesignerPanel: missing event service prevents unsynchronized preview reparent") {
        DesignerHierarchyFixture x;
        x.f.c.ctx.event_manager = nullptr;
        x.move(11, 14);
        x.f.c.ctx.event_manager = &x.f.c.events;
        CHECK(x.f.live(11)->get_parent() == nullptr);
        CHECK(x.f.c.events.is_queue_empty());
    }
}

namespace {
using namespace EditorCri;
struct ColliderDrawFixture {
    DesignerViewportFixture v;
    ColliderDrawFixture() { v.f.c.ctx.grid_settings.snap_enabled = false; }
    Entity* add(uint64_t n) {
        auto* e = v.f.c.ctx.preview_realm->create_entity(id(n), "Collider");
        REQUIRE(e);
        auto* c = e->get_element<BoxCollider>();
        REQUIRE(c);
        c->set_visibility(true);
        c->set_size(Vector3(2, 4, 6));
        return e;
    }
    void render() {
        v.f.panel.on_render();
        CHECK(v.f.c.renderer.begins == v.f.c.renderer.ends);
    }
    auto& boxes() { return v.f.c.renderer.wire_boxes; }
};
}
TEST_SUITE("EditorCRI017_RealmDesignerPanel") {
    using namespace EditorCri;

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): (calls == std::vector<int>{1, 2}).
    TEST_CASE("CRI017 RealmDesignerPanel: sync callback enqueues work for the next GUI frame") {
        DesignerViewportFixture v;
        std::vector<int> calls;
        v.f.c.ctx.sync_queue.push_back([&] {
            calls.push_back(1);
            v.f.c.ctx.sync_queue.push_back([&] { calls.push_back(3); });
        });
        v.f.c.ctx.sync_queue.push_back([&] { calls.push_back(2); });
        v.frame();
        CHECK((calls == std::vector<int>{1, 2}));
        REQUIRE(v.f.c.ctx.sync_queue.size() == 1);
        v.frame();
        CHECK((calls == std::vector<int>{1, 2, 3}));
        CHECK(v.f.c.ctx.sync_queue.empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): calls == 0.
    TEST_CASE("CRI017 RealmDesignerPanel: sync callback can append a large next-frame batch") {
        DesignerViewportFixture v;
        int calls = 0;
        v.f.c.ctx.sync_queue.push_back([&] {
            for (int i = 0; i < 64; ++i)
                v.f.c.ctx.sync_queue.push_back([&] { ++calls; });
        });
        v.frame();
        CHECK(calls == 0);
        REQUIRE(v.f.c.ctx.sync_queue.size() == 64);
        v.frame();
        CHECK(calls == 64);
        CHECK(v.f.c.ctx.sync_queue.empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): calls == 1.
    TEST_CASE("CRI017 RealmDesignerPanel: clearing newly queued sync work preserves current batch") {
        DesignerViewportFixture v;
        int calls = 0;
        v.f.c.ctx.sync_queue.push_back([&] {
            v.f.c.ctx.sync_queue.push_back([&] { calls += 100; });
            v.f.c.ctx.sync_queue.clear();
        });
        v.f.c.ctx.sync_queue.push_back([&] { ++calls; });
        v.frame();
        CHECK(calls == 1);
        v.frame();
        CHECK(calls == 1);
        CHECK(v.f.c.ctx.sync_queue.empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): calls == 1.
    TEST_CASE("CRI017 RealmDesignerPanel: nested sync waits while data mode is live") {
        DesignerViewportFixture v;
        int calls = 0;
        v.f.c.ctx.sync_queue.push_back([&] {
            ++calls;
            v.f.c.ctx.sync_queue.push_back([&] { ++calls; });
        });
        v.frame();
        REQUIRE(calls == 1);
        v.f.c.ctx.data_mode = EditorDataMode::Live;
        v.frame();
        CHECK(calls == 1);
        REQUIRE(v.f.c.ctx.sync_queue.size() == 1);
        v.f.c.ctx.data_mode = EditorDataMode::Yaml;
        v.frame();
        CHECK(calls == 2);
        CHECK(v.f.c.ctx.sync_queue.empty());
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): b.matrix[0][0] == doctest::Approx(2).
    TEST_CASE("CRI017 RealmDesignerPanel: visible collider submits full size and green debug color") {
        ColliderDrawFixture f;
        f.add(21);
        f.render();
        REQUIRE(f.boxes().size() == 1);
        const auto& b = f.boxes()[0];
        CHECK(b.matrix[0][0] == doctest::Approx(2));
        CHECK(b.matrix[1][1] == doctest::Approx(4));
        CHECK(b.matrix[2][2] == doctest::Approx(6));
        CHECK(b.color == Color(0, 1, 0, 1));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): m[0][0] == doctest::Approx(4).
    TEST_CASE("CRI017 RealmDesignerPanel: collider box composes world translation and scale") {
        ColliderDrawFixture f;
        auto* t = f.add(21)->get_transform();
        REQUIRE(t);
        t->set_position(3, 4, 5);
        t->set_scale(2, 3, 4);
        f.render();
        REQUIRE(f.boxes().size() == 1);
        const auto& m = f.boxes()[0].matrix;
        CHECK(m[0][0] == doctest::Approx(4));
        CHECK(m[1][1] == doctest::Approx(12));
        CHECK(m[2][2] == doctest::Approx(24));
        CHECK(m[3][0] == doctest::Approx(3));
        CHECK(m[3][1] == doctest::Approx(4));
        CHECK(m[3][2] == doctest::Approx(5));
    }

    // QA-006 teaching: Panel visibility, lock/focus and transient selection state gate frame interaction. Hidden/locked or unavailable preview paths must not retain a stale gizmo selection block.
    // Observable (CHECK): f.boxes()[0].matrix[3][0] == doctest::Approx(7).
    TEST_CASE("CRI017 RealmDesignerPanel: hidden collider is excluded from debug drawing") {
        ColliderDrawFixture f;
        f.add(21)->get_element<BoxCollider>()->set_visibility(false);
        f.add(22)->get_transform()->set_position(7, 0, 0);
        f.render();
        REQUIRE(f.boxes().size() == 1);
        CHECK(f.boxes()[0].matrix[3][0] == doctest::Approx(7));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.boxes()[0].matrix[3][0] == doctest::Approx(8).
    TEST_CASE("CRI017 RealmDesignerPanel: purged preview entity submits no collider box") {
        ColliderDrawFixture f;
        f.add(21)->simple_purge();
        f.add(22)->get_transform()->set_position(8, 0, 0);
        f.render();
        REQUIRE(f.boxes().size() == 1);
        CHECK(f.boxes()[0].matrix[3][0] == doctest::Approx(8));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.v.f.c.renderer.begins == 1.
    TEST_CASE("CRI017 RealmDesignerPanel: live mode does not draw authored preview collider boxes") {
        ColliderDrawFixture f;
        f.add(21);
        Realm live("Live");
        f.v.f.c.ctx.active_realm = &live;
        f.v.f.c.ctx.data_mode = EditorDataMode::Live;
        f.render();
        CHECK(f.boxes().empty());
        CHECK(f.v.f.c.renderer.begins == 1);
        f.v.f.c.ctx.active_realm = nullptr;
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.boxes()[0].matrix[0][0] == doctest::Approx(1).
    TEST_CASE("CRI017 RealmDesignerPanel: collider debug drawing uses updated live size on next render") {
        ColliderDrawFixture f;
        auto* c = f.add(21)->get_element<BoxCollider>();
        f.render();
        REQUIRE(f.boxes().size() == 1);
        f.boxes().clear();
        c->set_size(Vector3(1, 3, 5));
        f.render();
        REQUIRE(f.boxes().size() == 1);
        CHECK(f.boxes()[0].matrix[0][0] == doctest::Approx(1));
        CHECK(f.boxes()[0].matrix[1][1] == doctest::Approx(3));
        CHECK(f.boxes()[0].matrix[2][2] == doctest::Approx(5));
    }
}

#include <Editor/events/EntitySelectedEvent.h>
namespace {
using namespace EditorCri;
struct DesignerInputFixture : PickingFixture {
    const bool previous_block = EntitySelectedEvent::block_selection;
    DesignerInputFixture() {
        v.camera.set_projection_mode(ProjectionMode::Orthographic);
        v.f.c.renderer.framebuffer_texture = ImTextureID(77);
        EntitySelectedEvent::block_selection = false;
    }
    ~DesignerInputFixture() { EntitySelectedEvent::block_selection = previous_block; }
    void show() {
        v.frame(); v.frame();
        auto* w = ImGui::FindWindowByName("Realm Designer");
        REQUIRE(w);
        ImGui::FocusWindow(w);
        v.frame();
        REQUIRE(contains_designer_texture(77));
    }
    void focus_key() {
        ImGui::GetIO().AddKeyEvent(ImGuiKey_F, true);
        v.frame();
        ImGui::GetIO().AddKeyEvent(ImGuiKey_F, false);
        v.frame();
    }
    glm::vec3 position() { return v.camera.get_transform()->get_position().to_glm(); }
    void select(uint64_t n) { v.f.c.ctx.selected_entity_id = id(n); }
    void hover_image() {
        auto* w = ImGui::FindWindowByName("Realm Designer");
        REQUIRE(w);
        const auto size = v.f.panel.get_viewport_size();
        auto p = w->DC.CursorMaxPos;
        ImGui::GetIO().AddMousePosEvent(p.x - size.x * .5f, p.y - size.y * .5f);
        v.frame();
        REQUIRE(v.gui.current->HoveredWindow == w);
    }
};
}
TEST_SUITE("EditorCRI018_RealmDesignerPanel") {
    using namespace EditorCri;

    // QA-006 teaching: Panel visibility, lock/focus and transient selection state gate frame interaction. Hidden/locked or unavailable preview paths must not retain a stale gizmo selection block.
    // Observable (CHECK): glm::length(f.position() - target) == doctest::Approx(3).
    TEST_CASE("CRI018 RealmDesignerPanel: actual focus shortcut places camera three units from selected preview entity") {
        DesignerInputFixture f;
        f.add(11, 2, 3, 0);
        f.select(11);
        f.show();
        f.focus_key();
        auto target = f.v.f.live(11)->get_transform()->get_world_position().to_glm();
        CHECK(glm::length(f.position() - target) == doctest::Approx(3));
        CHECK(f.selected() == id(11));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.position() == before.
    TEST_CASE("CRI018 RealmDesignerPanel: focus shortcut suppressed while editing a property") {
        DesignerInputFixture f;
        f.add(11, 2, 3, 0);
        f.select(11);
        f.v.f.c.ctx.is_editing_property = true;
        f.show();
        const auto before = f.position();
        f.focus_key();
        CHECK(f.position() == before);
    }

    // QA-006 teaching: Panel visibility, lock/focus and transient selection state gate frame interaction. Hidden/locked or unavailable preview paths must not retain a stale gizmo selection block.
    // Observable (CHECK): f.position() == before.
    TEST_CASE("CRI018 RealmDesignerPanel: focus shortcut suppressed while locked") {
        DesignerInputFixture f;
        f.add(11, 2, 3, 0);
        f.select(11);
        f.v.f.panel.lock();
        f.show();
        const auto before = f.position();
        f.focus_key();
        CHECK(f.position() == before);
    }

    // QA-006 teaching: Panel visibility, lock/focus and transient selection state gate frame interaction. Hidden/locked or unavailable preview paths must not retain a stale gizmo selection block.
    // Observable (CHECK): f.position() == before.
    TEST_CASE("CRI018 RealmDesignerPanel: focus shortcut with missing selected preview leaves camera intact") {
        DesignerInputFixture f;
        f.v.f.c.ctx.editor_realm_manager->add_entity(entity(11, "Missing preview"));
        f.select(11);
        f.show();
        const auto before = f.position();
        f.focus_key();
        CHECK(f.position() == before);
        CHECK(f.selected() == id(11));
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK): f.selected() == id(11).
    TEST_CASE("CRI018 RealmDesignerPanel: actual viewport left click picks central authored collider") {
        DesignerInputFixture f;
        f.add(11, 0, 0, 0);
        f.show();
        f.hover_image();
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        f.v.frame();
        CHECK(f.selected() == id(11));
        CHECK(f.v.f.c.ctx.selected_entity == f.v.f.live(11));
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        f.v.frame();
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): EntitySelectedEvent::block_selection.
    TEST_CASE("CRI018 RealmDesignerPanel: locked viewport releases previous gizmo selection block") {
        DesignerInputFixture f;
        f.v.f.panel.lock();
        EntitySelectedEvent::block_selection = true;
        f.v.frame();
        CHECK_FALSE(EntitySelectedEvent::block_selection);
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): EntitySelectedEvent::block_selection.
    TEST_CASE("CRI018 RealmDesignerPanel: hidden viewport releases previous gizmo selection block") {
        DesignerInputFixture f;
        f.v.f.panel.set_visibility(false);
        EntitySelectedEvent::block_selection = true;
        f.v.frame();
        CHECK_FALSE(EntitySelectedEvent::block_selection);
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): EntitySelectedEvent::block_selection.
    TEST_CASE("CRI018 RealmDesignerPanel: missing selected archetype releases previous gizmo selection block") {
        DesignerInputFixture f;
        f.select(99);
        EntitySelectedEvent::block_selection = true;
        f.v.frame();
        CHECK_FALSE(EntitySelectedEvent::block_selection);
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): EntitySelectedEvent::block_selection.
    TEST_CASE("CRI018 RealmDesignerPanel: missing framebuffer texture releases previous gizmo selection block") {
        DesignerInputFixture f;
        f.v.f.c.renderer.framebuffer_texture = 0;
        EntitySelectedEvent::block_selection = true;
        f.v.frame();
        CHECK_FALSE(EntitySelectedEvent::block_selection);
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): EntitySelectedEvent::block_selection.
    TEST_CASE("CRI018 RealmDesignerPanel: live mode releases authored gizmo selection block") {
        DesignerInputFixture f;
        f.v.f.c.ctx.data_mode = EditorDataMode::Live;
        EntitySelectedEvent::block_selection = true;
        f.v.frame();
        CHECK_FALSE(EntitySelectedEvent::block_selection);
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.selected() == id(11).
    TEST_CASE("CRI018 RealmDesignerPanel: orthographic collider without transform uses identity placement") {
        PickingFixture f;
        f.add(11, 0, 0, 0);
        auto* a = f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(a);
        a->elements.erase(a->elements.begin());
        f.pick(ProjectionMode::Orthographic);
        CHECK(f.selected() == id(11));
    }

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK_FALSE): f.selected().is_valid().
    TEST_CASE("CRI018 RealmDesignerPanel: perspective collider without transform is skipped") {
        PickingFixture f;
        f.add(11, 0, 0, 0);
        auto* a = f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(a);
        a->elements.erase(a->elements.begin());
        f.pick(ProjectionMode::Perspective);
        CHECK_FALSE(f.selected().is_valid());
    }
}

namespace {
using namespace EditorCri;
void activate_designer_lock(DesignerInputFixture& f) {
    auto* window = ImGui::FindWindowByName("Realm Designer");
    REQUIRE(window);
    ImGui::ActivateItemByID(window->GetID("##PanelLockBtn"));
    f.v.frame();
}
}
TEST_SUITE("EditorCRI018_RealmDesignerToolbar") {
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK_FALSE): f.v.f.panel.is_locked().
    TEST_CASE("CRI018 RealmDesignerPanel: actual toolbar lock button locks viewport") {
        DesignerInputFixture f;
        f.show();
        CHECK_FALSE(f.v.f.panel.is_locked());
        activate_designer_lock(f);
        CHECK(f.v.f.panel.is_locked());
        CHECK(f.v.f.panel.get_visibility());
    }
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK_FALSE): f.v.f.panel.is_locked().
    TEST_CASE("CRI018 RealmDesignerPanel: actual toolbar lock button unlocks viewport") {
        DesignerInputFixture f;
        f.v.f.panel.lock();
        f.show();
        CHECK(f.v.f.panel.is_locked());
        activate_designer_lock(f);
        CHECK_FALSE(f.v.f.panel.is_locked());
        CHECK(f.v.f.panel.get_visibility());
    }
}

#include <ImGuizmo/ImGuizmo.h>
namespace {
struct DesignerToolbarFixture : DesignerInputFixture {
    void activate(const char* label) {
        auto* w=ImGui::FindWindowByName("Realm Designer");
        REQUIRE(w);
        ImGui::ActivateItemByID(w->GetID(label));
        v.frame();
    }
    int operation() const { return v.f.panel.get_gizmo_operation_for_testing(); }
    void shortcut(ImGuiKey key) {
        ImGui::GetIO().AddKeyEvent(key,true);v.frame();
        ImGui::GetIO().AddKeyEvent(key,false);v.frame();
    }
};
}
TEST_SUITE("EditorCRI022_RealmDesignerPanel") {
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): f.v.f.panel.is_locked().
    TEST_CASE("CRI022 RealmDesignerPanel: actual Rotate radio button selects rotation gizmo") {
        DesignerToolbarFixture f;f.show();
        REQUIRE(f.operation()==ImGuizmo::TRANSLATE);
        f.activate("Rotate");
        CHECK(f.operation()==ImGuizmo::ROTATE);
        CHECK_FALSE(f.v.f.panel.is_locked());
    }
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): f.operation()==ImGuizmo::SCALE.
    TEST_CASE("CRI022 RealmDesignerPanel: actual Scale radio button selects scale gizmo") {
        DesignerToolbarFixture f;f.show();
        f.activate("Scale");
        CHECK(f.operation()==ImGuizmo::SCALE);
    }
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): f.operation()==ImGuizmo::TRANSLATE.
    TEST_CASE("CRI022 RealmDesignerPanel: actual Translate radio button restores translation gizmo") {
        DesignerToolbarFixture f;f.show();
        f.activate("Rotate");REQUIRE(f.operation()==ImGuizmo::ROTATE);
        f.activate("Translate");
        CHECK(f.operation()==ImGuizmo::TRANSLATE);
    }
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): f.operation()==ImGuizmo::ROTATE.
    TEST_CASE("CRI022 RealmDesignerPanel: hovered viewport keyboard shortcuts select all three operations") {
        DesignerToolbarFixture f;f.show();f.hover_image();
        f.shortcut(ImGuiKey_E);CHECK(f.operation()==ImGuizmo::ROTATE);
        f.shortcut(ImGuiKey_R);CHECK(f.operation()==ImGuizmo::SCALE);
        f.shortcut(ImGuiKey_W);CHECK(f.operation()==ImGuizmo::TRANSLATE);
    }
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): f.operation()==ImGuizmo::TRANSLATE.
    TEST_CASE("CRI022 RealmDesignerPanel: keyboard shortcuts cannot change gizmo while editing property") {
        DesignerToolbarFixture f;f.show();f.hover_image();
        f.v.f.c.ctx.is_editing_property=true;
        f.shortcut(ImGuiKey_E);CHECK(f.operation()==ImGuizmo::TRANSLATE);
    }
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): f.operation()==ImGuizmo::TRANSLATE.
    TEST_CASE("CRI022 RealmDesignerPanel: locked viewport rejects gizmo keyboard shortcut") {
        DesignerToolbarFixture f;f.show();f.hover_image();
        f.v.f.panel.lock();
        f.shortcut(ImGuiKey_R);CHECK(f.operation()==ImGuizmo::TRANSLATE);
    }
}

namespace {
using namespace EditorCri;
struct ActualGizmoFixture : DesignerInputFixture {
    GizmoFixture::Listener listener;
    ActualGizmoFixture() {
        v.f.panel.reset_gizmo_for_testing();
        // Let the real root-added event instantiate the preview exactly once.
        auto a=entity(11,"Gizmo");
        auto t=element("Transform",1011,"{position: {x: 0,y: 0,z: 0}, rotation: {x: 0,y: 0,z: 0}, scale: {x: 1,y: 1,z: 1}}");
        t.owner_id=a.id;
        a.elements.push_back(t);
        v.f.c.ctx.editor_realm_manager->add_entity(a);
        v.f.c.events.process_queue();
        REQUIRE(v.f.live(11));
        REQUIRE(v.f.live(11)->get_transform());
        REQUIRE(v.f.c.ctx.preview_realm->get_entities().size()==1);
        select(11);
        v.f.c.events.subscribe(EventCategory::Editor,&listener);
    }
    ~ActualGizmoFixture() {
        v.f.panel.reset_gizmo_for_testing();
    }
    void frame() {
        v.gui.frame([&]{
            v.f.panel.begin_gizmo_frame_for_testing();
            ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(600,400),ImGuiCond_Always);
            v.f.panel.on_gui_update();
        });
    }
    void show_gizmo() {
        frame();frame();
        auto* window=ImGui::FindWindowByName("Realm Designer");
        REQUIRE(window);
        ImGui::FocusWindow(window);
        frame();
        REQUIRE(contains_designer_texture(77));
    }
    ImVec2 center() {
        // Recover the actual submitted framebuffer quad rather than infer its
        // bounds from the window's cursor extents (which include other items).
        auto* data=ImGui::GetDrawData();
        REQUIRE(data);
        ImVec2 lo(FLT_MAX,FLT_MAX), hi(-FLT_MAX,-FLT_MAX);
        bool found=false;
        for(int i=0;i<data->CmdListsCount;++i) {
            const auto* list=data->CmdLists[i];
            for(const auto& cmd:list->CmdBuffer) {
                if(cmd.GetTexID()!=ImTextureID(77)) continue;
                for(unsigned int j=0;j<cmd.ElemCount;++j) {
                    const auto index=cmd.VtxOffset+list->IdxBuffer[cmd.IdxOffset+j];
                    const auto pos=list->VtxBuffer[index].pos;
                    lo.x=ImMin(lo.x,pos.x);lo.y=ImMin(lo.y,pos.y);
                    hi.x=ImMax(hi.x,pos.x);hi.y=ImMax(hi.y,pos.y);
                    found=true;
                }
            }
        }
        REQUIRE(found);
        REQUIRE(hi.x>lo.x);
        REQUIRE(hi.y>lo.y);
        const auto clip=v.camera.get_projection_matrix()*v.camera.get_view_matrix()
            *v.f.live(11)->get_transform()->get_model_matrix()*glm::vec4(0,0,0,1);
        REQUIRE(std::abs(clip.w)>0.0001f);
        const auto ndc=glm::vec3(clip)/clip.w;
        REQUIRE(ndc.x>-1.f);REQUIRE(ndc.x<1.f);
        REQUIRE(ndc.y>-1.f);REQUIRE(ndc.y<1.f);
        return ImVec2(lo.x+(ndc.x*.5f+.5f)*(hi.x-lo.x),
                      lo.y+(.5f-ndc.y*.5f)*(hi.y-lo.y));
    }
    void move(ImVec2 p) {
        ImGui::GetIO().AddMousePosEvent(p.x,p.y);
        frame();
    }
    void button(bool down) {
        ImGui::GetIO().AddMouseButtonEvent(0,down);
        frame();
    }
};
}
TEST_SUITE("EditorCRI027_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK_FALSE): f.v.f.panel.is_gizmo_using_for_testing().
    TEST_CASE("CRI027 RealmDesignerPanel: actual translation gizmo drag changes preview and emits authored transform events") {
        ActualGizmoFixture f;
        f.show_gizmo();
        auto start=f.center();
        INFO("Projected gizmo center: ", start.x, ", ", start.y);
        f.move(start);f.frame();
        REQUIRE(f.v.gui.current->HoveredWindow==ImGui::FindWindowByName("Realm Designer"));
        REQUIRE(f.v.f.panel.is_gizmo_over_for_testing());
        CHECK(EntitySelectedEvent::block_selection);
        f.button(true);
        REQUIRE(f.v.f.panel.is_gizmo_using_for_testing());
        CHECK(EntitySelectedEvent::block_selection);
        f.move(ImVec2(start.x+48.f,start.y));
        auto* transform=f.v.f.live(11)->get_transform();
        REQUIRE(transform);
        const auto moved=transform->get_position();
        CHECK(moved.x>0.f);
        CHECK(moved.y==doctest::Approx(0.f));
        CHECK(moved.z==doctest::Approx(0.f));
        CHECK(f.selected()==id(11));
        f.button(false);
        CHECK_FALSE(f.v.f.panel.is_gizmo_using_for_testing());
        f.move(ImVec2(start.x-100.f,start.y-100.f));
        CHECK_FALSE(EntitySelectedEvent::block_selection);
        f.v.f.c.events.process_queue();
        REQUIRE(f.listener.values.count("position")==1);
        CHECK(f.listener.owner==id(11));
        CHECK(f.listener.component==id(1011));
        CHECK(std::get<Vector3>(f.listener.values.at("position")).x==doctest::Approx(transform->get_position().x));
        CHECK(f.listener.values.count("rotation")==1);
        CHECK(f.listener.values.count("scale")==1);
    }
}

TEST_SUITE("EditorCRI030_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK_FALSE): f.selected().is_valid().
    TEST_CASE("CRI030 RealmDesignerPanel: omitted geometry fields use live component defaults for picking") {
        PickingFixture f;
        f.add(11,0,0,0);
        auto* a=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(a);
        a->elements[0].data=YAML::Load("{}");
        a->elements[1].data=YAML::Load("{}");
        const auto before_transform=YAML::Dump(a->elements[0].data);
        const auto before_collider=YAML::Dump(a->elements[1].data);
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(11));
            CHECK(f.v.f.c.ctx.selected_entity==f.v.f.live(11));
            CHECK_NOTHROW(f.pick(mode,380,380));
            CHECK_FALSE(f.selected().is_valid());
        }
        CHECK(YAML::Dump(a->elements[0].data)==before_transform);
        CHECK(YAML::Dump(a->elements[1].data)==before_collider);
    }
    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK): f.selected()==id(12).
    TEST_CASE("CRI030 RealmDesignerPanel: malformed authored transform cannot prevent picking another valid entity") {
        PickingFixture f;
        f.add(11,0,0,1); f.add(12,0,0,0);
        auto* a=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(a);
        a->elements[0].data["scale"]=YAML::Load("[broken]");
        const auto before=YAML::Dump(a->elements[0].data);
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(12));
        }
        CHECK(YAML::Dump(a->elements[0].data)==before);
    }
    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK): f.selected()==id(12).
    TEST_CASE("CRI030 RealmDesignerPanel: malformed collider cannot prevent picking another valid entity") {
        PickingFixture f;
        f.add(11,0,0,1); f.add(12,0,0,0);
        auto* a=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(a);
        a->elements[1].data["size"]=YAML::Load("{x: invalid, y: 1, z: 1}");
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(12));
        }
    }
    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.selected()==id(13).
    TEST_CASE("CRI030 RealmDesignerPanel: transformless intermediate ancestor preserves grandparent contribution") {
        PickingFixture f;
        f.add(11,3,0,0,false);
        f.add(12,0,0,0,false,11);
        f.add(13,-3,0,0,true,12);
        auto* middle=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(12));
        REQUIRE(middle);
        middle->elements.clear();
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(13));
        }
    }
    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.selected()==id(13).
    TEST_CASE("CRI030 RealmDesignerPanel: cyclic edited hierarchy is rejected without losing other selectable entities") {
        PickingFixture f;
        f.add(11,0,0,1); f.add(12,0,0,0,false,11); f.add(13,0,0,0);
        auto* root=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(root);
        // Simulate corrupted unsynchronized authored data, not a manager operation.
        root->parent_id=id(12);
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(13));
        }
        CHECK(root->parent_id==id(12));
    }
}

TEST_SUITE("EditorCRI033_RealmDesignerPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): v.gui.current->CurrentWindowStack.Size==windows.
    TEST_CASE("CRI033 RealmDesignerPanel: throwing synchronization callback unwinds viewport window and style scope") {
        DesignerViewportFixture v;
        v.frame();v.frame();
        int calls=0;
        v.f.c.ctx.sync_queue.push_back([&]{
            ++calls;
            throw std::runtime_error("CRI033 sync failure");
        });
        v.gui.frame([&]{
            ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(600,400),ImGuiCond_Always);
            const int windows=v.gui.current->CurrentWindowStack.Size;
            const int styles=v.gui.current->StyleVarStack.Size;
            CHECK_THROWS_AS(v.f.panel.on_gui_update(),std::runtime_error);
            CHECK(v.gui.current->CurrentWindowStack.Size==windows);
            CHECK(v.gui.current->StyleVarStack.Size==styles);
        });
        CHECK(calls==1);
        CHECK(v.f.c.ctx.sync_queue.empty());
        v.f.c.ctx.sync_queue.push_back([&]{++calls;});
        CHECK_NOTHROW(v.frame());
        CHECK(calls==2);
        CHECK(v.f.c.ctx.sync_queue.empty());
        CHECK(v.f.panel.get_visibility());
        CHECK(v.gui.current->StyleVarStack.Size==0);
    }
}

TEST_SUITE("EditorCRI050_RealmDesignerPanel") {
    using namespace EditorCri;

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.selected()==id(13).
    TEST_CASE("CRI050 RealmDesignerPanel: nontransform components in intermediate ancestor do not hide selectable descendant") {
        PickingFixture f;
        f.add(11,3,0,0,false);
        f.add(12,0,0,0,false,11);
        f.add(13,-3,0,0,true,12);

        auto* middle=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(12));
        REQUIRE(middle);
        // Unlike an empty ancestor, this exercises scanning a nonempty
        // component list with no Transform. Neither component is a collider.
        middle->elements.clear();
        auto camera=element("Camera",3012,"{field_of_view: 60}");
        camera.owner_id=middle->id;
        auto sprite=element("Sprite2D",4012,"{name: Ancestor Sprite}");
        sprite.owner_id=middle->id;
        middle->elements.push_back(camera);
        middle->elements.push_back(sprite);
        const auto camera_before=YAML::Dump(middle->elements[0].data);
        const auto sprite_before=YAML::Dump(middle->elements[1].data);

        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(13));
            CHECK(f.v.f.c.ctx.selected_entity==f.v.f.live(13));
        }
        CHECK(middle->parent_id==id(11));
        REQUIRE(middle->elements.size()==2);
        CHECK(YAML::Dump(middle->elements[0].data)==camera_before);
        CHECK(YAML::Dump(middle->elements[1].data)==sprite_before);
    }
}

TEST_SUITE("EditorCRI052_RealmDesignerPanel") {
    using namespace EditorCri;

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.selected()==id(13).
    TEST_CASE("CRI052 RealmDesignerPanel: malformed ancestor geometry rejects descendant until repaired") {
        PickingFixture f;
        f.add(11,0,0,0,false);
        f.add(12,0,0,2,true,11);
        f.add(13,0,0,0);
        auto* parent=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(parent);
        REQUIRE(parent->elements.size()==1);
        auto& rotation=parent->elements[0].data;
        rotation["rotation"]=YAML::Load("{x: broken, y: 0, z: 0}");
        const auto malformed=YAML::Dump(rotation);
        // Failure occurs during traversal of an ancestor rather than
        // conversion of the candidate's own transform or collider.
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(13));
        }
        CHECK(YAML::Dump(rotation)==malformed);

        rotation["rotation"]=YAML::Load("{x: 0, y: 0, z: 0}");
        const auto repaired=YAML::Dump(rotation);
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(12));
            CHECK(f.v.f.c.ctx.selected_entity==f.v.f.live(12));
        }
        CHECK(YAML::Dump(rotation)==repaired);
    }
}

TEST_SUITE("EditorCRI053_RealmDesignerPanel") {
    using namespace EditorCri;

    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): f.selected()==id(11).
    TEST_CASE("CRI053 RealmDesignerPanel: missing parent terminates authored transform traversal without losing candidate") {
        PickingFixture f;
        f.add(11,0,0,0);
        auto* a=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(a);
        a->parent_id=id(99);
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(11));
            CHECK(f.v.f.c.ctx.selected_entity==f.v.f.live(11));
        }
        CHECK(a->parent_id==id(99));
    }

    // QA-006 teaching: Authored events resolve current archetype/preview owner and component IDs before modifying the live preview. Parent links, property values and purge flags are synchronized only for valid matching data; missing or unrelated events must not mutate another object.
    // Observable (CHECK): f.selected()==id(12).
    TEST_CASE("CRI053 RealmDesignerPanel: scalar geometry payload and component ordering recover independently") {
        PickingFixture f;
        f.add(11,0,0,2);
        f.add(12,0,0,0);
        auto* a=f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11));
        REQUIRE(a);
        REQUIRE(a->elements.size()==2);
        // Put the collider first: world-matrix traversal must skip it.
        std::swap(a->elements[0],a->elements[1]);
        REQUIRE(a->elements[1].type_name=="Transform");
        const auto original=YAML::Dump(a->elements[1].data);
        a->elements[1].data.reset(YAML::Load("invalid transform"));
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(12));
        }
        CHECK(a->elements[1].data.as<std::string>()=="invalid transform");
        a->elements[1].data.reset(YAML::Load(original));
        for(auto mode:{ProjectionMode::Orthographic,ProjectionMode::Perspective}) {
            CHECK_NOTHROW(f.pick(mode));
            CHECK(f.selected()==id(11));
        }
        CHECK(YAML::Dump(a->elements[1].data)==original);
    }
}

// CRI071d: a nonspatial renderer cannot execute an Editor viewport pass.
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
TEST_SUITE("CRI071d") {
    // QA-006 teaching: The panel borrows the context and camera and owns its preview target; identity/viewport/probe checks describe the current fixture, not a real display.
    // Observable (CHECK): nonspatial.begin_render_pass_calls == 0.
    TEST_CASE("RealmDesigner rejects nonspatial rendering and recovers with spatial probe") {
        DesignerViewportFixture v;
        v.f.c.ctx.grid_settings.snap_enabled = false;
        MockTargetRenderer nonspatial;
        v.f.c.ctx.renderer = &nonspatial;
        v.f.panel.on_render();
        CHECK(nonspatial.begin_render_pass_calls == 0);
        CHECK(nonspatial.end_render_pass_calls == 0);
        CHECK(nonspatial.clear_calls == 0);
        Salix::IRenderer* common = &nonspatial;
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
        CHECK(nonspatial.begin_frame_calls == 0);
        v.f.c.ctx.renderer = &v.f.c.renderer;
        v.f.panel.on_render();
        CHECK(v.f.c.renderer.begins == 1);
        CHECK(v.f.c.renderer.ends == 1);
        CHECK(v.f.c.renderer.camera == &v.camera);
    }
}

TEST_SUITE("CRI071g") {
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): spatial_only.clear_calls == 0.
    TEST_CASE("RealmDesigner spatial renderer without offscreen support skips pass") {
        DesignerViewportFixture v;
        MockSpatialRenderer spatial_only;
        v.f.c.ctx.renderer = &spatial_only;
        v.f.panel.on_render();
        CHECK(spatial_only.clear_calls == 0);
        CHECK(spatial_only.active_camera == nullptr);
        CHECK(spatial_only.matrix_sprite_calls == 0);
        v.f.c.ctx.renderer = &v.f.c.renderer;
        v.f.panel.on_render();
        CHECK(v.f.c.renderer.begins == 1);
        CHECK(v.f.c.renderer.ends == 1);
    }
}


#include <Salix/ecs/RenderableElement.h>
namespace {
    struct Cri077d2Unsupported final : Salix::RenderableElement {
        const char* get_class_name() const override {return "OtherRenderable";}
        void on_load(const Salix::InitContext&) override {}
        void render(Salix::IRenderer*) override {}
    };
}
TEST_SUITE("CRI077d2") {
    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): m[0][0]==doctest::Approx(8).
    TEST_CASE("Planar Designer uses descriptor density and top-left pivot with centered UV reflection") {
        DesignerSprites v;
        auto& ctx=v.viewport.f.c.ctx;
        auto& renderer=v.viewport.f.c.renderer;
        auto& settings=ctx.project_config.rendering_settings;
        settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        settings.pixels_per_unit=20;
        renderer.ppu=100;
        auto* s=v.sprite(21,"a.png");
        auto* t=s->get_owner()->get_transform();
        t->set_position(3,4,5);
        t->set_scale(2,3,1);
        s->use_entity_rotation=false;
        s->pivot=Salix::Vector2(0,0);
        s->offset=Salix::Vector2(1,-1);
        s->color=Salix::Color(.2f,.3f,.4f,.5f);
        const auto projection=v.viewport.camera.get_projection_matrix();
        v.render();
        REQUIRE(v.draws().size()==1);
        const auto m=v.draws()[0].matrix;
        CHECK(m[0][0]==doctest::Approx(8));
        CHECK(m[1][1]==doctest::Approx(6));
        CHECK(m[3][0]==doctest::Approx(9));
        CHECK(m[3][1]==doctest::Approx(-2));
        CHECK(m[3][2]==doctest::Approx(5));
        CHECK(v.draws()[0].color==s->color);
        v.draws().clear();
        s->flip_h=true;s->flip_v=true;
        v.render();
        REQUIRE(v.draws().size()==1);
        const auto& flipped=v.draws()[0].matrix;
        CHECK(flipped[0]==-m[0]);
        CHECK(flipped[1]==-m[1]);
        CHECK(flipped[3]==m[3]);
        CHECK(renderer.ppu==100);
        CHECK(renderer.planar_sprite_calls==0);
        CHECK(renderer.camera==&v.viewport.camera);
        CHECK(v.viewport.camera.get_projection_matrix()==projection);
        CHECK_FALSE(v.viewport.f.panel.has_incomplete_planar_content_for_testing());
    }

    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): v.draws()[0].texture==b->get_texture().
    TEST_CASE("Planar Designer retains authored hierarchy scale and stable sprite order") {
        DesignerSprites v;
        auto& ctx=v.viewport.f.c.ctx;
        ctx.project_config.rendering_settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        ctx.project_config.rendering_settings.pixels_per_unit=40;
        auto* parent=ctx.preview_realm->create_entity(EditorCri::id(11),"Parent");
        auto* a=v.sprite(21,"a.png");
        auto* b=v.sprite(22,"b.png");
        auto* c=v.sprite(23,"c.png");
        a->get_owner()->set_parent(parent);
        parent->get_transform()->set_scale(-2,3,1);
        a->get_owner()->get_transform()->set_scale(2,2,1);
        a->use_entity_rotation=false;
        a->sorting_layer=3;b->sorting_layer=-1;c->sorting_layer=3;
        v.render();
        REQUIRE(v.draws().size()==3);
        CHECK(v.draws()[0].texture==b->get_texture());
        CHECK(v.draws()[1].texture==a->get_texture());
        CHECK(v.draws()[2].texture==c->get_texture());
        CHECK(v.draws()[1].matrix[0][0]==doctest::Approx(-8));
        CHECK(v.draws()[1].matrix[1][1]==doctest::Approx(6));
        CHECK_FALSE(v.viewport.f.panel.has_incomplete_planar_content_for_testing());
    }

    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): v.draws()[0].texture==good->get_texture().
    TEST_CASE("Planar Designer reports invalid content and retains editable valid sprites") {
        DesignerSprites v;
        auto& ctx=v.viewport.f.c.ctx;
        auto& settings=ctx.project_config.rendering_settings;
        settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        auto* good=v.sprite(21,"good.png");
        auto* bad=v.sprite(22,"bad.png");
        bad->pivot=Salix::Vector2(-1,0);
        auto* unsupported=ctx.preview_realm->create_entity("Other")->add_element<Cri077d2Unsupported>();
        REQUIRE(unsupported);
        v.render();
        REQUIRE(v.draws().size()==1);
        CHECK(v.draws()[0].texture==good->get_texture());
        CHECK(v.viewport.f.panel.has_incomplete_planar_content_for_testing());
        bad->pivot=Salix::Vector2(.5f,.5f);
        unsupported->set_visibility(false);
        v.draws().clear();
        v.render();
        CHECK(v.draws().size()==2);
        CHECK_FALSE(v.viewport.f.panel.has_incomplete_planar_content_for_testing());
        settings.pixels_per_unit=0;
        v.draws().clear();
        v.render();
        CHECK(v.draws().empty());
        CHECK(v.viewport.f.panel.has_incomplete_planar_content_for_testing());
        CHECK(v.viewport.f.c.renderer.ppu==100);
    }

    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): m[0][0]==doctest::Approx(.8).
    TEST_CASE("Legacy and Spatial Designer keep their existing renderer-density geometry") {
        DesignerSprites v;
        auto& settings=v.viewport.f.c.ctx.project_config.rendering_settings;
        settings.intent=Salix::ProjectRenderingIntent::Legacy;
        SUBCASE("Legacy") {settings.intent=Salix::ProjectRenderingIntent::Legacy;}
        SUBCASE("Spatial") {settings.intent=Salix::ProjectRenderingIntent::Spatial;}
        settings.pixels_per_unit=20;
        auto* s=v.sprite(21,"a.png");
        s->get_owner()->get_transform()->set_scale(2,3,1);
        s->use_entity_rotation=false;
        s->pivot=Salix::Vector2(0,0);
        v.render();
        REQUIRE(v.draws().size()==1);
        const auto& m=v.draws()[0].matrix;
        CHECK(m[0][0]==doctest::Approx(.8));
        CHECK(m[1][1]==doctest::Approx(.4));
        CHECK(m[3][0]==doctest::Approx(.4));
        CHECK(m[3][1]==doctest::Approx(.2));
        CHECK_FALSE(v.viewport.f.panel.has_incomplete_planar_content_for_testing());
    }
}


TEST_SUITE("CRI077d3") {
    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): line.start.z==0.
    TEST_CASE("Planar Designer grid uses bounded XY lines and spatial escape preserves XZ grid") {
        DesignerViewportFixture v;
        auto& ctx=v.f.c.ctx;
        auto& renderer=v.f.c.renderer;
        ctx.project_config.rendering_settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        v.camera.set_planar_authoring_mode(true);
        REQUIRE(v.camera.is_planar_authoring_mode());
        v.camera.focus_on(glm::vec3(0,0,0));
        v.camera.set_orthographic_size(10);
        ctx.grid_settings.snap_enabled=true;
        ctx.grid_settings.size=2;
        ctx.grid_settings.major_division=1;
        ctx.grid_settings.minor_division=1;
        v.f.panel.on_render();
        REQUIRE(renderer.line_draws.size()==10);
        for(const auto& line:renderer.line_draws) {
            CHECK(line.start.z==0);
            CHECK(line.end.z==0);
            CHECK((line.start.x==line.end.x || line.start.y==line.end.y));
        }
        renderer.line_draws.clear();
        ctx.grid_settings.minor_division=.5f;
        v.f.panel.on_render();
        CHECK(renderer.line_draws.size()==18);
        renderer.line_draws.clear();
        ctx.grid_settings.major_division=0;
        v.f.panel.on_render();
        CHECK(renderer.line_draws.empty());
        ctx.grid_settings.major_division=1;
        ctx.grid_settings.minor_division=1;
        v.camera.set_projection_mode(Salix::ProjectionMode::Perspective);
        v.f.panel.on_render();
        REQUIRE(renderer.line_draws.size()==11);
        for(size_t i=1;i<renderer.line_draws.size();++i) {
            CHECK(renderer.line_draws[i].start.y==0);
            CHECK(renderer.line_draws[i].end.y==0);
        }
    }
}


namespace {
using namespace EditorCri;
struct PlanarPickingFixture {
    AssetManager assets;
    PickingFixture f;
    PlanarPickingFixture() {
        auto& ctx=f.v.f.c.ctx;
        auto& settings=ctx.project_config.rendering_settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        settings.logical_width=100;settings.logical_height=100;settings.pixels_per_unit=20;
        f.v.camera.set_planar_authoring_mode(true);
        REQUIRE(f.v.camera.is_planar_authoring_mode());
        f.v.camera.focus_on(glm::vec3(0,0,0));
        f.v.camera.set_orthographic_size(10);
        f.v.camera.set_viewport_size(400,400);
        assets.initialize(&f.v.f.c.renderer);
        ctx.grid_settings.snap_enabled=false;
    }
    Sprite2D* sprite(uint64_t n,float x,float y,float z=0) {
        f.add(n,x,y,z,false);
        auto* s=f.v.f.live(n)->add_element<Sprite2D>();
        REQUIRE(s);
        s->load_texture(&assets,"pick.png");
        REQUIRE(s->get_texture());
        s->pivot=Vector2(.5f,.5f);
        s->use_entity_rotation=false;
        return s;
    }
    void pick(float x,float y,bool twice=false) {
        // Deliberate offset tests image-local mapping instead of window origin.
        f.v.f.panel.pick_at_for_testing(ImVec2(220+40*x,230-40*y),
            ImVec2(20,30),ImVec2(420,430),twice);
    }
    SimpleGuid selected(){return f.selected();}
};
}
TEST_SUITE("CRI077d4a") {
    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK_FALSE): p.selected().is_valid().
    TEST_CASE("Planar picking follows resolved pivot and offset rather than the automatic collider") {
        PlanarPickingFixture p;
        auto* s=p.sprite(11,0,0);
        s->pivot=Vector2(0,0);
        s->offset=Vector2(1,0);
        p.pick(3,-1);
        CHECK(p.selected()==EditorCri::id(11));
        CHECK(p.f.v.f.c.ctx.selected_entity==s->get_owner());
        p.pick(0,0);
        CHECK_FALSE(p.selected().is_valid());
        s->flip_h=true;s->flip_v=true;
        p.pick(3,-1);
        CHECK(p.selected()==EditorCri::id(11));
        p.pick(3,-1,true);
        CHECK(p.f.v.camera.get_transform()->get_position()==Vector3(0,0,10));
        CHECK(p.f.v.f.panel.get_viewport_size().x==1280);
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK_FALSE): p.selected().is_valid().
    TEST_CASE("Planar picking tests the actual rotated and reflected quad, not its AABB") {
        PlanarPickingFixture p;
        auto* s=p.sprite(11,0,0);
        s->get_owner()->get_transform()->set_scale(-1,1,1);
        s->local_rotation=45;
        p.pick(0,0);
        CHECK(p.selected()==EditorCri::id(11));
        p.pick(1.9f,1.9f);
        CHECK_FALSE(p.selected().is_valid());
        p.pick(-1.2f,1.2f);
        CHECK(p.selected()==EditorCri::id(11));
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK_FALSE): p.selected().is_valid().
    TEST_CASE("Planar picking respects stable draw order independent of authored Z and excludes hidden or invalid sprites") {
        PlanarPickingFixture p;
        auto* a=p.sprite(11,0,0,1);
        auto* b=p.sprite(12,0,0,-1);
        auto* c=p.sprite(13,0,0,2);
        a->sorting_layer=3;b->sorting_layer=5;c->sorting_layer=5;
        p.pick(0,0);CHECK(p.selected()==EditorCri::id(13));
        c->set_visibility(false);
        p.pick(0,0);CHECK(p.selected()==EditorCri::id(12));
        b->get_owner()->get_transform()->set_position(0,0,11);
        p.pick(0,0);CHECK(p.selected()==EditorCri::id(12));
        b->get_owner()->get_transform()->set_position(0,0,-2000);
        p.pick(0,0);CHECK(p.selected()==EditorCri::id(12));
        CHECK(b->get_owner()->get_transform()->get_position()==Vector3(0,0,-2000));
        b->set_visibility(false);
        p.pick(0,0);CHECK(p.selected()==EditorCri::id(11));
        a->pivot=Vector2(-1,0);
        p.pick(0,0);CHECK_FALSE(p.selected().is_valid());
        a->pivot=Vector2(.5f,.5f);
        a->get_owner()->set_visible(false);
        p.pick(0,0);CHECK_FALSE(p.selected().is_valid());
        a->get_owner()->set_visible(true);
        a->color.a=0;
        p.pick(0,0);CHECK_FALSE(p.selected().is_valid());
    }

    // QA-006 teaching: Picking uses current viewport/preview identities; planar sprites are tested against resolved rotated/reflected geometry in reverse stable draw order, not texture alpha or merely collider AABB. Hidden/invalid items and out-of-bounds input follow guarded selection paths.
    // Observable (CHECK_FALSE): p.selected().is_valid().
    TEST_CASE("Planar picking retains visible authored non-sprite collider fallback and ignores outside clicks") {
        PlanarPickingFixture p;
        p.f.add(11,0,0,0);
        auto* s=p.sprite(12,0,0);
        p.pick(0,0);CHECK(p.selected()==EditorCri::id(12));
        s->set_visibility(false);
        p.pick(0,0);CHECK(p.selected()==EditorCri::id(11));
        p.pick(6,0);CHECK(p.selected()==EditorCri::id(11));
        p.f.v.f.live(11)->get_element<BoxCollider>()->set_visibility(false);
        p.pick(0,0);CHECK_FALSE(p.selected().is_valid());
        p.f.v.f.live(11)->get_element<BoxCollider>()->set_visibility(true);
        p.f.v.f.live(11)->set_visible(false);
        p.pick(0,0);CHECK_FALSE(p.selected().is_valid());
    }
}


namespace {
using namespace EditorCri;
struct PlanarGizmoFixture : GizmoFixture {
    PlanarGizmoFixture() {
        v.f.c.ctx.project_config.rendering_settings.intent=ProjectRenderingIntent::Planar2D;
        v.camera.set_planar_authoring_mode(true);
        REQUIRE(v.camera.is_planar_authoring_mode());
    }
    void operation(ImGuizmo::OPERATION op) {v.f.panel.set_gizmo_operation_for_testing(op);}
    void submit(const glm::mat4& matrix) {v.f.panel.apply_gizmo_matrix_for_testing(matrix);}
    void check_event(const char* name,const Vector3& value) {
        v.f.c.events.process_queue();
        REQUIRE(listener.values.size()==1);
        REQUIRE(listener.values.count(name)==1);
        CHECK(std::get<Vector3>(listener.values.at(name))==value);
        CHECK(listener.owner==id(11));
        CHECK(listener.component==id(1011));
    }
};
}
TEST_SUITE("CRI077d4b") {
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): f.v.f.panel.get_effective_gizmo_operation_for_testing()==(ImGuizmo::TRANSLATE_X|ImGuizmo::TRANSLATE_Y).
    TEST_CASE("Planar gizmo masks restrict axes and spatial escape restores full operations") {
        PlanarGizmoFixture f;
        CHECK(f.v.f.panel.get_effective_gizmo_operation_for_testing()==(ImGuizmo::TRANSLATE_X|ImGuizmo::TRANSLATE_Y));
        f.operation(ImGuizmo::ROTATE);
        CHECK(f.v.f.panel.get_effective_gizmo_operation_for_testing()==ImGuizmo::ROTATE_Z);
        f.operation(ImGuizmo::SCALE);
        CHECK(f.v.f.panel.get_effective_gizmo_operation_for_testing()==(ImGuizmo::SCALE_X|ImGuizmo::SCALE_Y));
        f.v.camera.set_projection_mode(ProjectionMode::Perspective);
        CHECK(f.v.f.panel.get_effective_gizmo_operation_for_testing()==ImGuizmo::SCALE);
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): t->get_position()==Vector3(5,6,3).
    TEST_CASE("Planar translation preserves authored Z, tilt and signed scale and emits position only") {
        PlanarGizmoFixture f;
        auto* t=f.transform();
        t->set_position(1,2,3);t->set_rotation(10,20,30);t->set_scale(-2,3,4);
        auto m=glm::translate(glm::mat4(1),glm::vec3(5,6,99));
        f.submit(m);
        CHECK(t->get_position()==Vector3(5,6,3));
        CHECK(t->get_rotation()==Vector3(10,20,30));
        CHECK(t->get_scale()==Vector3(-2,3,4));
        f.check_event("position",Vector3(5,6,3));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): f.transform()->get_position()==Vector3(-1,4,3).
    TEST_CASE("Planar translation maps world XY through a signed nonuniform parent") {
        PlanarGizmoFixture f;
        f.v.f.add(12);
        auto* parent=f.v.f.live(12);
        REQUIRE(parent);
        f.v.f.live(11)->set_parent(parent);
        parent->get_transform()->set_position(10,20,30);
        parent->get_transform()->set_scale(-2,4,3);
        f.transform()->set_position(1,2,3);
        const auto before=f.transform()->get_world_position();
        f.submit(glm::translate(glm::mat4(1),glm::vec3(before.x+4,before.y+8,100)));
        CHECK(f.transform()->get_position()==Vector3(-1,4,3));
        f.check_event("position",Vector3(-1,4,3));
    }

    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): t->get_rotation().z==doctest::Approx(45).
    TEST_CASE("Planar Z rotation uses a positive proxy without losing authored reflection") {
        PlanarGizmoFixture f;f.operation(ImGuizmo::ROTATE);
        auto* t=f.transform();t->set_position(1,2,3);t->set_scale(-2,3,4);
        auto m=glm::rotate(glm::mat4(1),glm::radians(45.f),glm::vec3(0,0,1));
        m=glm::scale(m,glm::vec3(2,3,9));
        f.submit(m);
        CHECK(t->get_rotation().z==doctest::Approx(45));
        CHECK(t->get_rotation().x==0);CHECK(t->get_rotation().y==0);
        CHECK(t->get_position()==Vector3(1,2,3));CHECK(t->get_scale()==Vector3(-2,3,4));
        f.check_event("rotation",t->get_rotation());
    }

    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): t->get_scale().x==doctest::Approx(-4).
    TEST_CASE("Planar XY scale preserves signed axes and Z and emits scale only") {
        PlanarGizmoFixture f;f.operation(ImGuizmo::SCALE);
        auto* t=f.transform();t->set_position(1,2,3);t->set_rotation(0,0,30);t->set_scale(-2,3,-4);
        auto m=glm::rotate(glm::mat4(1),glm::radians(30.f),glm::vec3(0,0,1));
        m=glm::scale(m,glm::vec3(4,6,100));
        f.submit(m);
        CHECK(t->get_scale().x==doctest::Approx(-4));CHECK(t->get_scale().y==doctest::Approx(6));
        CHECK(t->get_scale().z==-4);
        CHECK(t->get_position()==Vector3(1,2,3));CHECK(t->get_rotation()==Vector3(0,0,30));
        f.check_event("scale",t->get_scale());
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): t->get_scale()==Vector3(1,1,1).
    TEST_CASE("Planar gizmo rejects unsafe candidate or unavailable authored edit without events") {
        PlanarGizmoFixture f;
        auto* t=f.transform();
        f.operation(ImGuizmo::SCALE);
        f.submit(glm::scale(glm::mat4(1),glm::vec3(0,2,1)));
        CHECK(t->get_scale()==Vector3(1,1,1));CHECK(f.v.f.c.events.is_queue_empty());
        f.operation(ImGuizmo::ROTATE);t->set_rotation(15,0,0);
        f.submit(glm::rotate(glm::mat4(1),glm::radians(45.f),glm::vec3(0,0,1)));
        CHECK(t->get_rotation()==Vector3(15,0,0));CHECK(f.v.f.c.events.is_queue_empty());
        t->set_rotation(0,0,0);
        f.v.f.add(12);REQUIRE(f.v.f.live(12));
        f.v.f.live(11)->set_parent(f.v.f.live(12));
        f.v.f.live(12)->get_transform()->set_scale(2,3,1);
        f.submit(glm::rotate(glm::mat4(1),glm::radians(45.f),glm::vec3(0,0,1)));
        CHECK(t->get_rotation()==Vector3(0,0,0));
        f.operation(ImGuizmo::TRANSLATE);
        f.v.f.live(12)->get_transform()->set_scale(0,3,1);
        const auto before=t->get_position();
        f.apply(5,6,7);CHECK(t->get_position()==before);
        CHECK(f.v.f.c.events.is_queue_empty());
        f.v.f.live(12)->get_transform()->set_scale(1,1,1);
        f.v.f.c.ctx.is_editing_property=true;
        f.apply(5,6,7);CHECK(t->get_position()==before);
        f.v.f.c.ctx.is_editing_property=false;
        f.v.f.c.ctx.editor_realm_manager->get_archetype(id(11))->elements.clear();
        f.apply(5,6,7);CHECK(t->get_position()==before);
        CHECK(f.v.f.c.events.is_queue_empty());
    }
}


namespace {
using namespace EditorCri;
struct ActualPlanarGizmoFixture : ActualGizmoFixture {
    ActualPlanarGizmoFixture() {
        auto& settings=v.f.c.ctx.project_config.rendering_settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        v.camera.set_planar_authoring_mode(true);
        REQUIRE(v.camera.is_planar_authoring_mode());
        v.camera.focus_on(glm::vec3(0,0,0));
        v.camera.set_orthographic_size(10);
        v.f.c.ctx.grid_settings.snap_enabled=false;
    }
    Transform* transform(){return v.f.live(11)->get_transform();}
    void choose(const char* label,ImGuizmo::OPERATION expected) {
        show_gizmo();
        auto* w=ImGui::FindWindowByName("Realm Designer");
        REQUIRE(w);
        ImGui::ActivateItemByID(w->GetID(label));
        frame();
        REQUIRE(v.f.panel.get_gizmo_operation_for_testing()==expected);
    }
    // Query the actual DLL's hit testing, along the intended axis/ring.
    // Stay away from the center (ambiguous axes) and outside handles.
    ImVec2 right_handle(const ImVec2& origin) {
        for(int r=16;r<=100;r+=2) {
            const ImVec2 p(origin.x+float(r),origin.y);
            move(p);frame();
            if(v.f.panel.is_gizmo_over_for_testing()) return p;
        }
        FAIL("No planar gizmo handle found on positive screen X");
        return origin;
    }
    void start_drag(const ImVec2& start) {
        move(start);frame();
        REQUIRE(v.gui.current->HoveredWindow==ImGui::FindWindowByName("Realm Designer"));
        REQUIRE(v.f.panel.is_gizmo_over_for_testing());
        REQUIRE(EntitySelectedEvent::block_selection);
        button(true);
        REQUIRE(v.f.panel.is_gizmo_using_for_testing());
        CHECK(EntitySelectedEvent::block_selection);
    }
    void finish_drag(const ImVec2& origin,const char* property,const Vector3& expected) {
        button(false);
        CHECK_FALSE(v.f.panel.is_gizmo_using_for_testing());
        move(ImVec2(origin.x-140,origin.y-100));frame();
        CHECK_FALSE(EntitySelectedEvent::block_selection);
        CHECK(selected()==id(11));
        v.f.c.events.process_queue();
        REQUIRE(listener.values.size()==1);
        REQUIRE(listener.values.count(property)==1);
        CHECK(std::get<Vector3>(listener.values.at(property))==expected);
        CHECK(listener.owner==id(11));
        CHECK(listener.component==id(1011));
    }
};
}
TEST_SUITE("CRI077d4c") {
    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): first.x==doctest::Approx(world_step).epsilon(.01).
    TEST_CASE("Planar actual X translation drag preserves authored Z, rotation and signed scale") {
        ActualPlanarGizmoFixture f;
        auto* t=f.transform();
        t->set_position(0,0,2);
        t->set_rotation(0,0,25);
        t->set_scale(-2,3,4);
        f.choose("Translate",ImGuizmo::TRANSLATE);
        const auto origin=f.center();
        const auto start=f.right_handle(origin);
        INFO("origin=",origin.x,",",origin.y," start=",start.x,",",start.y);
        f.start_drag(start);
        f.move(ImVec2(start.x+24,start.y));
        const auto first=t->get_position();
        CHECK(first.x>0);
        const float world_step=24.f*10.f/f.v.f.panel.get_viewport_size().y;
        CHECK(first.x==doctest::Approx(world_step).epsilon(.01));
        CHECK(first.y==doctest::Approx(0));
        CHECK(first.z==2);
        f.move(ImVec2(start.x+48,start.y));
        const auto last=t->get_position();
        CHECK(last.x>first.x);
        CHECK(last.x==doctest::Approx(2*world_step).epsilon(.01));
        CHECK(last.y==doctest::Approx(0));
        CHECK(last.z==2);
        f.frame();
        CHECK(t->get_position()==last);
        // A reversal during the same drag must also track the pointer.
        f.move(ImVec2(start.x+24,start.y));
        const auto reversed=t->get_position();
        CHECK(reversed.x==doctest::Approx(first.x).epsilon(.01));
        CHECK(reversed.x<last.x);
        CHECK(reversed.y==doctest::Approx(0));
        CHECK(reversed.z==2);
        f.frame();
        CHECK(t->get_position()==reversed);
        CHECK(t->get_rotation()==Vector3(0,0,25));
        CHECK(t->get_scale()==Vector3(-2,3,4));
        f.finish_drag(origin,"position",reversed);
        CHECK(t->get_position()==reversed);
        CHECK(t->get_rotation()==Vector3(0,0,25));
        CHECK(t->get_scale()==Vector3(-2,3,4));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): std::abs(last.z)==doctest::Approx(90).epsilon(.08).
    TEST_CASE("Planar actual Z rotation ring drag keeps position and signed scale") {
        ActualPlanarGizmoFixture f;
        auto* t=f.transform();
        t->set_position(0,0,2);
        t->set_scale(-2,3,4);
        f.choose("Rotate",ImGuizmo::ROTATE);
        const auto origin=f.center();
        const auto start=f.right_handle(origin);
        const float radius=start.x-origin.x;
        INFO("origin=",origin.x,",",origin.y," radius=",radius);
        f.start_drag(start);
        // From +X to +Y in world coordinates (screen Y decreases).
        f.move(ImVec2(origin.x+radius*.70710678f,origin.y-radius*.70710678f));
        const auto first=t->get_rotation();
        CHECK(std::abs(first.z)>20);
        f.move(ImVec2(origin.x,origin.y-radius));
        const auto last=t->get_rotation();
        CHECK(std::abs(last.z)>std::abs(first.z));
        CHECK(std::abs(last.z)==doctest::Approx(90).epsilon(.08));
        CHECK(last.x==0);CHECK(last.y==0);
        f.frame();
        CHECK(t->get_rotation()==last);
        CHECK(t->get_position()==Vector3(0,0,2));
        CHECK(t->get_scale()==Vector3(-2,3,4));
        f.finish_drag(origin,"rotation",last);
        CHECK(t->get_rotation()==last);
        CHECK(t->get_scale()==Vector3(-2,3,4));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): first.y==doctest::Approx(3).
    TEST_CASE("Planar actual X scale drag preserves reflection and untouched axes") {
        ActualPlanarGizmoFixture f;
        auto* t=f.transform();
        t->set_position(0,0,2);
        t->set_scale(-2,3,-4);
        f.choose("Scale",ImGuizmo::SCALE);
        const auto origin=f.center();
        const auto start=f.right_handle(origin);
        const float radius=start.x-origin.x;
        INFO("origin=",origin.x,",",origin.y," radius=",radius);
        f.start_drag(start);
        f.move(ImVec2(origin.x+1.5f*radius,origin.y));
        const auto first=t->get_scale();
        CHECK(first.x< -2);
        CHECK(first.y==doctest::Approx(3));
        CHECK(first.z==-4);
        f.move(ImVec2(origin.x+2*radius,origin.y));
        const auto last=t->get_scale();
        CHECK(last.x<first.x);
        CHECK(last.x==doctest::Approx(-4).epsilon(.12));
        CHECK(last.y==doctest::Approx(3));
        CHECK(last.z==-4);
        f.frame();
        CHECK(t->get_scale()==last);
        CHECK(t->get_rotation()==Vector3(0,0,0));
        CHECK(t->get_position()==Vector3(0,0,2));
        f.finish_drag(origin,"scale",last);
        CHECK(t->get_scale()==last);
        CHECK(t->get_position()==Vector3(0,0,2));
    }
}


TEST_SUITE("CRI077d5b") {
    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK): before[1][1]/before[0][0]==doctest::Approx( float(int(first.x))/float(int(first.y))).
    TEST_CASE("Planar Designer panel retains actual viewport aspect on unrelated window resize") {
        using namespace EditorCri;
        DesignerViewportFixture v;
        v.f.c.ctx.project_config.rendering_settings.intent=ProjectRenderingIntent::Planar2D;
        // First resize the actual panel in spatial mode.
        v.frame(600,400);
        const auto first=v.f.panel.get_viewport_size();
        REQUIRE(first.x>0);REQUIRE(first.y>0);
        const auto creates=v.f.c.renderer.creates;
        WindowResizeEvent wide(1600,400);
        v.camera.on_event(wide);
        v.camera.set_planar_authoring_mode(true);
        REQUIRE(v.camera.is_planar_authoring_mode());
        const auto before=v.camera.get_projection_matrix();
        CHECK(before[1][1]/before[0][0]==doctest::Approx(
            float(int(first.x))/float(int(first.y))));
        WindowResizeEvent tall(400,1600);
        v.camera.on_event(tall);
        CHECK(v.camera.get_projection_matrix()==before);
        v.frame(600,400);
        CHECK(v.f.c.renderer.creates==creates);
        CHECK(v.camera.get_projection_matrix()==before);
        v.frame(800,300);
        const auto second=v.f.panel.get_viewport_size();
        REQUIRE(second.x>0);REQUIRE(second.y>0);
        CHECK(v.f.c.renderer.creates>creates);
        CHECK(v.f.c.renderer.width==int(second.x));
        CHECK(v.f.c.renderer.height==int(second.y));
        const auto after=v.camera.get_projection_matrix();
        CHECK(after[1][1]/after[0][0]==doctest::Approx(
            float(int(second.x))/float(int(second.y))));
        CHECK(after[1][1]==before[1][1]);
        CHECK(after[0][0]!=before[0][0]);
        v.camera.on_event(wide);
        CHECK(v.camera.get_projection_matrix()==after);
    }
}


TEST_SUITE("CRI077d5d") {
    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): r.creates==creates+1.
    TEST_CASE("Designer preserves the old target and projection during failed resize, then retries") {
        using namespace EditorCri;
        DesignerViewportFixture v;
        auto& r=v.f.c.renderer;
        v.f.c.ctx.project_config.rendering_settings.intent=ProjectRenderingIntent::Planar2D;
        v.camera.set_planar_authoring_mode(true);
        REQUIRE(v.camera.is_planar_authoring_mode());
        r.result=74;r.framebuffer_texture=ImTextureID(77);
        v.frame();v.frame();
        REQUIRE(v.f.panel.get_framebuffer_id()==74);
        REQUIRE(contains_designer_texture(77));
        const auto size=v.f.panel.get_viewport_size();
        const auto projection=v.camera.get_projection_matrix();
        const auto creates=r.creates;
        const auto deletes=r.deletes;
        r.result=0;
        EntitySelectedEvent::block_selection=true;
        v.frame(800,300);
        CHECK(r.creates==creates+1);
        CHECK(r.deletes==deletes);
        CHECK(v.f.panel.get_framebuffer_id()==74);
        CHECK(v.f.panel.get_viewport_size().x==size.x);
        CHECK(v.f.panel.get_viewport_size().y==size.y);
        CHECK(v.camera.get_projection_matrix()==projection);
        CHECK_FALSE(contains_designer_texture(77));
        CHECK_FALSE(EntitySelectedEvent::block_selection);
        CHECK(v.gui.current->StyleVarStack.Size==0);
        v.frame(800,300);
        CHECK(r.creates==creates+2);
        CHECK(r.deletes==deletes);
        r.result=75;
        v.frame(800,300);
        CHECK(r.creates==creates+3);
        CHECK(r.deletes==deletes+1);
        REQUIRE_FALSE(r.deleted_framebuffers.empty());
        CHECK(r.deleted_framebuffers.back()==74);
        CHECK(v.f.panel.get_framebuffer_id()==75);
        CHECK(contains_designer_texture(77));
        const auto after=v.f.panel.get_viewport_size();
        CHECK(after.x==r.width);
        CHECK(after.y==r.height);
        CHECK(v.camera.get_projection_matrix()!=projection);
        v.frame(800,300);
        CHECK(r.creates==creates+3);
    }

    // QA-006 teaching: Preview rendering needs the appropriate offscreen/spatial capability and valid target. Resize allocates replacement first, then updates viewport/projection; failure retains the old target and remains retryable. Verify the fixture's target ID/calls rather than infer rendered pixels.
    // Observable (CHECK): panel.get_framebuffer_id()==0.
    TEST_CASE("Designer retries a missing initial framebuffer without requiring a window resize") {
        using namespace EditorCri;
        GuiFrame gui;PanelContext c;EditorCamera cam;RealmDesignerPanel panel;
        cam.initialize(&c.ctx);c.ctx.editor_camera=&cam;
        c.renderer.result=0;
        panel.initialize(&c.ctx);
        REQUIRE(panel.get_framebuffer_id()==0);
        const auto frame=[&]{gui.frame([&]{
            ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(600,400),ImGuiCond_Always);
            panel.on_gui_update();
        });};
        frame();
        CHECK(panel.get_framebuffer_id()==0);
        CHECK(c.renderer.creates==2);
        CHECK(c.renderer.deletes==0);
        c.renderer.result=74;
        frame();
        CHECK(panel.get_framebuffer_id()==74);
        CHECK(c.renderer.creates==3);
        CHECK(c.renderer.deletes==0);
    }
}


TEST_SUITE("CRI077d5e") {
    // QA-006 teaching: Planar authoring resolves descriptor PPU, hierarchy and pivot/offset into sprite jobs, stably ordered; invalid/unsupported content remains editable and flagged incomplete. Spatial/legacy and XY grid policies remain distinct. Probe geometry does not by itself assert native presentation.
    // Observable (CHECK_FALSE): v.viewport.camera.is_planar_authoring_mode().
    TEST_CASE("Planar sprite presentation ignores authored Z while spatial inspection restores it") {
        using namespace EditorCri;
        DesignerSprites v;
        auto& settings=v.viewport.f.c.ctx.project_config.rendering_settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        auto* a=v.sprite(21,"a.png");
        auto* b=v.sprite(22,"b.png");
        auto* at=a->get_owner()->get_transform();
        auto* bt=b->get_owner()->get_transform();
        at->set_position(3,4,2000);
        bt->set_position(5,6,-2000);
        a->sorting_layer=5;b->sorting_layer=0;
        v.viewport.camera.set_planar_authoring_mode(true);
        REQUIRE(v.viewport.camera.is_planar_authoring_mode());
        v.render();
        REQUIRE(v.draws().size()==2);
        CHECK(v.draws()[0].texture==b->get_texture());
        CHECK(v.draws()[1].texture==a->get_texture());
        CHECK(v.draws()[0].matrix[3]==glm::vec4(5,6,0,1));
        CHECK(v.draws()[1].matrix[3]==glm::vec4(3,4,0,1));
        CHECK(at->get_position()==Vector3(3,4,2000));
        CHECK(bt->get_position()==Vector3(5,6,-2000));
        v.viewport.camera.set_projection_mode(ProjectionMode::Perspective);
        CHECK_FALSE(v.viewport.camera.is_planar_authoring_mode());
        v.draws().clear();v.render();
        REQUIRE(v.draws().size()==2);
        CHECK(v.draws()[0].matrix[3]==glm::vec4(5,6,-2000,1));
        CHECK(v.draws()[1].matrix[3]==glm::vec4(3,4,2000,1));
        v.viewport.camera.set_planar_authoring_mode(true);
        REQUIRE(v.viewport.camera.is_planar_authoring_mode());
        v.draws().clear();v.render();
        REQUIRE(v.draws().size()==2);
        CHECK(v.draws()[0].matrix[3].z==0);
        CHECK(v.draws()[1].matrix[3].z==0);
        CHECK(at->get_position()==Vector3(3,4,2000));
        CHECK(bt->get_position()==Vector3(5,6,-2000));
    }

    // QA-006 teaching: Gizmo edits are scoped to the current authored target and effective operation. Planar mode limits editable axes and preserves untouched Z/tilt/signed scale; spatial escape differs. Reject unsafe candidates without events. Headless manipulation checks authored values/events, not physical mouse behavior.
    // Observable (CHECK): position.x==doctest::Approx(world_step).epsilon(.01).
    TEST_CASE("Planar actual gizmo translation remains usable outside authored camera Z range") {
        float z=2000;
        SUBCASE("Behind camera") {z=2000;}
        SUBCASE("Beyond far plane") {z=-2000;}
        ActualPlanarGizmoFixture f;
        auto* t=f.transform();
        t->set_position(0,0,z);
        t->set_rotation(0,0,25);
        t->set_scale(-2,3,4);
        f.choose("Translate",ImGuizmo::TRANSLATE);
        const auto origin=f.center();
        const auto start=f.right_handle(origin);
        f.start_drag(start);
        f.move(ImVec2(start.x+24,start.y));
        const auto position=t->get_position();
        const float world_step=24.f*10.f/f.v.f.panel.get_viewport_size().y;
        CHECK(position.x==doctest::Approx(world_step).epsilon(.01));
        CHECK(position.y==doctest::Approx(0));
        CHECK(position.z==z);
        f.finish_drag(origin,"position",position);
        CHECK(t->get_position()==position);
        CHECK(t->get_rotation()==Vector3(0,0,25));
        CHECK(t->get_scale()==Vector3(-2,3,4));
    }
}
