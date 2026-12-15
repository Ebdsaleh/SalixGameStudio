// QA-006: RealmPortalPanel owns an Editor-facing offscreen viewport and borrows EditorContext's active Realm, selected Camera, renderer and event/GUI services. PortalFixture uses deterministic fake framebuffers for UI/controller cases, NOT a native GPU target.
// Later CRI077 native fixtures create a real Windows SDL/OpenGL context, load generated BMPs and sometimes sample GL framebuffer pixels. Those integrations exercise explicit Planar2D presentation, GL target/session lifetime and authored conversion assets: comments are NOT new pixel validation at this SHA.
// Legacy spatial preview is intentionally distinct from Planar2D opt-in. Unsupported renderer/target, rejected resize, stale Camera or invalid asset must fail without falling back to an unrelated path, mutating gameplay Camera projection or presenting stale/partial pixels.
// Tests for Editor/panels/RealmPortalPanel.
#include "../fixtures/HeadlessGuiFixtures.h"
#include <Editor/panels/RealmPortalPanel.h>
#include <Editor/management/AuthoredRealmBuilder.h>
#include <Editor/events/OnMainCameraChangedEvent.h>
#include <Salix/events/BeforeEntityPurgedEvent.h>
#include <Salix/events/BeforeElementPurgedEvent.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Entity.h>
namespace {
using namespace EditorCri;
struct PortalFixture {PanelContext c; Realm realm; RealmPortalPanel panel;
    PortalFixture(){c.ctx.active_realm=&realm;panel.initialize(&c.ctx);}
    Camera* add_camera(uint64_t n){auto* e=realm.create_entity(id(n),"Camera");return e->add_element<Camera>();}
    void select(uint64_t n){OnMainCameraChangedEvent e(id(n));panel.on_event(e);}
};
}
TEST_SUITE("EditorCRI002_RealmPortalPanel") {
    // QA-006 teaching: A new RealmPortalPanel starts with named window, visible flag, default viewport and no allocated framebuffer.
    TEST_CASE("CRI002 RealmPortalPanel: default identity and viewport") {
        RealmPortalPanel p; CHECK(p.get_name()=="Realm Portal"); CHECK(p.get_framebuffer_id()==0); CHECK(p.get_viewport_size().x==1280); CHECK(p.get_viewport_size().y==720); CHECK(p.get_visibility());
    }

    // QA-006 teaching: Initialize without EditorContext cannot create a native/fake framebuffer or begin render calls.
    TEST_CASE("CRI002 RealmPortalPanel: no context prevents framebuffer creation") {
        RealmPortalPanel p; p.initialize(nullptr); CHECK(p.get_framebuffer_id()==0); p.on_render(); CHECK(p.get_visibility());
    }

    // QA-006 teaching: Missing renderer dependency must stop initialization before target creation, avoiding partially wired panel.
    TEST_CASE("CRI002 RealmPortalPanel: missing renderer leaves framebuffer absent") {
        PanelContext c; c.init.renderer=nullptr; RealmPortalPanel p; p.initialize(&c.ctx); CHECK(c.renderer.creates==0); CHECK(p.get_framebuffer_id()==0);
    }

    // QA-006 teaching: Valid fake offscreen provider receives initial 1280x720 request and supplies the framebuffer ID held by panel.
    TEST_CASE("CRI002 RealmPortalPanel: successful initialization uses probe framebuffer") {
        PortalFixture f; CHECK(f.panel.get_framebuffer_id()==73); CHECK(f.c.renderer.creates==1); CHECK(f.c.renderer.width==1280); CHECK(f.c.renderer.height==720);
    }

    // QA-006 teaching: Without active Realm or when hidden, on_render does not start a target pass or mutate scene state.
    TEST_CASE("CRI002 RealmPortalPanel: no active realm or hidden panel does not render") {
        PortalFixture f; f.c.ctx.active_realm=nullptr; f.panel.on_render(); CHECK(f.c.renderer.begins==0); f.c.ctx.active_realm=&f.realm; f.panel.set_visibility(false); f.panel.on_render(); CHECK(f.c.renderer.begins==0);
    }

    // QA-006 teaching: Empty Realm uses an inactive fallback camera, and fake begin/clear/end calls balance around one target.
    TEST_CASE("CRI002 RealmPortalPanel: empty realm uses fallback camera and balanced render pass") {
        PortalFixture f; f.panel.on_render(); CHECK(f.c.renderer.begins==1); CHECK(f.c.renderer.ends==1); CHECK(f.c.renderer.clears==1); CHECK(f.c.renderer.last_id==73); REQUIRE(f.c.renderer.camera); CHECK_FALSE(f.c.renderer.camera->get_is_active());
    }

    // QA-006 teaching: Explicit main Camera event selects the real Camera component and renderer observes that borrowed pointer.
    TEST_CASE("CRI002 RealmPortalPanel: camera selection activates actual camera") {
        PortalFixture f; auto* camera=f.add_camera(11); REQUIRE(camera); f.select(11); CHECK(f.realm.get_main_camera_entity_id()==id(11)); CHECK(camera->get_is_active()); f.panel.on_render(); CHECK(f.c.renderer.camera==camera);
    }

    // QA-006 teaching: Switching selected Camera deactivates old Camera and renders with only the new active choice.
    TEST_CASE("CRI002 RealmPortalPanel: switching camera deactivates previous camera") {
        PortalFixture f; auto* a=f.add_camera(11); auto* b=f.add_camera(12); REQUIRE(a); REQUIRE(b); f.select(11); f.select(12); CHECK_FALSE(a->get_is_active()); CHECK(b->get_is_active()); f.panel.on_render(); CHECK(f.c.renderer.camera==b);
    }

    // QA-006 teaching: A stored camera GUID resolving to no live Camera is cleared and fallback view used, not dereferenced.
    TEST_CASE("CRI002 RealmPortalPanel: stale camera ID cleared and fallback used") {
        PortalFixture f; f.realm.set_main_camera_entity(id(99)); f.panel.on_render(); CHECK_FALSE(f.realm.get_main_camera_entity_id().is_valid()); REQUIRE(f.c.renderer.camera); CHECK_FALSE(f.c.renderer.camera->get_is_active());
    }

    // QA-006 teaching: Deselecting Camera resets selected GUID and returns preview to fallback without retaining stale pointer.
    TEST_CASE("CRI002 RealmPortalPanel: camera deselection clears active ID and uses fallback") {
        PortalFixture f; auto* a=f.add_camera(11); REQUIRE(a); f.select(11); f.select(0); CHECK_FALSE(a->get_is_active()); CHECK_FALSE(f.realm.get_main_camera_entity_id().is_valid()); f.panel.on_render(); REQUIRE(f.c.renderer.camera); CHECK(f.c.renderer.camera!=a);
    }
}

TEST_SUITE("EditorCRI005_RealmPortalPanel") {
    // QA-006 teaching: Missing GUI service prevents partial render-target creation rather than drawing an invisible viewport.
    TEST_CASE("CRI005 RealmPortalPanel: missing GUI prevents framebuffer and render pass") {
        PanelContext c; Realm realm; c.ctx.active_realm=&realm; c.ctx.gui=nullptr;
        RealmPortalPanel p; p.initialize(&c.ctx); p.on_render();
        CHECK(c.renderer.creates==0); CHECK(c.renderer.begins==0);
    }
    // QA-006 teaching: Missing EventManager aborts initialization safely before any partially allocated framebuffer leaks.
    TEST_CASE("CRI005 RealmPortalPanel: missing event manager prevents partial initialization") {
        PanelContext c; c.ctx.event_manager=nullptr;
        RealmPortalPanel p; p.initialize(&c.ctx);
        CHECK(p.get_framebuffer_id()==0); CHECK(c.renderer.creates==0);
    }
    // QA-006 teaching: Failed framebuffer allocation cannot result in a render pass against ID zero.
    TEST_CASE("CRI005 RealmPortalPanel: failed framebuffer never starts render pass") {
        PanelContext c; Realm realm; c.ctx.active_realm=&realm; c.renderer.result=0;
        RealmPortalPanel p; p.initialize(&c.ctx); p.on_render();
        CHECK(c.renderer.creates==1); CHECK(p.get_framebuffer_id()==0);
        CHECK(c.renderer.begins==0); CHECK(c.renderer.ends==0);
    }
    // QA-006 teaching: Locked and collapsed headless ImGui panel balances disabled/window scopes on every frame.
    TEST_CASE("CRI005 RealmPortalPanel: locked collapsed window keeps disabled stack balanced") {
        GuiFrame gui; PortalFixture f; f.panel.lock();
        for(int i=0;i<2;++i) gui.frame([&]{
            ImGui::SetNextWindowCollapsed(true,ImGuiCond_Always);
            f.panel.on_gui_update();
            CHECK(gui.current->DisabledStackSize==0);
        });
        CHECK(f.panel.is_locked()); CHECK(f.panel.get_visibility());
    }
    // QA-006 teaching: Receiving panel events before initialization cannot dereference missing EditorContext services.
    TEST_CASE("CRI005 RealmPortalPanel: event before initialization is safe") {
        RealmPortalPanel p; OnMainCameraChangedEvent e(id(11)); p.on_event(e);
        CHECK(p.get_framebuffer_id()==0); CHECK(p.get_visibility());
    }
}

#include <Salix/events/sdl/SDLEvent.h>

TEST_SUITE("EditorCRI006_RealmPortalPanel") {
    // QA-006 teaching: Renaming the panel cannot unexpectedly reallocate or replace its framebuffer identity.
    TEST_CASE("CRI006 RealmPortalPanel: name mutation retains framebuffer identity") {
        PortalFixture f; f.panel.set_name("Preview output"); CHECK(f.panel.get_name()=="Preview output"); CHECK(f.panel.get_framebuffer_id()==73);
    }

    // QA-006 teaching: Lock/unlock only changes UI editability and preserves window visibility and target ID.
    TEST_CASE("CRI006 RealmPortalPanel: lock and unlock preserve visibility and framebuffer") {
        PortalFixture f; f.panel.lock(); CHECK(f.panel.is_locked()); f.panel.unlock(); CHECK_FALSE(f.panel.is_locked()); CHECK(f.panel.get_visibility()); CHECK(f.panel.get_framebuffer_id()==73);
    }

    // QA-006 teaching: Viewport size change requests a replacement framebuffer with updated width/height.
    TEST_CASE("CRI006 RealmPortalPanel: viewport update recreates framebuffer for new size") {
        GuiFrame g; PortalFixture f; f.c.renderer.result=74; for(int i=0;i<2;++i)g.frame([&]{ImGui::SetNextWindowSize(ImVec2(500,400),ImGuiCond_Always); f.panel.on_gui_update();}); CHECK(f.c.renderer.deletes>=1); CHECK(f.c.renderer.creates>=2); CHECK(f.panel.get_viewport_size().x<1280); CHECK(f.panel.get_viewport_size().y<720);
    }

    // QA-006 teaching: Legacy spatial preview resize updates selected Camera projection consistently with new viewport dimensions.
    TEST_CASE("CRI006 RealmPortalPanel: viewport resize updates selected camera projection") {
        GuiFrame g; PortalFixture f; auto* camera=f.add_camera(11); REQUIRE(camera); f.select(11); f.c.ctx.main_camera=camera; camera->set_viewport_size(100,100); auto before=camera->get_projection_matrix()[0][0]; for(int i=0;i<2;++i)g.frame([&]{ImGui::SetNextWindowSize(ImVec2(600,300),ImGuiCond_Always);f.panel.on_gui_update();}); CHECK(camera->get_projection_matrix()[0][0]!=before);
    }

    // QA-006 teaching: Missing renderer during on_gui_update leaves previous viewport configuration intact.
    TEST_CASE("CRI006 RealmPortalPanel: missing renderer during GUI update leaves viewport unchanged") {
        GuiFrame g; PortalFixture f; f.c.init.renderer=nullptr; g.frame([&]{ImGui::SetNextWindowSize(ImVec2(400,300),ImGuiCond_Always);f.panel.on_gui_update();}); CHECK(f.c.renderer.creates==1); CHECK(f.panel.get_viewport_size().x==1280);
    }

    // QA-006 teaching: Missing renderer during on_render prevents begin pass rather than using stale target.
    TEST_CASE("CRI006 RealmPortalPanel: missing renderer during render prevents pass") {
        PortalFixture f; f.c.ctx.renderer=nullptr; f.panel.on_render(); CHECK(f.c.renderer.begins==0); CHECK(f.c.renderer.ends==0);
    }

    // QA-006 teaching: Unrelated resize notifications cannot change selected Camera GUID or active identity.
    TEST_CASE("CRI006 RealmPortalPanel: unrelated resize event does not change camera selection") {
        PortalFixture f; auto* camera=f.add_camera(11); REQUIRE(camera); f.select(11); WindowResizeEvent e(20,30); f.panel.on_event(e); f.panel.on_render(); CHECK(f.c.renderer.camera==camera);
    }

    // QA-006 teaching: Entity purge for a different GUID must not clear a valid selected Camera.
    TEST_CASE("CRI006 RealmPortalPanel: entity purge notification for different entity preserves camera") {
        PortalFixture f; auto* camera=f.add_camera(11); REQUIRE(camera); f.select(11); auto* other=f.realm.create_entity(id(12),"Other"); BeforeEntityPurgedEvent e(other); f.panel.on_event(e); f.panel.on_render(); CHECK(f.c.renderer.camera==camera);
    }

    // QA-006 teaching: Element purge for a different component ID must not invalidate selected Camera.
    TEST_CASE("CRI006 RealmPortalPanel: element purge notification for different ID preserves camera") {
        PortalFixture f; auto* camera=f.add_camera(11); REQUIRE(camera); f.select(11); BeforeElementPurgedEvent e(id(99),id(11)); f.panel.on_event(e); f.panel.on_render(); CHECK(f.c.renderer.camera==camera);
    }

    // QA-006 teaching: Camera externally deactivated causes fallback selection in legacy render path rather than a dangling view.
    TEST_CASE("CRI006 RealmPortalPanel: camera deactivated outside panel uses fallback") {
        PortalFixture f; auto* camera=f.add_camera(11); REQUIRE(camera); f.select(11); camera->deactivate(); f.panel.on_render(); REQUIRE(f.c.renderer.camera); CHECK(f.c.renderer.camera!=camera); CHECK(f.c.renderer.begins==f.c.renderer.ends);
    }
}


namespace {
using namespace EditorCri;
struct PortalSprites {
    AssetManager assets; PortalFixture fixture;
    PortalSprites(){assets.initialize(&fixture.c.renderer); REQUIRE(fixture.add_camera(11)); fixture.select(11);}
    Sprite2D* sprite(uint64_t n,const char* path){return add_textured_sprite(fixture.realm,assets,n,path);}
    void render(){fixture.panel.on_render(); CHECK(fixture.c.renderer.begins==fixture.c.renderer.ends);}
    auto& draws(){return fixture.c.renderer.sprites;}
};
}
TEST_SUITE("EditorCRI009_RealmPortalPanel") {
    using namespace EditorCri;
    // QA-006 teaching: Sprite2D texture resolution and PPU produce expected model matrix scale in spatial preview.
    TEST_CASE("CRI009 RealmPortalPanel: textured sprite produces expected scaled model matrix") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].texture==s->get_texture()); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(.8)); CHECK(v.draws()[0].matrix[1][1]==doctest::Approx(.4));
    }

    // QA-006 teaching: Sorting layer determines sprite draw order so texture submissions are stable.
    TEST_CASE("CRI009 RealmPortalPanel: sorting layers control texture draw order") {
        PortalSprites v; auto* a=v.sprite(21,"a.png"); auto* b=v.sprite(22,"b.png"); a->sorting_layer=7; b->sorting_layer=-2; v.render(); REQUIRE(v.draws().size()==2); CHECK(v.draws()[0].texture==b->get_texture()); CHECK(v.draws()[1].texture==a->get_texture());
    }

    // QA-006 teaching: Hidden Entity is excluded from texture queue even if its Sprite2D component itself remains visible.
    TEST_CASE("CRI009 RealmPortalPanel: hidden entity excludes textured sprite") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->get_owner()->set_visible(false); v.sprite(22,"b.png"); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].texture!=s->get_texture());
    }

    // QA-006 teaching: Invisible Sprite2D component is suppressed without hiding the whole owner Entity.
    TEST_CASE("CRI009 RealmPortalPanel: hidden component is excluded independently of entity") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->set_visibility(false); v.render(); CHECK(v.draws().empty()); CHECK(s->get_owner()->is_visible());
    }

    // QA-006 teaching: A Sprite2D with no resolved texture produces no legacy texture draw call.
    TEST_CASE("CRI009 RealmPortalPanel: component with no texture is excluded") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->load_texture(&v.assets,""); CHECK(s->get_texture()==nullptr); v.render(); CHECK(v.draws().empty());
    }

    // QA-006 teaching: Horizontal/vertical flip flags reverse the intended local matrix axes without changing texture ownership.
    TEST_CASE("CRI009 RealmPortalPanel: flip flags reverse local matrix axes") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->flip_h=true; s->flip_v=true; v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(-.8)); CHECK(v.draws()[0].matrix[1][1]==doctest::Approx(-.4));
    }

    // QA-006 teaching: Local sprite offset combines with parent/Entity position using authored coordinate semantics.
    TEST_CASE("CRI009 RealmPortalPanel: sprite offset combines with entity position") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->get_owner()->get_transform()->set_position(3,4,5); s->offset=Vector2(2,-1); v.render(); REQUIRE(v.draws().size()==1); const auto& m=v.draws()[0].matrix; CHECK(m[3][0]==doctest::Approx(5)); CHECK(m[3][1]==doctest::Approx(3)); CHECK(m[3][2]==doctest::Approx(5));
    }

    // QA-006 teaching: Pivot offset changes quad placement before world translation; geometry must not use default centre unconditionally.
    TEST_CASE("CRI009 RealmPortalPanel: pivot shifts local geometry before translation") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->pivot=Vector2(0,1); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[3][0]==doctest::Approx(.4)); CHECK(v.draws()[0].matrix[3][1]==doctest::Approx(-.2));
    }

    // QA-006 teaching: Sprite-local angle and tint must reach the selected renderer without being discarded.
    TEST_CASE("CRI009 RealmPortalPanel: local rotation and tint reach renderer") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->local_rotation=90; s->color=Color(.2f,.3f,.4f,.5f); v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][1]==doctest::Approx(.8)); CHECK(v.draws()[0].matrix[1][0]==doctest::Approx(-.4)); CHECK(v.draws()[0].color==s->color);
    }

    // QA-006 teaching: Full Entity scale is applied only when the sprite explicitly opts into the complete Entity transform.
    TEST_CASE("CRI009 RealmPortalPanel: entity scale only applied when full entity transform requested") {
        PortalSprites v; auto* s=v.sprite(21,"a.png"); s->get_owner()->get_transform()->set_scale(2,3,1); s->use_entity_rotation=true; v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(1.6)); CHECK(v.draws()[0].matrix[1][1]==doctest::Approx(1.2)); v.draws().clear(); s->use_entity_rotation=false; v.render(); REQUIRE(v.draws().size()==1); CHECK(v.draws()[0].matrix[0][0]==doctest::Approx(.8));
    }
}


namespace {
using namespace EditorCri;
struct PortalLockFixture {
    GuiFrame g; PortalFixture f; ImVec2 target{};
    void frame() {g.draw([&]{f.panel.draw_lock_button_for_testing();auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();target=ImVec2((a.x+b.x)*.5f,(a.y+b.y)*.5f);});}
    void click(){frame();frame();auto pos=target;auto& io=ImGui::GetIO();io.AddMousePosEvent(pos.x,pos.y);frame();io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();}
};
}
TEST_SUITE("EditorCRI011_RealmPortalPanel") {
    using namespace EditorCri;
    // QA-006 teaching: A main-camera event with no active Realm cannot rewrite previous valid selection.
    TEST_CASE("CRI011 RealmPortalPanel: main-camera event without active realm cannot alter previous selection") {
        PortalFixture f;auto* c=f.add_camera(11);f.select(11);f.c.ctx.active_realm=nullptr;f.select(99);CHECK(f.panel.get_game_camera_for_testing()==c);CHECK(f.realm.get_main_camera_entity_id()==id(11));
    }

    // QA-006 teaching: Purging selected camera's owning Entity clears borrowed Camera pointer before it becomes invalid.
    TEST_CASE("CRI011 RealmPortalPanel: matching entity purge clears borrowed camera pointer") {
        PortalFixture f;auto* c=f.add_camera(11);f.select(11);REQUIRE(f.panel.get_game_camera_for_testing()==c);BeforeEntityPurgedEvent e(c->get_owner());f.panel.on_event(e);CHECK(f.panel.get_game_camera_for_testing()==nullptr);
    }

    // QA-006 teaching: Purging selected Camera element also clears the panel's borrowed pointer and related selection.
    TEST_CASE("CRI011 RealmPortalPanel: matching element purge clears borrowed camera pointer") {
        PortalFixture f;auto* c=f.add_camera(11);f.select(11);REQUIRE(f.panel.get_game_camera_for_testing()==c);BeforeElementPurgedEvent e(c->get_id(),id(11));f.panel.on_event(e);CHECK(f.panel.get_game_camera_for_testing()==nullptr);
    }

    // QA-006 teaching: Purge events when no Camera is selected are safe no-ops, not new fallback allocations.
    TEST_CASE("CRI011 RealmPortalPanel: purge events without current camera remain inert") {
        PortalFixture f;auto* e=f.realm.create_entity(id(11),"Other");BeforeEntityPurgedEvent a(e);BeforeElementPurgedEvent b(id(99),id(11));f.panel.on_event(a);f.panel.on_event(b);CHECK(f.panel.get_game_camera_for_testing()==nullptr);CHECK_FALSE(f.realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Switching active Realm replaces borrowed Camera reference with one belonging to current Realm on render.
    TEST_CASE("CRI011 RealmPortalPanel: camera pointer updates to new active realm on render") {
        PortalFixture f;auto* a=f.add_camera(11);f.select(11);Realm other;auto* b=other.create_entity(id(12),"Camera")->add_element<Camera>();REQUIRE(b);other.set_active_camera_entity(id(12));f.c.ctx.active_realm=&other;f.panel.on_render();CHECK(f.panel.get_game_camera_for_testing()==b);CHECK(f.c.renderer.camera==b);CHECK(f.c.renderer.camera!=a);f.c.ctx.active_realm=&f.realm;
    }

    // QA-006 teaching: A real headless ImGui click on lock icon changes panel lock flag without changing frame target.
    TEST_CASE("CRI011 RealmPortalPanel: lock button click locks panel") {
        PortalLockFixture x;x.click();CHECK(x.f.panel.is_locked());CHECK(x.f.panel.get_visibility());
    }

    // QA-006 teaching: Clicking lock icon again restores editability with unchanged visibility and selected Camera.
    TEST_CASE("CRI011 RealmPortalPanel: second lock button click unlocks panel") {
        PortalLockFixture x;x.click();REQUIRE(x.f.panel.is_locked());x.click();CHECK_FALSE(x.f.panel.is_locked());
    }

    // QA-006 teaching: Locked portal retains an interactive unlock button even while other panel content is disabled.
    TEST_CASE("CRI011 RealmPortalPanel: locked portal can unlock through its own button") {
        PortalLockFixture x;x.f.panel.lock();x.click();CHECK_FALSE(x.f.panel.is_locked());
    }

    // QA-006 teaching: Lock button interaction must not itself trigger native render pass or framebuffer recreation.
    TEST_CASE("CRI011 RealmPortalPanel: lock input does not start render pass or reallocate framebuffer") {
        PortalLockFixture x;x.click();CHECK(x.f.c.renderer.creates==1);CHECK(x.f.c.renderer.begins==0);CHECK(x.f.panel.get_framebuffer_id()==73);
    }

    // QA-006 teaching: A valid framebuffer texture ID is submitted to the ImGui draw list rather than silently omitted.
    TEST_CASE("CRI011 RealmPortalPanel: valid framebuffer texture is submitted to ImGui draw list") {
        GuiFrame g;PortalFixture f;f.c.renderer.framebuffer_texture=ImTextureID(77);for(int i=0;i<2;++i)g.frame([&]{ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);ImGui::SetNextWindowSize(ImVec2(500,400),ImGuiCond_Always);f.panel.on_gui_update();});auto* data=ImGui::GetDrawData();REQUIRE(data);bool found=false;for(int i=0;i<data->CmdListsCount;++i)for(const auto& cmd:data->CmdLists[i]->CmdBuffer)if(cmd.GetTexID()==ImTextureID(77))found=true;CHECK(found);CHECK(g.current->StyleVarStack.Size==0);
    }
}

#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
TEST_SUITE("CRI071d") {
    // QA-006 teaching: Renderer offering only offscreen targets but no IRenderer3D cannot execute spatial Realm pass; normal spatial probe recovers.
    TEST_CASE("RealmPortal rejects nonspatial rendering and recovers with spatial probe") {
        PortalFixture f;
        auto* camera = f.add_camera(11);
        REQUIRE(camera);
        f.select(11);
        MockTargetRenderer nonspatial;
        f.c.ctx.renderer = &nonspatial;
        f.panel.on_render();
        CHECK(nonspatial.begin_render_pass_calls == 0);
        CHECK(nonspatial.end_render_pass_calls == 0);
        CHECK(nonspatial.clear_calls == 0);
        Salix::IRenderer* common = &nonspatial;
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
        f.c.ctx.renderer = &f.c.renderer;
        f.panel.on_render();
        CHECK(f.c.renderer.begins == 1);
        CHECK(f.c.renderer.ends == 1);
        CHECK(f.c.renderer.camera == camera);
    }
}

TEST_SUITE("CRI071g") {
    // QA-006 teaching: A spatial renderer without IRenderTargetProvider cannot draw offscreen Portal preview; compatible target provider recovers.
    TEST_CASE("RealmPortal spatial renderer without offscreen support skips pass") {
        PortalFixture f;
        MockSpatialRenderer spatial_only;
        f.c.ctx.renderer = &spatial_only;
        f.panel.on_render();
        CHECK(spatial_only.clear_calls == 0);
        CHECK(spatial_only.active_camera == nullptr);
        CHECK(spatial_only.matrix_sprite_calls == 0);
        f.c.ctx.renderer = &f.c.renderer;
        f.panel.on_render();
        CHECK(f.c.renderer.begins == 1);
        CHECK(f.c.renderer.ends == 1);
    }
}

#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/rendering/DummyCamera.h>
#include <Salix/window/WindowConfig.h>
#include <Salix/ecs/RenderableElement.h>
#include <cmath>
#include <cstdlib>

namespace {
using namespace EditorCri;
struct Cri077dOtherRenderable final : Salix::RenderableElement {
    const char* get_class_name() const override {return "OtherRenderable";}
    void on_load(const Salix::InitContext&) override {}
    void render(Salix::IRenderer*) override {}
};
struct Cri077dSDL {
    std::string previous;
    bool had=false, ready=false;
    Cri077dSDL() {
        if (const char* v=SDL_getenv("SDL_VIDEODRIVER")) {had=true;previous=v;}
        SDL_Quit();
#ifdef _WIN32
        SDL_setenv("SDL_VIDEODRIVER","windows",1);
#endif
        ready=SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0;
    }
    ~Cri077dSDL() {
        SDL_Quit();
        if (had) SDL_setenv("SDL_VIDEODRIVER",previous.c_str(),1);
#ifdef _WIN32
        else _putenv_s("SDL_VIDEODRIVER","");
#endif
    }
};
std::filesystem::path cri077d_shaders() {
    namespace fs=std::filesystem;
    auto root=fs::absolute(fs::path(__FILE__)).parent_path();
    while (root.has_parent_path() && root.parent_path()!=root &&
           !fs::exists(root/"Assets/Shaders")) root=root.parent_path();
    REQUIRE(fs::is_directory(root/"Assets/Shaders"));
    return root/"Assets/Shaders";
}
}

TEST_SUITE("CRI077d1") {
    // QA-006 teaching: Planar2D opt-in refuses a fake/non-native target without fallback to spatial/legacy drawing or Camera mutation; GUI must not show stale texture.
    TEST_CASE("Planar Portal rejects nonnative target without legacy fallback or camera mutation") {
        PortalSprites v;
        auto& f=v.fixture;
        v.sprite(21,"a.png");
        f.c.ctx.project_config.rendering_settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        f.panel.on_render();
        CHECK_FALSE(f.panel.has_planar_frame_for_testing());
        CHECK(v.draws().empty());
        CHECK(f.c.renderer.begins==0);
        CHECK(f.c.renderer.planar_sprite_calls==0);
        CHECK(f.realm.get_main_camera_entity_id()==EditorCri::id(11));
        // The GUI must not display an old framebuffer after a rejection.
        EditorCri::GuiFrame g;
        f.c.renderer.framebuffer_texture=ImTextureID(77);
        for(int i=0;i<2;++i) g.frame([&]{
            ImGui::SetNextWindowSize(ImVec2(500,400),ImGuiCond_Always);
            f.panel.on_gui_update();
        });
        auto* data=ImGui::GetDrawData();
        REQUIRE(data);
        bool found=false;
        for(int i=0;i<data->CmdListsCount;++i)
            for(const auto& cmd:data->CmdLists[i]->CmdBuffer)
                if(cmd.GetTexID()==ImTextureID(77)) found=true;
        CHECK_FALSE(found);
        // Legacy remains independently available on the existing path.
        f.c.ctx.project_config.rendering_settings.intent=Salix::ProjectRenderingIntent::Legacy;
        v.render();
        REQUIRE(v.draws().size()==1);
    }
    // QA-006 teaching: Planar Portal viewport resize must not rewrite gameplay Camera projection matrix, unlike legacy spatial viewport policy.
    TEST_CASE("Planar Portal resize does not change the selected Camera projection") {
        EditorCri::GuiFrame g;
        PortalFixture f;
        auto* camera=f.add_camera(11);
        REQUIRE(camera);
        f.select(11);
        f.c.ctx.main_camera=camera;
        f.c.ctx.project_config.rendering_settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        camera->set_viewport_size(100,100);
        const auto before=camera->get_projection_matrix();
        for(int i=0;i<2;++i) g.frame([&]{
            ImGui::SetNextWindowSize(ImVec2(600,300),ImGuiCond_Always);
            f.panel.on_gui_update();
        });
        CHECK(f.c.renderer.creates>=2);
        CHECK(camera->get_projection_matrix()==before);
        CHECK_FALSE(f.panel.has_planar_frame_for_testing());
    }
    // QA-006 teaching: Real OpenGL frame/texture fixture validates planar framebuffer pixel output, scoped PPU and selected Camera policy against actual native target.
    TEST_CASE("Planar Portal renders actual OpenGL framebuffer pixels with scoped density and Camera policy") {
        const auto shaders=cri077d_shaders();
        EditorCri::TempRealm temp;
        EditorCri::ScopedWorkingDir working(temp);
        namespace fs=std::filesystem;
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        Salix::OpenGLRenderer renderer;
        Salix::WindowConfig config; config.title="CRI077d1 Portal"; config.width=128; config.height=96;
        REQUIRE(renderer.initialize(config));
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        const auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        REQUIRE(read);
        REQUIRE(get);
        const auto image=fs::absolute("Green.bmp");
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,0,255,0,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        EditorCri::PanelContext c;
        Salix::Realm realm;
        Salix::RealmPortalPanel panel;
        c.init.renderer=&renderer;
        c.ctx.renderer=&renderer;
        c.ctx.active_realm=&realm;
        auto& settings=c.ctx.project_config.rendering_settings;
        settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        settings.logical_width=32;settings.logical_height=64;settings.pixels_per_unit=10;
        auto* sprite=EditorCri::add_textured_sprite(realm,assets,21,image.string().c_str());
        sprite->get_owner()->get_transform()->set_position(1.6f,3.2f,0);
        panel.initialize(&c.ctx);
        REQUIRE(panel.get_framebuffer_id()!=0);
        Salix::DummyCamera previous_camera;
        renderer.set_active_camera(&previous_camera);
        renderer.set_pixels_per_unit(23);
        renderer.set_viewport(3,4,100,80);
        const auto sample=[&](int x,int y,int r,int g,int b){
            renderer.begin_render_pass(panel.get_framebuffer_id());
            unsigned char rgba[4]{};
            read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
            renderer.end_render_pass();
            CHECK(std::abs(int(rgba[0])-r)<=2);
            CHECK(std::abs(int(rgba[1])-g)<=2);
            CHECK(std::abs(int(rgba[2])-b)<=2);
        };
        auto* camera=realm.create_entity(EditorCri::id(11),"Camera")->add_element<Salix::Camera>();
        REQUIRE(camera);
        camera->get_owner()->get_transform()->set_position(1.6f,3.2f,10);
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera->set_orthographic_size(6.4f);
        camera->set_viewport_size(100,100);
        const auto projection=camera->get_projection_matrix();
        const auto check_state=[&]{
            CHECK(renderer.get_pixels_per_unit()==23);
            CHECK(renderer.get_active_camera()==&previous_camera);
            CHECK(renderer.get_current_framebuffer_binding()==0);
            GLint viewport[4]{};
            get(GL_VIEWPORT,viewport);
            CHECK(viewport[0]==3);CHECK(viewport[1]==4);
            CHECK(viewport[2]==100);CHECK(viewport[3]==80);
        };
        panel.on_render();
        REQUIRE(panel.has_planar_frame_for_testing());
        sample(640,360,0,255,0);
        sample(0,360,0,0,0);
        // At descriptor PPU the sprite is 90 drawable pixels wide, not
        // the smaller sprite that the previous renderer density produces.
        sample(610,360,0,255,0);
        check_state();
        realm.set_active_camera_entity(EditorCri::id(11));
        panel.on_render();
        REQUIRE(panel.has_planar_frame_for_testing());
        sample(640,360,0,255,0);
        CHECK(camera->get_projection_matrix()==projection);
        check_state();
        camera->set_projection_mode(Salix::ProjectionMode::Perspective);
        panel.on_render();
        CHECK_FALSE(panel.has_planar_frame_for_testing());
        CHECK(realm.get_main_camera_entity_id()==EditorCri::id(11));
        check_state();
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        auto* unsupported=realm.create_entity("Unsupported")->add_element<Cri077dOtherRenderable>();
        REQUIRE(unsupported);
        panel.on_render();
        CHECK_FALSE(panel.has_planar_frame_for_testing());
        check_state();
        unsupported->set_visibility(false);
        panel.on_render();
        REQUIRE(panel.has_planar_frame_for_testing());
        sample(640,360,0,255,0);
        check_state();
        // Unresolved selection must not be erased or replaced with default framing.
        realm.set_main_camera_entity(EditorCri::id(99));
        panel.on_render();
        CHECK_FALSE(panel.has_planar_frame_for_testing());
        CHECK(realm.get_main_camera_entity_id()==EditorCri::id(99));
        check_state();
        renderer.set_active_camera(nullptr);
        renderer.delete_framebuffer(panel.get_framebuffer_id());
    }
}


#include <Editor/panels/RealmDesignerPanel.h>
#include <Editor/camera/EditorCamera.h>
#include <Salix/ecs/BoxCollider.h>
#include <array>

TEST_SUITE("CRI077d2a") {
    // QA-006 teaching: Matched planar Designer/Portal native GL pixel readback must agree for asymmetric sprite quadrant orientation and flips.
    TEST_CASE("Designer and Portal native GL pixels agree for matched XY view and asymmetric sprite flips") {
        const auto shaders=cri077d_shaders();
        EditorCri::TempRealm temp;
        EditorCri::ScopedWorkingDir working(temp);
        namespace fs=std::filesystem;
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        Salix::OpenGLRenderer renderer;
        Salix::WindowConfig config;
        config.title="CRI077d2a Designer and Portal";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        REQUIRE(read);

        // Four opaque quadrants distinguish both texture axes, unlike
        // the solid green fixture used in the earlier Portal test.
        using RGB=std::array<unsigned char,3>;
        const RGB red{255,0,0},green{0,255,0},blue{0,0,255},yellow{255,255,0};
        const std::array<RGB,4> colours{red,green,blue,yellow};
        const auto image=fs::absolute("Quadrants.bmp");
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        for(int i=0;i<4;++i) {
            SDL_Rect rect{(i%2)*4,(i/2)*4,4,4};
            const auto& rgb=colours[i];
            REQUIRE(SDL_FillRect(surface.get(),&rect,
                SDL_MapRGBA(surface->format,rgb[0],rgb[1],rgb[2],255))==0);
        }
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);

        Salix::AssetManager assets;
        assets.initialize(&renderer);
        EditorCri::PanelContext c;
        c.init.renderer=&renderer;
        c.ctx.renderer=&renderer;
        c.ctx.asset_manager=&assets;
        c.ctx.grid_settings.snap_enabled=false;
        auto& settings=c.ctx.project_config.rendering_settings;
        settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        settings.logical_width=128;settings.logical_height=72;settings.pixels_per_unit=10;
        Salix::EditorCamera editor_camera;
        editor_camera.initialize(&c.ctx);
        editor_camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        editor_camera.set_orthographic_size(7.2f);
        editor_camera.set_viewport_size(1280,720);
        // Away from the legacy diagnostic cube and picking ray.
        editor_camera.get_transform()->set_position(20,20,10);
        editor_camera.get_transform()->set_rotation(0,0,0);
        c.ctx.editor_camera=&editor_camera;
        Salix::RealmDesignerPanel designer;
        Salix::RealmPortalPanel portal;
        designer.initialize(&c.ctx);
        REQUIRE(c.ctx.preview_realm);
        c.ctx.active_realm=c.ctx.preview_realm.get();
        auto& realm=*c.ctx.preview_realm;
        portal.initialize(&c.ctx);
        REQUIRE(designer.get_framebuffer_id()!=0);
        REQUIRE(portal.get_framebuffer_id()!=0);
        REQUIRE(designer.get_framebuffer_id()!=portal.get_framebuffer_id());

        auto* sprite=EditorCri::add_textured_sprite(realm,assets,21,image.string().c_str());
        sprite->pivot=Salix::Vector2(0,0);
        sprite->color=Salix::Color(1,1,1,1);
        sprite->use_entity_rotation=false;
        // Top-left anchor: expected resolved centre is (20,20).
        sprite->get_owner()->get_transform()->set_position(19.6f,20.4f,0);
        auto* camera=realm.create_entity(EditorCri::id(11),"Gameplay camera")->add_element<Salix::Camera>();
        REQUIRE(camera);
        camera->get_owner()->get_transform()->set_position(20,20,10);
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera->set_orthographic_size(7.2f);
        camera->set_viewport_size(100,100);
        realm.set_active_camera_entity(EditorCri::id(11));
        // Entity creates a BoxCollider even for the gameplay Camera.
        // Designer draws visible collider triangles in wireframe, including
        // their diagonals; Portal intentionally does not draw editing overlays.
        // Isolate the sprite-only contract without removing the colliders
        // or changing production rendering/picking behavior.
        auto* sprite_box=sprite->get_owner()->get_element<Salix::BoxCollider>();
        auto* camera_box=camera->get_owner()->get_element<Salix::BoxCollider>();
        REQUIRE(sprite_box);
        REQUIRE(camera_box);
        sprite_box->set_visibility(false);
        camera_box->set_visibility(false);
        CHECK_FALSE(sprite_box->is_visible());
        CHECK_FALSE(camera_box->is_visible());
        const auto gameplay_projection=camera->get_projection_matrix();
        const auto editor_projection=editor_camera.get_projection_matrix();
        renderer.set_pixels_per_unit(23);

        const auto sample=[&](uint32_t target,int x,int y){
            renderer.begin_render_pass(target);
            std::array<unsigned char,4> pixel{};
            read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());
            renderer.end_render_pass();
            return RGB{pixel[0],pixel[1],pixel[2]};
        };
        const auto check_rgb=[](const char* comparison,const RGB& actual,const RGB& expected){
            INFO(comparison);
            INFO("actual RGB = (" << int(actual[0]) << "," << int(actual[1]) << "," << int(actual[2])
                 << "), expected RGB = (" << int(expected[0]) << "," << int(expected[1]) << "," << int(expected[2]) << ")");
            for(int channel=0;channel<3;++channel) {
                CAPTURE(channel);
                CHECK(std::abs(int(actual[channel])-int(expected[channel]))<=2);
            }
        };
        for(int flip=0;flip<4;++flip) {
            CAPTURE(flip);
            sprite->flip_h=(flip&1)!=0;
            sprite->flip_v=(flip&2)!=0;
            designer.on_render();
            REQUIRE_FALSE(designer.has_incomplete_planar_content_for_testing());
            portal.on_render();
            REQUIRE(portal.has_planar_frame_for_testing());
            // Descriptor density yields an 80x80 quad around (640,360).
            // Samples well inside each quadrant avoid interpolation edges.
            for(int quadrant=0;quadrant<4;++quadrant) {
                CAPTURE(quadrant);
                const int x=(quadrant&1)?660:620;
                const int y=(quadrant&2)?340:380; // GL bottom-left origin
                const auto d=sample(designer.get_framebuffer_id(),x,y);
                const auto p=sample(portal.get_framebuffer_id(),x,y);
                CAPTURE(x);
                CAPTURE(y);
                check_rgb("Portal vs expected",p,colours[quadrant^flip]);
                check_rgb("Designer vs expected",d,colours[quadrant^flip]);
                check_rgb("Designer vs Portal",d,p);
            }
            // Outside the quad each panel has its own intended background.
            check_rgb("Designer background",sample(designer.get_framebuffer_id(),590,380),RGB{26,26,51});
            check_rgb("Portal background",sample(portal.get_framebuffer_id(),590,380),RGB{0,0,0});
            CHECK(renderer.get_pixels_per_unit()==23);
            CHECK(renderer.get_current_framebuffer_binding()==0);
            CHECK(renderer.get_active_camera()==&editor_camera);
            CHECK(camera->get_projection_matrix()==gameplay_projection);
            CHECK(editor_camera.get_projection_matrix()==editor_projection);
            CHECK(realm.get_main_camera_entity_id()==EditorCri::id(11));
        }
        renderer.set_active_camera(nullptr);
        renderer.delete_framebuffer(portal.get_framebuffer_id());
        renderer.delete_framebuffer(designer.get_framebuffer_id());
    }
}


TEST_SUITE("CRI077d5a") {
    // QA-006 teaching: Shared native planar presenter preserves sorting layer, alpha tint and geometric picking under overlapping sprites in both Editor views.
    TEST_CASE("Native planar Designer and Portal agree on overlapping sprite layers, tint alpha and geometric picking") {
        using namespace Salix;
        using namespace EditorCri;
        namespace fs=std::filesystem;
        const auto shaders=cri077d_shaders();
        TempRealm temp;
        ScopedWorkingDir working(temp);
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        OpenGLRenderer renderer;
        WindowConfig config;
        config.title="CRI077d5a Planar overlap";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        REQUIRE(read);

        // Solid opaque white texels isolate layer and tint-alpha composition.
        const auto image=fs::absolute("White.bmp");
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,255,255,255,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);

        AssetManager assets;
        assets.initialize(&renderer);
        PanelContext c;
        c.init.renderer=&renderer;
        c.ctx.renderer=&renderer;
        c.ctx.asset_manager=&assets;
        c.ctx.grid_settings.snap_enabled=false;
        auto& settings=c.ctx.project_config.rendering_settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        settings.logical_width=128;settings.logical_height=72;settings.pixels_per_unit=10;
        EditorCamera editor_camera;
        editor_camera.initialize(&c.ctx);
        editor_camera.set_planar_authoring_mode(true);
        REQUIRE(editor_camera.is_planar_authoring_mode());
        editor_camera.focus_on(glm::vec3(20,20,0));
        editor_camera.set_viewport_size(1280,720);
        editor_camera.set_orthographic_size(7.2f);
        c.ctx.editor_camera=&editor_camera;
        RealmDesignerPanel designer;
        RealmPortalPanel portal;
        designer.initialize(&c.ctx);
        REQUIRE(c.ctx.preview_realm);
        c.ctx.active_realm=c.ctx.preview_realm.get();
        auto& realm=*c.ctx.preview_realm;
        portal.initialize(&c.ctx);
        REQUIRE(designer.get_framebuffer_id()!=0);
        REQUIRE(portal.get_framebuffer_id()!=0);
        REQUIRE(designer.get_framebuffer_id()!=portal.get_framebuffer_id());

        const auto add=[&](uint64_t n,float z,int layer,const Color& tint) {
            // Author identity for picking, and explicitly create the live
            // fixture as in the existing PlanarPickingFixture.
            auto a=entity(n,"Layered sprite");
            auto t=element("Transform",1000+n,"{position: {x: 20,y: 20,z: 0}, rotation: {x: 0,y: 0,z: 0}, scale: {x: 1,y: 1,z: 1}}");
            t.owner_id=a.id;t.data["position"]["z"]=z;a.elements.push_back(t);
            auto e=element("Sprite2D",2000+n,"{name: Sprite2D}");
            e.owner_id=a.id;a.elements.push_back(e);
            c.ctx.editor_realm_manager->add_entity(a);
            auto* sprite=add_textured_sprite(realm,assets,n,image.string().c_str());
            sprite->use_entity_rotation=false;
            sprite->get_owner()->get_transform()->set_position(20,20,z);
            sprite->set_sorting_layer(layer);
            sprite->color=tint;
            auto* box=sprite->get_owner()->get_element<BoxCollider>();
            REQUIRE(box);box->set_visibility(false);
            return sprite;
        };
        // Deliberately insert high layer first, then lower layer, then a
        // tied high layer. Nearer Z must not win over painter order.
        auto* green=add(21,-2,5,Color(0,1,0,1));
        auto* red=add(22,2,0,Color(1,0,0,1));
        auto* blue=add(23,-3,5,Color(0,0,1,1));
        auto* camera=realm.create_entity(id(11),"Gameplay camera")->add_element<Camera>();
        REQUIRE(camera);
        camera->get_owner()->get_transform()->set_position(20,20,10);
        camera->set_projection_mode(ProjectionMode::Orthographic);
        camera->set_orthographic_size(7.2f);
        camera->set_viewport_size(100,100);
        realm.set_active_camera_entity(id(11));
        auto* box=camera->get_owner()->get_element<BoxCollider>();
        REQUIRE(box);box->set_visibility(false);
        const auto gameplay_projection=camera->get_projection_matrix();
        const auto editor_projection=editor_camera.get_projection_matrix();
        renderer.set_pixels_per_unit(23);

        using RGB=std::array<unsigned char,3>;
        const auto sample=[&](uint32_t target,int x,int y) {
            renderer.begin_render_pass(target);
            std::array<unsigned char,4> pixel{};
            read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());
            renderer.end_render_pass();
            return RGB{pixel[0],pixel[1],pixel[2]};
        };
        const auto check_rgb=[](const char* label,const RGB& actual,const RGB& expected) {
            INFO(label);
            INFO("actual RGB = (" << int(actual[0]) << "," << int(actual[1]) << "," << int(actual[2])
                 << "), expected RGB = (" << int(expected[0]) << "," << int(expected[1]) << "," << int(expected[2]) << ")");
            for(int channel=0;channel<3;++channel) {
                CAPTURE(channel);
                CHECK(std::abs(int(actual[channel])-int(expected[channel]))<=2);
            }
        };
        const auto verify=[&](const char* stage,const RGB& expected,uint64_t picked) {
            INFO(stage);
            designer.on_render();
            REQUIRE_FALSE(designer.has_incomplete_planar_content_for_testing());
            portal.on_render();
            REQUIRE(portal.has_planar_frame_for_testing());
            const auto d=sample(designer.get_framebuffer_id(),640,360);
            const auto p=sample(portal.get_framebuffer_id(),640,360);
            check_rgb("Designer vs expected",d,expected);
            check_rgb("Portal vs expected",p,expected);
            check_rgb("Designer vs Portal",d,p);
            check_rgb("Designer background",sample(designer.get_framebuffer_id(),590,360),RGB{26,26,51});
            check_rgb("Portal background",sample(portal.get_framebuffer_id(),590,360),RGB{0,0,0});
            // Same pixel center as GL readback, accounting for the image's
            // top-left origin and an arbitrary offset in the GUI.
            designer.pick_at_for_testing(ImVec2(660.5f,389.5f),ImVec2(20,30),ImVec2(1300,750),false);
            CHECK(c.ctx.selected_entity_id==id(picked));
            CHECK(c.ctx.selected_entity==realm.get_entity_by_id(id(picked)));
            CHECK(renderer.get_pixels_per_unit()==23);
            CHECK(renderer.get_current_framebuffer_binding()==0);
            CHECK(renderer.get_active_camera()==&editor_camera);
            CHECK(camera->get_projection_matrix()==gameplay_projection);
            CHECK(editor_camera.get_projection_matrix()==editor_projection);
            CHECK(realm.get_main_camera_entity_id()==id(11));
        };
        verify("Equal layer: later insertion wins despite farther Z",RGB{0,0,255},23);
        blue->color=Color(0,0,1,.5f);
        verify("Half-alpha blue over opaque green",RGB{0,128,128},23);
        blue->color=Color(0,0,1,0);
        verify("Zero tint alpha is invisible and not pickable",RGB{0,255,0},21);
        blue->color=Color(0,0,1,1);
        blue->set_visibility(false);
        verify("Hidden sprite is not drawn or picked",RGB{0,255,0},21);
        red->set_sorting_layer(6);
        verify("Layer edit takes priority over earlier ordering",RGB{255,0,0},22);
        red->get_owner()->set_visible(false);
        blue->set_visibility(true);
        verify("Hidden owner and recovered sprite",RGB{0,0,255},23);
        green->set_sorting_layer(7);
        verify("Live layer change restores green as topmost",RGB{0,255,0},21);
        // CRI077d5e: finite authored Z must not clip a planar sprite
        // or change stable painter order. Both cameras remain unchanged.
        green->get_owner()->get_transform()->set_position(20,20,2000);
        verify("Top layer behind editor camera still draws and picks",RGB{0,255,0},21);
        CHECK(green->get_owner()->get_transform()->get_position()==Vector3(20,20,2000));
        green->get_owner()->get_transform()->set_position(20,20,-2000);
        verify("Top layer beyond editor far plane still draws and picks",RGB{0,255,0},21);
        CHECK(green->get_owner()->get_transform()->get_position()==Vector3(20,20,-2000));
        blue->get_owner()->get_transform()->set_position(20,20,2000);
        blue->set_sorting_layer(8);
        blue->color=Color(0,0,1,.5f);
        verify("Extreme opposite Z values still blend in painter order",RGB{0,128,128},23);
        CHECK(blue->get_owner()->get_transform()->get_position()==Vector3(20,20,2000));
        CHECK(green->get_owner()->get_transform()->get_position()==Vector3(20,20,-2000));
        renderer.set_active_camera(nullptr);
        renderer.delete_framebuffer(portal.get_framebuffer_id());
        renderer.delete_framebuffer(designer.get_framebuffer_id());
    }
}


TEST_SUITE("CRI077d5c") {
    // QA-006 teaching: Source texture alpha and tint multiplication control rendered pixels while texture flips do not change geometric selection.
    TEST_CASE("Native planar texture alpha, tint multiplication and flips preserve geometric selection") {
        using namespace Salix;
        using namespace EditorCri;
        namespace fs=std::filesystem;
        const auto shaders=cri077d_shaders();
        TempRealm temp;
        ScopedWorkingDir working(temp);
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        OpenGLRenderer renderer;
        WindowConfig config;
        config.title="CRI077d5c Texture alpha";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        REQUIRE(read);

        // Solid opaque white texels isolate layer and tint-alpha composition.
        const auto image=fs::absolute("White.bmp");
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,255,255,255,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);

        // A generated 8x8 RGBA PNG, white RGB throughout, with alpha
        // quadrants (top-left, top-right, bottom-left, bottom-right):
        // 0, 128, 255, 64. Embed the lossless fixture to avoid new
        // dependencies, external assets or BMP alpha ambiguity.
        const unsigned char png[]={
            0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a,0x00,0x00,0x00,0x0d,
            0x49,0x48,0x44,0x52,0x00,0x00,0x00,0x08,0x00,0x00,0x00,0x08,
            0x08,0x06,0x00,0x00,0x00,0xc4,0x0f,0xbe,0x8b,0x00,0x00,0x00,
            0x23,0x49,0x44,0x41,0x54,0x78,0x9c,0x63,0xfc,0xff,0xff,0x3f,
            0x03,0x1a,0x68,0x40,0xe6,0x30,0xa1,0xcb,0xa2,0x03,0xca,0x15,
            0xb0,0x30,0x30,0x30,0xa0,0x3b,0xc2,0x91,0xce,0x6e,0x00,0x00,
            0x2f,0x6a,0x04,0xcf,0xda,0xe5,0x35,0x9d,0x00,0x00,0x00,0x00,
            0x49,0x45,0x4e,0x44,0xae,0x42,0x60,0x82
        };
        const auto alpha_image=fs::absolute("AlphaQuadrants.png");
        {
            std::ofstream out(alpha_image,std::ios::binary);
            out.write(reinterpret_cast<const char*>(png),sizeof(png));
            out.close();
            REQUIRE(out.good());
        }

        AssetManager assets;
        assets.initialize(&renderer);
        PanelContext c;
        c.init.renderer=&renderer;
        c.ctx.renderer=&renderer;
        c.ctx.asset_manager=&assets;
        c.ctx.grid_settings.snap_enabled=false;
        auto& settings=c.ctx.project_config.rendering_settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        settings.logical_width=128;settings.logical_height=72;settings.pixels_per_unit=10;
        EditorCamera editor_camera;
        editor_camera.initialize(&c.ctx);
        editor_camera.set_planar_authoring_mode(true);
        REQUIRE(editor_camera.is_planar_authoring_mode());
        editor_camera.focus_on(glm::vec3(20,20,0));
        editor_camera.set_viewport_size(1280,720);
        editor_camera.set_orthographic_size(7.2f);
        c.ctx.editor_camera=&editor_camera;
        RealmDesignerPanel designer;
        RealmPortalPanel portal;
        designer.initialize(&c.ctx);
        REQUIRE(c.ctx.preview_realm);
        c.ctx.active_realm=c.ctx.preview_realm.get();
        auto& realm=*c.ctx.preview_realm;
        portal.initialize(&c.ctx);
        REQUIRE(designer.get_framebuffer_id()!=0);
        REQUIRE(portal.get_framebuffer_id()!=0);
        REQUIRE(designer.get_framebuffer_id()!=portal.get_framebuffer_id());

        const auto add=[&](uint64_t n,float z,int layer,const Color& tint) {
            // Author identity for picking, and explicitly create the live
            // fixture as in the existing PlanarPickingFixture.
            auto a=entity(n,"Layered sprite");
            auto t=element("Transform",1000+n,"{position: {x: 20,y: 20,z: 0}, rotation: {x: 0,y: 0,z: 0}, scale: {x: 1,y: 1,z: 1}}");
            t.owner_id=a.id;t.data["position"]["z"]=z;a.elements.push_back(t);
            auto e=element("Sprite2D",2000+n,"{name: Sprite2D}");
            e.owner_id=a.id;a.elements.push_back(e);
            c.ctx.editor_realm_manager->add_entity(a);
            auto* sprite=add_textured_sprite(realm,assets,n,image.string().c_str());
            sprite->use_entity_rotation=false;
            sprite->get_owner()->get_transform()->set_position(20,20,z);
            sprite->set_sorting_layer(layer);
            sprite->color=tint;
            auto* box=sprite->get_owner()->get_element<BoxCollider>();
            REQUIRE(box);box->set_visibility(false);
            return sprite;
        };
        auto* green=add(21,2,0,Color(0,1,0,1));
        auto* blue=add(23,-3,5,Color(0,0,1,1));
        blue->load_texture(&assets,alpha_image.string().c_str());
        REQUIRE(blue->get_texture());
        REQUIRE(blue->get_texture()!=green->get_texture());
        CHECK(blue->get_texture()->get_width()==8);
        CHECK(blue->get_texture()->get_height()==8);
        auto* camera=realm.create_entity(id(11),"Gameplay camera")->add_element<Camera>();
        REQUIRE(camera);
        camera->get_owner()->get_transform()->set_position(20,20,10);
        camera->set_projection_mode(ProjectionMode::Orthographic);
        camera->set_orthographic_size(7.2f);
        camera->set_viewport_size(100,100);
        realm.set_active_camera_entity(id(11));
        auto* box=camera->get_owner()->get_element<BoxCollider>();
        REQUIRE(box);box->set_visibility(false);
        const auto gameplay_projection=camera->get_projection_matrix();
        const auto editor_projection=editor_camera.get_projection_matrix();
        renderer.set_pixels_per_unit(23);

        using RGB=std::array<unsigned char,3>;
        const auto sample=[&](uint32_t target,int x,int y) {
            renderer.begin_render_pass(target);
            std::array<unsigned char,4> pixel{};
            read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel.data());
            renderer.end_render_pass();
            return RGB{pixel[0],pixel[1],pixel[2]};
        };
        const auto check_rgb=[](const char* label,const RGB& actual,const RGB& expected) {
            INFO(label);
            INFO("actual RGB = (" << int(actual[0]) << "," << int(actual[1]) << "," << int(actual[2])
                 << "), expected RGB = (" << int(expected[0]) << "," << int(expected[1]) << "," << int(expected[2]) << ")");
            for(int channel=0;channel<3;++channel) {
                CAPTURE(channel);
                CHECK(std::abs(int(actual[channel])-int(expected[channel]))<=2);
            }
        };
        const int alphas[]={0,128,255,64};
        for (float tint_alpha : {1.f,.5f}) {
            CAPTURE(tint_alpha);
            blue->color=Color(0,0,1,tint_alpha);
            for (int flip=0;flip<4;++flip) {
                CAPTURE(flip);
                blue->flip_h=(flip&1)!=0;
                blue->flip_v=(flip&2)!=0;
                designer.on_render();
                REQUIRE_FALSE(designer.has_incomplete_planar_content_for_testing());
                portal.on_render();
                REQUIRE(portal.has_planar_frame_for_testing());
                for(int q=0;q<4;++q) {
                    CAPTURE(q);
                    const int x=(q&1)?660:620;
                    const int y=(q&2)?340:380;
                    const int a=static_cast<int>(std::lround(alphas[q^flip]*tint_alpha));
                    const RGB expected{0,static_cast<unsigned char>(255-a),static_cast<unsigned char>(a)};
                    const auto d=sample(designer.get_framebuffer_id(),x,y);
                    const auto p=sample(portal.get_framebuffer_id(),x,y);
                    check_rgb("Designer vs expected",d,expected);
                    check_rgb("Portal vs expected",p,expected);
                    check_rgb("Designer vs Portal",d,p);
                    // Texture alpha does not alter geometric selection.
                    // Even a fully transparent texel belongs to the top quad.
                    designer.pick_at_for_testing(ImVec2(20+x+.5f,30+720-y-.5f),
                        ImVec2(20,30),ImVec2(1300,750),false);
                    CHECK(c.ctx.selected_entity_id==id(23));
                    CHECK(c.ctx.selected_entity==blue->get_owner());
                }
                check_rgb("Designer background",sample(designer.get_framebuffer_id(),590,360),RGB{26,26,51});
                check_rgb("Portal background",sample(portal.get_framebuffer_id(),590,360),RGB{0,0,0});
                CHECK(renderer.get_pixels_per_unit()==23);
                CHECK(renderer.get_current_framebuffer_binding()==0);
                CHECK(renderer.get_active_camera()==&editor_camera);
                CHECK(camera->get_projection_matrix()==gameplay_projection);
                CHECK(editor_camera.get_projection_matrix()==editor_projection);
                CHECK(realm.get_main_camera_entity_id()==id(11));
            }
        }
        renderer.set_active_camera(nullptr);
        renderer.delete_framebuffer(portal.get_framebuffer_id());
        renderer.delete_framebuffer(designer.get_framebuffer_id());
    }
}


TEST_SUITE("CRI077d5d") {
    // QA-006 teaching: Failed target resize keeps prior valid target and gameplay projection, then retries when renderer can allocate safely.
    TEST_CASE("Portal preserves old target and gameplay projection on failed resize and retries") {
        using namespace EditorCri;
        GuiFrame gui;PortalFixture f;
        auto& r=f.c.renderer;
        auto* camera=f.add_camera(11);REQUIRE(camera);
        f.select(11);f.c.ctx.main_camera=camera;
        camera->set_viewport_size(100,100);
        r.result=74;r.framebuffer_texture=ImTextureID(77);
        const auto frame=[&](int width,int height){gui.frame([&]{
            ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(float(width),float(height)),ImGuiCond_Always);
            f.panel.on_gui_update();
        });};
        const auto image_drawn=[]{
            auto* data=ImGui::GetDrawData();
            if (!data) return false;
            for(int i=0;i<data->CmdListsCount;++i)
                for(const auto& cmd:data->CmdLists[i]->CmdBuffer)
                    if(cmd.GetTexID()==ImTextureID(77))return true;
            return false;
        };
        frame(600,400);frame(600,400);
        REQUIRE(f.panel.get_framebuffer_id()==74);
        REQUIRE(image_drawn());
        const auto size=f.panel.get_viewport_size();
        const auto projection=camera->get_projection_matrix();
        const auto creates=r.creates;
        const auto deletes=r.deletes;
        r.result=0;
        frame(800,300);
        CHECK(r.creates==creates+1);
        CHECK(r.deletes==deletes);
        CHECK(f.panel.get_framebuffer_id()==74);
        CHECK(f.panel.get_viewport_size().x==size.x);
        CHECK(f.panel.get_viewport_size().y==size.y);
        CHECK(camera->get_projection_matrix()==projection);
        CHECK_FALSE(image_drawn());
        CHECK(gui.current->StyleVarStack.Size==0);
        frame(800,300);
        CHECK(r.creates==creates+2);
        CHECK(r.deletes==deletes);
        r.result=75;
        frame(800,300);
        CHECK(r.creates==creates+3);
        CHECK(r.deletes==deletes+1);
        REQUIRE_FALSE(r.deleted_framebuffers.empty());
        CHECK(r.deleted_framebuffers.back()==74);
        CHECK(f.panel.get_framebuffer_id()==75);
        CHECK(image_drawn());
        CHECK(f.panel.get_viewport_size().x==r.width);
        CHECK(f.panel.get_viewport_size().y==r.height);
        CHECK(camera->get_projection_matrix()!=projection);
        frame(800,300);
        CHECK(r.creates==creates+3);
    }

    // QA-006 teaching: Initial offscreen allocation failure can be retried later without changing selected Camera projection.
    TEST_CASE("Planar Portal retries initial allocation without changing gameplay projection") {
        using namespace EditorCri;
        GuiFrame gui;PanelContext c;Realm realm;
        c.ctx.active_realm=&realm;
        c.ctx.project_config.rendering_settings.intent=ProjectRenderingIntent::Planar2D;
        auto* camera=realm.create_entity(id(11),"Camera")->add_element<Camera>();
        REQUIRE(camera);
        c.ctx.main_camera=camera;
        camera->set_viewport_size(100,100);
        const auto projection=camera->get_projection_matrix();
        c.renderer.result=0;
        RealmPortalPanel panel;panel.initialize(&c.ctx);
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
        CHECK(camera->get_projection_matrix()==projection);
        c.renderer.result=74;
        frame();
        CHECK(panel.get_framebuffer_id()==74);
        CHECK(c.renderer.creates==3);
        CHECK(c.renderer.deletes==0);
        CHECK(camera->get_projection_matrix()==projection);
        CHECK_FALSE(panel.has_planar_frame_for_testing());
    }
}


TEST_SUITE("CRI077d5f") {
    // QA-006 teaching: GUI-before-render resize/rejection must suppress stale/partial framebuffer images; native GL readback distinguishes accepted frame output.
    TEST_CASE("Native Portal GUI-before-render resize and rejection never present old or partial pixels") {
        const auto shaders=cri077d_shaders();
        EditorCri::TempRealm temp;
        EditorCri::ScopedWorkingDir working(temp);
        namespace fs=std::filesystem;
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        Salix::OpenGLRenderer renderer;
        Salix::WindowConfig config; config.title="CRI077d5f Portal frame order"; config.width=128; config.height=96;
        REQUIRE(renderer.initialize(config));
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        const auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        REQUIRE(read);
        REQUIRE(get);
        REQUIRE(SDL_GL_GetProcAddress("glClearTexImage"));
        EditorCri::GuiFrame gui;
        const auto image=fs::absolute("Green.bmp");
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,0,255,0,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        EditorCri::PanelContext c;
        // The real framebuffer texture must not alias fake GUI icon handles.
        c.icons.unlocked.texture_id=ImTextureID(100001);
        c.icons.locked.texture_id=ImTextureID(100002);
        Salix::Realm realm;
        Salix::RealmPortalPanel panel;
        c.init.renderer=&renderer;
        c.ctx.renderer=&renderer;
        c.ctx.active_realm=&realm;
        auto& settings=c.ctx.project_config.rendering_settings;
        settings.intent=Salix::ProjectRenderingIntent::Planar2D;
        settings.logical_width=32;settings.logical_height=64;settings.pixels_per_unit=10;
        auto* sprite=EditorCri::add_textured_sprite(realm,assets,21,image.string().c_str());
        sprite->get_owner()->get_transform()->set_position(1.6f,3.2f,0);
        panel.initialize(&c.ctx);
        REQUIRE(panel.get_framebuffer_id()!=0);
        Salix::DummyCamera previous_camera;
        renderer.set_active_camera(&previous_camera);
        renderer.set_pixels_per_unit(23);
        renderer.set_viewport(3,4,100,80);
        const auto sample=[&](int x,int y,int r,int g,int b){
            renderer.begin_render_pass(panel.get_framebuffer_id());
            unsigned char rgba[4]{};
            read(x,y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
            renderer.end_render_pass();
            CHECK(std::abs(int(rgba[0])-r)<=2);
            CHECK(std::abs(int(rgba[1])-g)<=2);
            CHECK(std::abs(int(rgba[2])-b)<=2);
        };
        auto* camera=realm.create_entity(EditorCri::id(11),"Camera")->add_element<Salix::Camera>();
        REQUIRE(camera);
        camera->get_owner()->get_transform()->set_position(1.6f,3.2f,10);
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera->set_orthographic_size(6.4f);
        camera->set_viewport_size(100,100);
        const auto projection=camera->get_projection_matrix();
        const auto check_state=[&]{
            CHECK(renderer.get_pixels_per_unit()==23);
            CHECK(renderer.get_active_camera()==&previous_camera);
            CHECK(renderer.get_current_framebuffer_binding()==0);
            GLint viewport[4]{};
            get(GL_VIEWPORT,viewport);
            CHECK(viewport[0]==3);CHECK(viewport[1]==4);
            CHECK(viewport[2]==100);CHECK(viewport[3]==80);
        };
        realm.set_active_camera_entity(EditorCri::id(11));
        const auto initial=panel.get_framebuffer_id();
        auto frame=[&](int width,int height,auto edit) {
            gui.frame([&]{
                ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);
                ImGui::SetNextWindowSize(ImVec2(float(width),float(height)),ImGuiCond_Always);
                panel.on_gui_update();
                // Match EditorState ordering: GUI submits before deferred
                // model changes, then render target contents before GUI draw.
                edit();
                panel.on_render();
            });
            const auto tex=renderer.get_framebuffer_texture_id(panel.get_framebuffer_id());
            REQUIRE(tex!=0);
            REQUIRE(tex!=ImTextureID(1));
            auto* data=ImGui::GetDrawData();
            REQUIRE(data);
            bool found=false;
            for(int i=0;i<data->CmdListsCount;++i)
                for(const auto& cmd:data->CmdLists[i]->CmdBuffer)
                    if(cmd.GetTexID()==tex) found=true;
            return found;
        };
        const auto noop=[]{};
        const auto center=[&](int r,int g,int b){
            const auto size=panel.get_viewport_size();
            REQUIRE(size.x>0);REQUIRE(size.y>0);
            sample(static_cast<int>(size.x)/2,static_cast<int>(size.y)/2,r,g,b);
        };
        // Fresh target is populated before the next eligible GUI image.
        CHECK_FALSE(frame(600,400,noop));
        REQUIRE(panel.get_framebuffer_id()!=initial);
        CHECK(renderer.get_framebuffer_texture_id(initial)==0);
        REQUIRE(panel.has_planar_frame_for_testing());
        center(0,255,0);check_state();
        CHECK(frame(600,400,noop));
        center(0,255,0);check_state();

        // A valid previous frame queues an image, but a deferred camera edit
        // invalidates the current frame before that image is actually drawn.
        CHECK(frame(600,400,[&]{camera->set_projection_mode(Salix::ProjectionMode::Perspective);}));
        CHECK_FALSE(panel.has_planar_frame_for_testing());
        center(0,0,0);check_state();
        CHECK_FALSE(frame(600,400,[&]{camera->set_projection_mode(Salix::ProjectionMode::Orthographic);}));
        REQUIRE(panel.has_planar_frame_for_testing());
        center(0,255,0);check_state();
        CHECK(frame(600,400,noop));

        // A valid sprite plus invalid sprite would otherwise leave a partial
        // green image even when the pass reports a rejection.
        auto* invalid=EditorCri::add_textured_sprite(realm,assets,22,image.string().c_str());
        invalid->pivot=Salix::Vector2(-1,0);
        CHECK(frame(600,400,noop));
        CHECK_FALSE(panel.has_planar_frame_for_testing());
        center(0,0,0);check_state();
        invalid->set_visibility(false);
        CHECK_FALSE(frame(600,400,noop));
        REQUIRE(panel.has_planar_frame_for_testing());
        center(0,255,0);check_state();
        CHECK(frame(600,400,noop));

        CHECK(frame(600,400,[&]{c.ctx.active_realm=nullptr;}));
        CHECK_FALSE(panel.has_planar_frame_for_testing());
        center(0,0,0);check_state();
        CHECK_FALSE(frame(600,400,[&]{c.ctx.active_realm=&realm;}));
        REQUIRE(panel.has_planar_frame_for_testing());
        center(0,255,0);check_state();

        const auto previous=panel.get_framebuffer_id();
        CHECK_FALSE(frame(800,300,noop));
        REQUIRE(panel.get_framebuffer_id()!=previous);
        CHECK(renderer.get_framebuffer_texture_id(previous)==0);
        REQUIRE(panel.has_planar_frame_for_testing());
        center(0,255,0);check_state();
        CHECK(frame(800,300,noop));
        CHECK(camera->get_projection_matrix()==projection);
        CHECK(realm.get_main_camera_entity_id()==EditorCri::id(11));
        renderer.set_active_camera(nullptr);
        renderer.delete_framebuffer(panel.get_framebuffer_id());
    }
}


TEST_SUITE("CRI077e3b") {
    // QA-006 teaching: Real image decoding during conversion verifies texture dimensions and rejects deliberately corrupt BMP data without treating filename alone as proof.
    TEST_CASE("Native conversion asset verification decodes real texture and rejects corrupt bytes") {
        using namespace Salix;
        using namespace EditorCri;
        namespace fs=std::filesystem;
        const auto shaders=cri077d_shaders();
        TempRealm temp;
        ScopedWorkingDir working(temp);
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        fs::create_directories("Assets/Images");
        const auto root=fs::current_path();
        const auto image=root/"Assets"/"Images"/"Ghost.bmp";
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        OpenGLRenderer renderer;
        WindowConfig config;
        config.title="CRI077e3b Native asset validation";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,4,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,255,255,255,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21, position: {x: 0, y: 0, z: 10}}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic, orthographic_size: 7.2}}}
  - {id: 12, name: Ghost, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/Ghost.bmp, width: 8, height: 4, flip_v: true}}}
)yaml";
        const auto path=temp.write(source);
        ProjectRenderingSettings settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        settings.logical_width=128;settings.logical_height=72;settings.pixels_per_unit=10;
        renderer.set_pixels_per_unit(23);
        auto error=validate_planar_realm_assets_for_conversion(path,root.string(),settings,renderer);
        INFO(error);CHECK(error.empty());
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        CHECK(read_text(path)==source);
        // Same path, fresh temporary cache: a previous successful texture
        // must not mask corrupt source bytes on a subsequent conversion.
        {std::ofstream out(image,std::ios::binary|std::ios::trunc);out<<"not a bitmap";}
        REQUIRE(read_planar_realm_for_conversion(path,root.string()).document.has_value());
        error=validate_planar_realm_assets_for_conversion(path,root.string(),settings,renderer);
        CHECK(error.find("texture load failed")!=std::string::npos);
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        error=validate_planar_realm_assets_for_conversion(path,root.string(),settings,renderer);
        INFO(error);CHECK(error.empty());
        CHECK(read_text(path)==source);
    }
}


TEST_SUITE("CRI077e5a") {
    // QA-006 teaching: Native stage validates decoded texture and discards owned temporary archive after success or corrupt input failure.
    TEST_CASE("Native staging verifies real texture and discards archive on success and corrupt input") {
        using namespace Salix;
        using namespace EditorCri;
        namespace fs=std::filesystem;
        const auto shaders=cri077d_shaders();
        TempRealm temp;
        ScopedWorkingDir working(temp);
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        fs::create_directories("Assets/Images");
        const auto root=fs::current_path();
        const auto image=root/"Assets"/"Images"/"Ghost.bmp";
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        OpenGLRenderer renderer;
        WindowConfig config;
        config.title="CRI077e5a Native staging";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,4,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,255,255,255,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21, position: {x: 0, y: 0, z: 10}}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic, orthographic_size: 7.2}}}
  - {id: 12, name: Ghost, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/Ghost.bmp, width: 8, height: 4, flip_v: true}}}
)yaml";
        const auto path=temp.write(source);
        ProjectRenderingSettings settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        settings.logical_width=128;settings.logical_height=72;settings.pixels_per_unit=10;
        renderer.set_pixels_per_unit(23);
        const auto parent=root/"staging with spaces";
        REQUIRE(fs::create_directory(parent));
        auto staged=validate_planar_realm_staging_for_conversion(path,root.string(),settings,renderer,parent.string());
        INFO(staged.error);CHECK(staged.error.empty());CHECK(staged.bytes_written>0);
        CHECK(fs::is_empty(parent));
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        CHECK(read_text(path)==source);
        // Same path, fresh temporary cache: a previous successful texture
        // must not mask corrupt source bytes on a subsequent conversion.
        {std::ofstream out(image,std::ios::binary|std::ios::trunc);out<<"not a bitmap";}
        REQUIRE(read_planar_realm_for_conversion(path,root.string()).document.has_value());
        staged=validate_planar_realm_staging_for_conversion(path,root.string(),settings,renderer,parent.string());
        CHECK(staged.error.find("texture load failed")!=std::string::npos);
        CHECK(staged.bytes_written==0);CHECK(fs::is_empty(parent));
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        staged=validate_planar_realm_staging_for_conversion(path,root.string(),settings,renderer,parent.string());
        INFO(staged.error);CHECK(staged.error.empty());CHECK(staged.bytes_written>0);
        CHECK(fs::is_empty(parent));
        CHECK(read_text(path)==source);
    }
}


TEST_SUITE("CRI077e5b") {
    // QA-006 teaching: Runtime reload in isolated candidates decodes actual assets and recovers after corruption, without reusing stale cache.
    TEST_CASE("Native runtime roundtrip decodes real texture in both isolated candidates and recovers after corruption") {
        using namespace Salix;
        using namespace EditorCri;
        namespace fs=std::filesystem;
        const auto shaders=cri077d_shaders();
        TempRealm temp;
        ScopedWorkingDir working(temp);
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        fs::create_directories("Assets/Images");
        const auto root=fs::current_path();
        const auto image=root/"Assets"/"Images"/"Ghost.bmp";
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        OpenGLRenderer renderer;
        WindowConfig config;
        config.title="CRI077e5b Native roundtrip";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,4,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,255,255,255,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21, position: {x: 0, y: 0, z: 10}}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic, orthographic_size: 7.2}}}
  - {id: 12, name: Ghost, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/Ghost.bmp, width: 8, height: 4, flip_v: true}}}
)yaml";
        const auto path=temp.write(source);
        ProjectRenderingSettings settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        settings.logical_width=128;settings.logical_height=72;settings.pixels_per_unit=10;
        renderer.set_pixels_per_unit(23);
        const auto parent=root/"staging with spaces";
        REQUIRE(fs::create_directory(parent));
        auto staged=validate_planar_realm_roundtrip_for_conversion(path,root.string(),settings,renderer,parent.string());
        INFO(staged.error);CHECK(staged.error.empty());CHECK(staged.bytes_written>0);
        CHECK(fs::is_empty(parent));
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        CHECK(read_text(path)==source);
        // Same path, fresh temporary cache: a previous successful texture
        // must not mask corrupt source bytes on a subsequent conversion.
        {std::ofstream out(image,std::ios::binary|std::ios::trunc);out<<"not a bitmap";}
        REQUIRE(read_planar_realm_for_conversion(path,root.string()).document.has_value());
        staged=validate_planar_realm_roundtrip_for_conversion(path,root.string(),settings,renderer,parent.string());
        CHECK(staged.error.find("texture load failed")!=std::string::npos);
        CHECK(staged.bytes_written==0);CHECK(fs::is_empty(parent));
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        staged=validate_planar_realm_roundtrip_for_conversion(path,root.string(),settings,renderer,parent.string());
        INFO(staged.error);CHECK(staged.error.empty());CHECK(staged.bytes_written>0);
        CHECK(fs::is_empty(parent));
        CHECK(read_text(path)==source);
    }
}


#include <iterator>
TEST_SUITE("CRI077e5c") {
    // QA-006 teaching: Publishing runtime Realm verifies decoded texture, refuses corruption and preserves previously published runtime bytes on rejected replacement.
    TEST_CASE("Native publication verifies real texture, preserves existing runtime and rejects corrupt input") {
        using namespace Salix;
        using namespace EditorCri;
        namespace fs=std::filesystem;
        const auto shaders=cri077d_shaders();
        TempRealm temp;
        ScopedWorkingDir working(temp);
        fs::create_directories("Assets/Shaders");
        fs::copy(shaders,"Assets/Shaders",fs::copy_options::recursive);
        fs::create_directories("Assets/Images");
        const auto root=fs::current_path();
        const auto image=root/"Assets"/"Images"/"Ghost.bmp";
        Cri077dSDL sdl;
        REQUIRE(sdl.ready);
        OpenGLRenderer renderer;
        WindowConfig config;
        config.title="CRI077e5c Native publication";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,4,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,255,255,255,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21, position: {x: 0, y: 0, z: 10}}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic, orthographic_size: 7.2}}}
  - {id: 12, name: Ghost, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/Ghost.bmp, width: 8, height: 4, flip_v: true}}}
)yaml";
        const auto path=temp.write(source);
        ProjectRenderingSettings settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        settings.logical_width=128;settings.logical_height=72;settings.pixels_per_unit=10;
        renderer.set_pixels_per_unit(23);
        const auto parent=root/"Assets"/"Realms"/"Runtime output";
        REQUIRE(fs::create_directories(parent));
        const auto destination=parent/"Ghost runtime.json", other=parent/"Ghost recovered.json";
        auto published=publish_planar_realm_for_conversion(path,root.string(),settings,renderer,destination.string());
        INFO(published.error);REQUIRE(published.published);CHECK(published.error.empty());
        CHECK(published.cleanup_warning.empty());CHECK(published.bytes_written>0);
        REQUIRE(fs::is_regular_file(destination));
        const auto original=read_text(destination.string());
        CHECK(fs::file_size(destination)==published.bytes_written);
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        CHECK(read_text(path)==source);
        {std::ofstream out(image,std::ios::binary|std::ios::trunc);out<<"not a bitmap";}
        published=publish_planar_realm_for_conversion(path,root.string(),settings,renderer,other.string());
        CHECK_FALSE(published.published);CHECK(published.error.find("texture load failed")!=std::string::npos);
        CHECK(published.bytes_written==0);CHECK_FALSE(fs::exists(other));
        CHECK(read_text(destination.string())==original);
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==1);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        published=publish_planar_realm_for_conversion(path,root.string(),settings,renderer,other.string());
        INFO(published.error);REQUIRE(published.published);CHECK(published.error.empty());
        CHECK(published.cleanup_warning.empty());CHECK(published.bytes_written>0);
        CHECK(read_text(destination.string())==original);
        CHECK(fs::is_regular_file(other));
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==2);
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(renderer.get_current_framebuffer_binding()==0);
        CHECK(read_text(path)==source);
    }
}
