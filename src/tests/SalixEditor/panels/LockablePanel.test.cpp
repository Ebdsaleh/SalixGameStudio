// QA-006: LockablePanel owns visibility/title/lock state but borrows EditorContext, icon registry and ImGui context during frame callbacks.
// Probe/PanelFixture test nonvisual state transitions; GuiFrame and PanelProbe exercise actual offscreen ImGui Begin/End and DisabledStack pairing without an OS picker.
// LockInteraction feeds ImGui pointer events across frames; fake icon paths/texture IDs are test descriptors, not owned GPU textures.
// Derived callbacks and exceptions must restore ImGui scope state so the following frame can be rendered safely.
// Tests for Editor/panels/LockablePanel.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/panels/LockablePanel.h>
#include <Salix/core/InitContext.h>
#include <Salix/gui/IIconManager.h>
#include <Salix/gui/IconInfo.h>
#include "../fixtures/RealmFixtures.h"
#include <Salix/events/sdl/SDLEvent.h>

namespace {
namespace coverage_batch_001 {
namespace {
using namespace EditorCri;
struct Icons : Salix::IIconManager {
    std::map<std::string,IconInfo> registry;
    IconInfo absent;
    Icons() { registry["Panel Locked"].path="locked.png"; registry["Panel Unlocked"].path="unlocked.png"; registry["Custom"].path="custom.png"; registry["Custom"].texture_id=ImTextureID(1); }
    void initialize(AssetManager*) override {}
    void register_default_icons() override {}
    const IconInfo& get_icon_for_entity(Entity*) override { return absent; }
    const IconInfo& get_icon_for_element(Element*) override { return absent; }
    const IconInfo& get_icon_by_name(const std::string& n) const override { auto it=registry.find(n); return it==registry.end()?absent:it->second; }
    void update_icon(const std::string&,const std::string&) override {}
    const std::map<std::string,IconInfo>& get_icon_registry() override { return registry; }
};
struct Probe : LockablePanel { int updates=0; void on_panel_gui_update() override {++updates;} void draw_for_test(){draw_panel_contents();} };
struct PanelFixture { Icons icons; InitContext init{}; EditorContext context; Probe panel;
    PanelFixture(){init.icon_manager=&icons; context.init_context=&init; panel.initialize(&context);}
};
}
TEST_SUITE("EditorCRI001_LockablePanel") {
    // QA-006 teaching: Default panel begins visible and unlocked, with public default name and unlocked icon metadata even before initialize.
    TEST_CASE("CRI001 LockablePanel: default state visible unlocked and named") {
        Probe p; CHECK(p.get_visibility()); CHECK_FALSE(p.is_locked()); CHECK(p.get_name()=="New Lockable Panel"); CHECK(p.get_lock_icon()=="Panel Unlocked");
    }

    // QA-006 teaching: Registry identity name and user-visible ImGui title are separate configurable strings and must not overwrite each other.
    TEST_CASE("CRI001 LockablePanel: name and title are independent") {
        Probe p; p.set_name("id"); p.set_title("Visible title"); CHECK(p.get_name()=="id"); CHECK(p.get_title()=="Visible title");
    }

    // QA-006 teaching: A hidden panel does not run the derived on_panel_gui_update callback merely because GUI update was requested.
    TEST_CASE("CRI001 LockablePanel: hidden update does not invoke content") {
        Probe p; p.set_visibility(false); p.on_gui_update(); CHECK_FALSE(p.get_visibility()); CHECK(p.updates==0); p.set_visibility(true); CHECK(p.get_visibility());
    }

    // QA-006 teaching: Icon geometry and UV corners are independently stored so a custom lock-button visual can be configured.
    TEST_CASE("CRI001 LockablePanel: icon geometry round trips") {
        Probe p; p.set_lock_icon_size(ImVec2(20,30)); p.set_top_left(ImVec2(.1f,.2f)); p.set_bottom_right(ImVec2(.8f,.9f)); CHECK(p.get_lock_icon_size().x==20); CHECK(p.get_lock_icon_size().y==30); CHECK(p.get_top_left().x==doctest::Approx(.1)); CHECK(p.get_bottom_right().y==doctest::Approx(.9));
    }

    // QA-006 teaching: Initialize selects the unlocked icon from the supplied IIconManager, retaining path identity without creating an actual texture.
    TEST_CASE("CRI001 LockablePanel: initialization selects unlocked icon") {
        PanelFixture f; CHECK(f.panel.get_current_lock_icon_path()=="unlocked.png"); CHECK_FALSE(f.panel.is_locked());
    }

    // QA-006 teaching: Locking changes the edit lock flag, semantic icon key and registered icon path together.
    TEST_CASE("CRI001 LockablePanel: lock switches state and icon") {
        PanelFixture f; f.panel.lock(); CHECK(f.panel.is_locked()); CHECK(f.panel.get_lock_icon()=="Panel Locked"); CHECK(f.panel.get_current_lock_icon_path()=="locked.png");
    }

    // QA-006 teaching: Unlocking restores the corresponding unlocked icon and boolean state after a prior lock.
    TEST_CASE("CRI001 LockablePanel: unlock restores state and icon") {
        PanelFixture f; f.panel.lock(); f.panel.unlock(); CHECK_FALSE(f.panel.is_locked()); CHECK(f.panel.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: For non-derived standalone panel content, locking suppresses the callback until unlock; earlier update count is retained.
    TEST_CASE("CRI001 LockablePanel: standalone content suppressed while locked") {
        PanelFixture f; f.panel.draw_for_test(); CHECK(f.panel.updates==1); f.panel.lock(); f.panel.draw_for_test(); CHECK(f.panel.updates==1); f.panel.unlock(); f.panel.draw_for_test(); CHECK(f.panel.updates==2);
    }

    // QA-006 teaching: An empty icon selection request must leave current valid icon metadata unchanged rather than erase it.
    TEST_CASE("CRI001 LockablePanel: empty icon selection preserves existing icon") {
        PanelFixture f; f.panel.set_lock_icon(""); CHECK(f.panel.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: Choosing a custom icon resolves its path from registry, while unlocking returns to the canonical unlocked icon.
    TEST_CASE("CRI001 LockablePanel: custom icon uses registry path") {
        PanelFixture f; f.panel.set_lock_icon("Custom"); CHECK(f.panel.get_current_lock_icon_path()=="custom.png"); f.panel.unlock(); CHECK(f.panel.get_current_lock_icon_path()=="unlocked.png");
    }
}
} // namespace coverage_batch_001
} // namespace

namespace {
namespace coverage_batch_003 {
namespace {
using namespace EditorCri;
struct PanelProbe:LockablePanel{
    bool derived=true;int calls=0;bool disabled=false;
    PanelProbe(){set_title("CRI003 panel");}
    bool is_panel_derived()const override{return derived;}
    void on_panel_gui_update()override{++calls;disabled=ImGui::GetCurrentContext()->DisabledStackSize>0;ImGui::TextUnformatted("Panel contents");}
};
void draw_panel(GuiFrame& gui,PanelProbe& p){for(int i=0;i<2;++i)gui.frame([&]{p.on_gui_update();});}
}
TEST_SUITE("EditorCRI003_LockablePanel") {
    // QA-006 teaching: Initializing with no context still permits pure lock/unlock transitions without dereferencing Editor services.
    TEST_CASE("CRI003 LockablePanel: null init context does not prevent safe lock transitions") {
        PanelProbe p;p.initialize(nullptr);p.lock();CHECK(p.is_locked());p.unlock();CHECK_FALSE(p.is_locked());
    }

    // QA-006 teaching: Without an icon manager, selecting a missing icon and changing lock state remain safe no-op visual operations.
    TEST_CASE("CRI003 LockablePanel: missing icon service remains safe for selection and lock") {
        PanelContext c;c.init.icon_manager=nullptr;PanelProbe p;p.initialize(&c.ctx);p.set_lock_icon("Missing");p.lock();CHECK(p.is_locked());p.unlock();CHECK_FALSE(p.is_locked());
    }

    // QA-006 teaching: A derived panel's GUI callback executes inside a real headless ImGui frame while unlocked and selects unlocked icon.
    TEST_CASE("CRI003 LockablePanel: derived panel draws content and unlocked icon") {
        GuiFrame g;PanelContext c;PanelProbe p;p.initialize(&c.ctx);draw_panel(g,p);CHECK(p.calls>0);CHECK_FALSE(p.disabled);CHECK(p.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: A derived locked panel still executes its content inside ImGui disabled scope; the stack must balance to zero afterward.
    TEST_CASE("CRI003 LockablePanel: derived locked panel renders content disabled") {
        GuiFrame g;PanelContext c;PanelProbe p;p.initialize(&c.ctx);p.lock();draw_panel(g,p);CHECK(p.calls>0);CHECK(p.disabled);CHECK(g.current->DisabledStackSize==0);CHECK(p.get_current_lock_icon_path()=="locked.png");
    }

    // QA-006 teaching: A standalone non-derived locked panel suppresses content entirely; unlock restores callback execution.
    TEST_CASE("CRI003 LockablePanel: standalone locked panel suppresses content") {
        GuiFrame g;PanelContext c;PanelProbe p;p.derived=false;p.initialize(&c.ctx);p.lock();draw_panel(g,p);CHECK(p.calls==0);p.unlock();draw_panel(g,p);CHECK(p.calls>0);
    }

    // QA-006 teaching: No IIconManager service does not prevent ordinary derived content rendering, even if icon visual is unavailable.
    TEST_CASE("CRI003 LockablePanel: missing icon fallback still renders content") {
        GuiFrame g;PanelContext c;c.init.icon_manager=nullptr;PanelProbe p;p.initialize(&c.ctx);draw_panel(g,p);CHECK(p.calls>0);CHECK_FALSE(p.disabled);
    }

    // QA-006 teaching: Looking up an unregistered icon yields no path/texture but should not block the rest of panel content.
    TEST_CASE("CRI003 LockablePanel: unregistered icon lookup does not create texture") {
        GuiFrame g;PanelContext c;PanelProbe p;p.initialize(&c.ctx);p.set_lock_icon("Unknown");CHECK(p.get_current_lock_icon_path().empty());draw_panel(g,p);CHECK(p.calls>0);
    }

    // QA-006 teaching: Explicitly size and establish the window before collapsing; a collapsed frame must not leak ImGui window/disabled state.
    TEST_CASE("CRI003 LockablePanel: collapsed window keeps frame balanced") {
        GuiFrame g; PanelContext c; PanelProbe p; p.initialize(&c.ctx);
        // New auto-sized ImGui windows can execute content once for layout measurement.
        // Establish an explicitly sized, open window before testing the collapsed state.
        for(int i=0;i<2;++i) g.frame([&]{
            ImGui::SetNextWindowSize(ImVec2(400,300),ImGuiCond_Always);
            ImGui::SetNextWindowCollapsed(false,ImGuiCond_Always);
            p.on_gui_update();
        });
        REQUIRE(p.calls>0);
        const int before=p.calls;
        for(int i=0;i<2;++i) g.frame([&]{
            ImGui::SetNextWindowCollapsed(true,ImGuiCond_Always);
            p.on_gui_update();
            REQUIRE(ImGui::FindWindowByName(p.get_title().c_str()));
            CHECK(ImGui::FindWindowByName(p.get_title().c_str())->Collapsed);
            CHECK(g.current->DisabledStackSize==0);
        });
        CHECK(p.calls==before);
        CHECK(p.get_visibility());
        g.frame([&]{ImGui::SetNextWindowCollapsed(false,ImGuiCond_Always);p.on_gui_update();});
        CHECK(p.calls==before+1);
    }

    // QA-006 teaching: Visibility false skips all derived GUI content even with a healthy context and existing panel registration.
    TEST_CASE("CRI003 LockablePanel: hidden panel does not draw even with valid context") {
        GuiFrame g;PanelContext c;PanelProbe p;p.initialize(&c.ctx);p.set_visibility(false);draw_panel(g,p);CHECK(p.calls==0);CHECK_FALSE(p.get_visibility());
    }

    // QA-006 teaching: Non-GUI render/event hooks must not unexpectedly change lock, title or editable color configuration.
    TEST_CASE("CRI003 LockablePanel: render and event hooks preserve configuration") {
        PanelContext c;PanelProbe p;p.initialize(&c.ctx);p.set_locked_state_tint_color(ImVec4(.2f,.3f,.4f,1));p.set_unlocked_state_tint_color(ImVec4(1,1,1,1));p.lock();WindowResizeEvent e(50,60);p.on_event(e);p.on_render();p.on_gui_render();CHECK(p.is_locked());CHECK(p.get_title()=="CRI003 panel");CHECK(p.calls==0);
    }
}
} // namespace coverage_batch_003
} // namespace


namespace {
using namespace EditorCri;
using coverage_batch_003::PanelProbe;
struct LockInteraction {
    GuiFrame gui;PanelContext c;PanelProbe p;ImVec2 point{};
    LockInteraction(){p.initialize(&c.ctx);}
    void frame(){gui.draw([&]{p.draw_lock_ui_for_testing();auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();point=ImVec2((a.x+b.x)*.5f,(a.y+b.y)*.5f);});}
    void click(bool inside=true){frame();frame();auto& io=ImGui::GetIO();io.AddMousePosEvent(inside?point.x:point.x+200,point.y);frame();io.AddMouseButtonEvent(0,true);frame();io.AddMouseButtonEvent(0,false);frame();}
};
}
TEST_SUITE("EditorCRI011_LockablePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Clicking the live unlocked icon changes state and resolves locked icon from registry, not just the boolean.
    TEST_CASE("CRI011 LockablePanel: clicking unlocked icon switches state and registry texture") {
        LockInteraction x;x.click();CHECK(x.p.is_locked());CHECK(x.p.get_current_lock_icon_path()=="locked.png");
    }

    // QA-006 teaching: Clicking the locked icon restores the unlocked visual and state through the same interaction path.
    TEST_CASE("CRI011 LockablePanel: clicking locked icon switches state and registry texture") {
        LockInteraction x;x.p.lock();x.click();CHECK_FALSE(x.p.is_locked());CHECK(x.p.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: Consecutive pointer interactions across distinct GUI frames alternate lock state without retaining stale click events.
    TEST_CASE("CRI011 LockablePanel: repeated input toggles remain consistent across frames") {
        LockInteraction x;for(int i=0;i<4;++i){x.click();CHECK(x.p.is_locked()==(i%2==0));}CHECK(x.p.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: Pointer input outside the icon's hit rectangle must not alter lock state or visual selection.
    TEST_CASE("CRI011 LockablePanel: mouse outside icon leaves panel state unchanged") {
        LockInteraction x;x.click(false);CHECK_FALSE(x.p.is_locked());CHECK(x.p.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: Configured icon dimensions define the clickable area and remain unchanged after a successful toggle.
    TEST_CASE("CRI011 LockablePanel: icon hit area follows configured geometry") {
        LockInteraction x;x.p.set_lock_icon_size(ImVec2(32,28));x.click();CHECK(x.p.is_locked());CHECK(x.p.get_lock_icon_size().x==32);CHECK(x.p.get_lock_icon_size().y==28);
    }

    // QA-006 teaching: Hovering an unlocked icon produces ImGui hover identity but must not activate the lock without a click.
    TEST_CASE("CRI011 LockablePanel: hovering lock button does not toggle until click") {
        LockInteraction x;x.frame();x.frame();ImGui::GetIO().AddMousePosEvent(x.point.x,x.point.y);x.frame();CHECK_FALSE(x.p.is_locked());CHECK(x.gui.current->HoveredId!=0);
    }

    // QA-006 teaching: Hovering the locked icon is likewise nonmutating while retaining lock state and hover feedback.
    TEST_CASE("CRI011 LockablePanel: hovering locked icon preserves locked state") {
        LockInteraction x;x.p.lock();x.frame();x.frame();ImGui::GetIO().AddMousePosEvent(x.point.x,x.point.y);x.frame();CHECK(x.p.is_locked());CHECK(x.gui.current->HoveredId!=0);
    }

    // QA-006 teaching: Using the lock button must not rewrite independently set title, registry name or panel visibility.
    TEST_CASE("CRI011 LockablePanel: click preserves configured title and visibility") {
        LockInteraction x;x.p.set_title("Custom title");x.p.set_name("Custom name");x.click();CHECK(x.p.get_title()=="Custom title");CHECK(x.p.get_name()=="Custom name");CHECK(x.p.get_visibility());
    }

    // QA-006 teaching: Two panels initialized with one context keep their own lock state and icon paths.
    TEST_CASE("CRI011 LockablePanel: two panels maintain independent lock state") {
        LockInteraction x;PanelProbe other;other.initialize(&x.c.ctx);x.click();CHECK(x.p.is_locked());CHECK_FALSE(other.is_locked());CHECK(other.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: An unregistered icon with zero texture identifier must not accidentally create a usable lock hit target.
    TEST_CASE("CRI011 LockablePanel: lock button with zero texture does not alter lock state") {
        LockInteraction x;x.p.set_lock_icon("Unknown");x.frame();x.frame();CHECK_FALSE(x.p.is_locked());CHECK(x.p.get_current_lock_icon_path().empty());
    }
}

TEST_SUITE("EditorCRI027_LockablePanel") {
    using namespace EditorCri;
    // QA-006 teaching: A concrete base LockablePanel can render balanced ImGui frames without any derived content, including locked/unlocked cycles.
    TEST_CASE("CRI027 LockablePanel: standalone base panel balances frames without derived content") {
        GuiFrame gui;
        PanelContext context;
        LockablePanel panel;
        panel.initialize(&context.ctx);
        panel.set_title("CRI027 standalone base");
        auto frame=[&]{
            gui.frame([&]{
                ImGui::SetNextWindowSize(ImVec2(400,300),ImGuiCond_Always);
                panel.on_gui_update();
                REQUIRE(ImGui::FindWindowByName(panel.get_title().c_str()));
                CHECK(gui.current->DisabledStackSize==0);
            });
        };
        frame();frame();
        panel.lock();frame();
        CHECK(panel.is_locked());
        panel.unlock();frame();
        CHECK_FALSE(panel.is_locked());
        CHECK(panel.get_visibility());
        CHECK(panel.get_current_lock_icon_path()=="unlocked.png");
    }
}

namespace {
using namespace EditorCri;
struct LockTransitionPanel : LockablePanel {
    bool transition=false;
    bool entered_disabled=false;
    bool left_disabled=false;
    int draws=0;
    LockTransitionPanel(){set_title("CRI033 Lock transition");}
    bool is_panel_derived() const override {return true;}
    void on_panel_gui_update() override {
        ++draws;
        entered_disabled=ImGui::GetCurrentContext()->DisabledStackSize>0;
        if(transition) {
            transition=false;
            if(is_locked()) unlock();
            else lock();
        }
        left_disabled=ImGui::GetCurrentContext()->DisabledStackSize>0;
        ImGui::TextUnformatted("Derived content");
    }
};
}
TEST_SUITE("EditorCRI033_LockablePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Derived content may request a lock transition while disabled; per-frame disabled scopes must close and next frame reflect new state.
    TEST_CASE("CRI033 LockablePanel: derived content lock changes preserve disabled scope and next frame state") {
        GuiFrame gui;
        PanelContext context;
        LockTransitionPanel panel;
        panel.initialize(&context.ctx);
        auto frame=[&] {
            gui.frame([&] {
                const int before=gui.current->DisabledStackSize;
                ImGui::SetNextWindowSize(ImVec2(400,300),ImGuiCond_Always);
                panel.on_gui_update();
                CHECK(gui.current->DisabledStackSize==before);
            });
        };
        frame();frame();
        REQUIRE(panel.draws>0);
        CHECK_FALSE(panel.is_locked());
        CHECK_FALSE(panel.entered_disabled);
        panel.transition=true;
        frame();
        CHECK(panel.is_locked());
        CHECK_FALSE(panel.entered_disabled);
        CHECK_FALSE(panel.left_disabled);
        frame();
        CHECK(panel.entered_disabled);
        CHECK(panel.left_disabled);
        panel.transition=true;
        frame();
        CHECK_FALSE(panel.is_locked());
        CHECK(panel.entered_disabled);
        CHECK(panel.left_disabled);
        frame();
        CHECK_FALSE(panel.entered_disabled);
        CHECK_FALSE(panel.left_disabled);
        CHECK(gui.current->DisabledStackSize==0);
        CHECK(panel.get_current_lock_icon_path()=="unlocked.png");
    }
}

#include <stdexcept>
namespace {
using namespace EditorCri;
struct PanelLifecycleProbe : LockablePanel {
    bool throws=false;
    int updates=0;
    int renders=0;
    bool disabled=false;
    PanelLifecycleProbe() {set_title("CRI038 lifecycle");}
    bool is_panel_derived() const override {return true;}
    void on_panel_gui_update() override {
        ++updates;
        disabled=ImGui::GetCurrentContext()->DisabledStackSize>0;
        if(throws) throw std::runtime_error("CRI038 derived callback failure");
        ImGui::TextUnformatted("Panel content");
    }
    void on_panel_render() override {++renders;}
};
}
TEST_SUITE("EditorCRI038_LockablePanel") {
    using namespace EditorCri;
    // QA-006 teaching: The non-GUI IPanel::on_render hook delegates to derived renderer regardless of lock state and does not count as GUI content.
    TEST_CASE("CRI038 LockablePanel: render delegates to derived hook independently of editing lock") {
        PanelContext context;
        PanelLifecycleProbe panel;
        panel.initialize(&context.ctx);
        IPanel& interface=panel;
        interface.on_render();
        CHECK(panel.renders==1);
        panel.lock();
        interface.on_render();
        CHECK(panel.renders==2);
        CHECK(panel.is_locked());
        CHECK(panel.updates==0);
    }

    // QA-006 teaching: Base no-op render hook preserves title, visibility and lock, demonstrating independent UI and rendering lifecycles.
    TEST_CASE("CRI038 LockablePanel: base render hook leaves panel configuration unchanged") {
        LockablePanel panel;
        panel.set_title("Base render");
        panel.lock();
        IPanel& interface=panel;
        interface.on_render();
        CHECK(panel.is_locked());
        CHECK(panel.get_visibility());
        CHECK(panel.get_title()=="Base render");
    }

    // QA-006 teaching: A throwing derived GUI callback must unwind Begin/Disabled scopes and permit a later frame in both lock-state subcases.
    TEST_CASE("CRI038 LockablePanel: throwing derived callback unwinds owned scopes and permits next frame") {
        GuiFrame gui;
        PanelContext context;
        PanelLifecycleProbe panel;
        panel.initialize(&context.ctx);
        SUBCASE("locked") {panel.lock();}
        SUBCASE("unlocked") {panel.unlock();}
        auto frame=[&] {
            gui.frame([&]{
                ImGui::SetNextWindowSize(ImVec2(400,300),ImGuiCond_Always);
                panel.on_gui_update();
            });
        };
        frame();frame();
        const int before=panel.updates;
        REQUIRE(before>0);
        const bool locked=panel.is_locked();
        panel.throws=true;
        gui.frame([&]{
            ImGui::SetNextWindowSize(ImVec2(400,300),ImGuiCond_Always);
            const int windows=gui.current->CurrentWindowStack.Size;
            const int disabled=gui.current->DisabledStackSize;
            CHECK_THROWS_AS(panel.on_gui_update(),std::runtime_error);
            CHECK(gui.current->CurrentWindowStack.Size==windows);
            CHECK(gui.current->DisabledStackSize==disabled);
        });
        CHECK(panel.updates==before+1);
        CHECK(panel.disabled==locked);
        CHECK(panel.is_locked()==locked);
        panel.throws=false;
        CHECK_NOTHROW(frame());
        CHECK(panel.updates==before+2);
        CHECK(panel.disabled==locked);
        CHECK(gui.current->DisabledStackSize==0);
    }
}

TEST_SUITE("EditorCRI039_LockablePanel") {
    using namespace EditorCri;
    // QA-006 teaching: Calling lock before initialize stores intention; first icon service binding must select the locked path then unlock correctly.
    TEST_CASE("CRI039 LockablePanel: lock before initialization selects the locked icon") {
        PanelContext context;
        LockablePanel panel;
        panel.lock();
        panel.initialize(&context.ctx);
        CHECK(panel.is_locked());
        CHECK(panel.get_lock_icon()=="Panel Locked");
        CHECK(panel.get_current_lock_icon_path()=="locked.png");
        panel.unlock();
        CHECK(panel.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: Reinitializing with a different EditorContext retains lock and visibility while rebinding icon metadata to the new service.
    TEST_CASE("CRI039 LockablePanel: reinitializing a locked panel preserves lock and icon") {
        PanelContext first;
        PanelContext second;
        LockablePanel panel;
        panel.initialize(&first.ctx);
        panel.lock();
        panel.set_visibility(false);
        panel.initialize(&second.ctx);
        CHECK(panel.is_locked());
        CHECK_FALSE(panel.get_visibility());
        CHECK(panel.get_current_lock_icon_path()=="locked.png");
        panel.unlock();
        CHECK(panel.get_current_lock_icon_path()=="unlocked.png");
    }

    // QA-006 teaching: Replacing the icon service with null clears stale cached paths without clearing lock; later valid service restoration recovers the correct icon.
    TEST_CASE("CRI039 LockablePanel: missing replacement icon service clears cached icon and supports recovery") {
        PanelContext context;
        LockablePanel panel;
        panel.initialize(&context.ctx);
        panel.lock();
        REQUIRE(panel.get_current_lock_icon_path()=="locked.png");
        auto* service=context.init.icon_manager;
        context.init.icon_manager=nullptr;
        panel.initialize(&context.ctx);
        CHECK(panel.is_locked());
        CHECK(panel.get_current_lock_icon_path().empty());
        panel.unlock();
        CHECK_FALSE(panel.is_locked());
        CHECK(panel.get_current_lock_icon_path().empty());
        context.init.icon_manager=service;
        panel.initialize(&context.ctx);
        CHECK(panel.get_current_lock_icon_path()=="unlocked.png");
        panel.lock();
        CHECK(panel.get_current_lock_icon_path()=="locked.png");
    }
}
