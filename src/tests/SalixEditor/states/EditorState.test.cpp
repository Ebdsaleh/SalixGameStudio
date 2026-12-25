// QA-006 suite contract: One EditorState owns one session and workspace; entry validates dependencies and authored source before binding preview/context. Frame processing coordinates deferred commands, sync queues, events and active GUI interactions. Open/new/activate/close stage work and must respect captured project/Realm identity. Save Project, authored Realm save, draft, runtime export and workspace-reference save are distinct. Exit/close gates unsaved work, pending interactions and lease authorization; saved document references never imply saved authored edits. Native-format fixtures and headless UI actions do not establish full OS or GPU acceptance.
#include <Salix/management/RealmFormat.h>
// Tests for Editor/states/EditorState.
#include "../fixtures/HeadlessGuiFixtures.h"
#include <Editor/states/EditorState.h>
#include <Salix/rendering/sdl/ISDLRendererAccess.h>
#include <Salix/core/EngineInterface.h>
#include <Salix/core/Engine.h>
#include <Salix/events/ApplicationEventListener.h>
#include <Salix/assets/AssetManager.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <Salix/gui/imgui/ImGuiThemeManager.h>
#include <Salix/gui/imgui/ImGuiFontManager.h>
#include <Salix/events/sdl/SDLEvent.h>
#include <functional>
#include <cstdlib>
#include <SDL.h>
#include <Salix/management/ProjectDescriptor.h>
#include <Salix/gui/imgui/opengl/OpenGLImGui.h>
namespace {
using namespace EditorCri;
struct EngineProbe:EngineInterface{
    EngineMode mode=EngineMode::None;bool running=false;float scale=1;
    void switch_state(AppStateType)override{}
    std::function<void(EngineMode)> mode_callback;
    void set_mode(EngineMode m)override{mode=m;if(mode_callback)mode_callback(m);}
    EngineMode get_mode()const override{return mode;}
    bool is_running()const override{return running;}
    const bool is_running(bool keep)override{running=keep;return running;}
    float get_time_scale()const override{return scale;}
    void set_time_scale(float v)override{scale=v;}
};
struct StateFixture{TempRealm temp;ScopedWorkingDir cwd;EngineProbe engine;GuiProbe gui;RenderProbe renderer;AssetManager assets;EventManager events;ProjectManager projects;ImGuiThemeManager themes;ImGuiFontManager fonts;InitContext init{};EditorState state;
    StateFixture():cwd(temp){init.engine=&engine;init.gui=&gui;init.renderer=&renderer;init.asset_manager=&assets;init.event_manager=&events;init.project_manager=&projects;init.theme_manager=&themes;init.font_manager=&fonts;}
    void expect(const char* field){state.on_enter(init);auto log=read_text("editor_init.log");CHECK(log.find(std::string("[FATAL] engine_context.")+field+" is NULL!")!=std::string::npos);CHECK(log.find("Editor systems created.")==std::string::npos);CHECK(renderer.creates==0);state.on_exit();}
};
}
TEST_SUITE("EditorCRI002_EditorState") {
    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing engine before any allocation") {
        StateFixture f;f.init.engine=nullptr;f.expect("engine");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing GUI") {
        StateFixture f;f.init.gui=nullptr;f.expect("gui");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing renderer") {
        StateFixture f;f.init.renderer=nullptr;f.expect("renderer");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing asset manager") {
        StateFixture f;f.init.asset_manager=nullptr;f.expect("asset_manager");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing event manager") {
        StateFixture f;f.init.event_manager=nullptr;f.expect("event_manager");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing project manager") {
        StateFixture f;f.init.project_manager=nullptr;f.expect("project_manager");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing theme manager") {
        StateFixture f;f.init.theme_manager=nullptr;f.expect("theme_manager");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI002 EditorState: entry rejects missing font manager") {
        StateFixture f;f.init.font_manager=nullptr;f.expect("font_manager");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): std::filesystem::is_directory("editor_init.log").
    TEST_CASE("CRI002 EditorState: entry fails safely when log path is a directory") {
        StateFixture f;REQUIRE(std::filesystem::create_directory("editor_init.log"));f.state.on_enter(f.init);CHECK(std::filesystem::is_directory("editor_init.log"));CHECK(f.renderer.creates==0);f.state.on_exit();
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): f.renderer.clears==0.
    TEST_CASE("CRI002 EditorState: failed entry can exit and accept another rejected request") {
        StateFixture f;f.init.engine=nullptr;f.expect("engine");f.init.engine=&f.engine;f.init.gui=nullptr;f.expect("gui");f.state.render(nullptr);CHECK(f.renderer.clears==0);
    }
}

#include <Salix/events/BeforeEntityPurgedEvent.h>
#include <Salix/events/BeforeElementPurgedEvent.h>
#include <Salix/ecs/Entity.h>

TEST_SUITE("EditorCRI006_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): StateFixture::expect checks the missing dependency FATAL log, absence of systems-created log and zero renderer allocations, then exits.
    TEST_CASE("CRI006 EditorState: entry rejects missing window before creating panels") {
        StateFixture f; f.expect("window");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (helper or smoke boundary): Direct smoke probe calls update and on_exit on an unentered state with no explicit assertion; this does not measure frame output.
    TEST_CASE("CRI006 EditorState: unentered update does not require ImGui") {
        EditorState s; s.update(.016f); s.on_exit();
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): renderer.clears==0.
    TEST_CASE("CRI006 EditorState: unentered render does not invoke renderer") {
        EditorState s; RenderProbe renderer; s.render(&renderer); CHECK(renderer.clears==0); CHECK(renderer.begins==0);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK_FALSE): entity.is_purged().
    TEST_CASE("CRI006 EditorState: unentered entity purge event is harmless") {
        EditorState s; Entity entity; BeforeEntityPurgedEvent e(&entity); s.on_event(e); CHECK_FALSE(entity.is_purged());
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK_FALSE): e.handled.
    TEST_CASE("CRI006 EditorState: unentered element purge event is harmless") {
        EditorState s; BeforeElementPurgedEvent e(id(2),id(1)); s.on_event(e); CHECK_FALSE(e.handled);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): f.renderer.creates==0.
    TEST_CASE("CRI006 EditorState: failed engine entry cannot execute frame update") {
        StateFixture f; f.init.engine=nullptr; f.expect("engine"); f.state.update(.1f); CHECK(f.renderer.creates==0); CHECK(f.events.is_queue_empty());
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): f.renderer.clears==0.
    TEST_CASE("CRI006 EditorState: failed renderer entry cannot issue render calls") {
        StateFixture f; f.init.renderer=nullptr; f.expect("renderer"); f.state.render(&f.renderer); CHECK(f.renderer.clears==0); CHECK(f.renderer.begins==0);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK_FALSE): e.handled.
    TEST_CASE("CRI006 EditorState: failed GUI entry ignores purge notification") {
        StateFixture f; f.init.gui=nullptr; f.expect("gui"); BeforeElementPurgedEvent e(id(2),id(1)); f.state.on_event(e); CHECK_FALSE(e.handled); CHECK(f.events.is_queue_empty());
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): f.engine.get_mode()==mode.
    TEST_CASE("CRI006 EditorState: failed font entry does not change engine mode") {
        StateFixture f; f.init.font_manager=nullptr; auto mode=f.engine.get_mode(); f.expect("font_manager"); f.state.update(.016f); CHECK(f.engine.get_mode()==mode);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): f.renderer.clears==0.
    TEST_CASE("CRI006 EditorState: log open failure leaves render and event callbacks inert") {
        StateFixture f; REQUIRE(std::filesystem::create_directory("editor_init.log")); f.state.on_enter(f.init); f.state.render(&f.renderer); f.state.update(0); BeforeEntityPurgedEvent e(nullptr); f.state.on_event(e); CHECK(f.renderer.clears==0); CHECK(f.events.is_queue_empty());
    }
}

#include <Salix/window/IWindow.h>
#include <Salix/core/ApplicationConfig.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Editor/camera/EditorCamera.h>
#include <Salix/ecs/Camera.h>
#include <sstream>
#include <iostream>
namespace {
using namespace EditorCri;
struct WindowProbe : IWindow {
    int width=0,height=0,resizes=0;
    bool initialize(const WindowConfig&)override{return false;}
    void shutdown()override{}
    void* get_native_handle()const override{return nullptr;}
    void query_dimensions(int& w,int& h)const override{w=width;h=height;}
    int get_width()const override{return width;}
    int get_height()const override{return height;}
    void set_size(int w,int h)override{width=w;height=h;++resizes;}
    float get_dpi_scale()const override{return 1;}
};
struct StartupRenderer : OpenGLRenderer {
    int creates=0,resize_calls=0,width=0,height=0;
    int begins=0,ends=0,clears=0,depth_clears=0;
    OpenGLRenderer* as_opengl_renderer() override {return nullptr;}
    void begin_render_pass(uint32_t) override {++begins;}
    void end_render_pass() override {++ends;}
    void clear() override {++clears;}
    void clear_depth_buffer() override {++depth_clears;}
    void set_viewport(int,int,int,int) override {}
    void draw_line(const glm::vec3&,const glm::vec3&,const Color&) override {}
    ICamera* camera=nullptr;
    uint32_t create_framebuffer(int,int)override{return static_cast<uint32_t>(++creates);}
    void on_window_resize(int w,int h)override{++resize_calls;width=w;height=h;}
    void set_active_camera(ICamera* c)override{camera=c;}
    ICamera* get_active_camera()override{return camera;}
    ImTextureID get_framebuffer_texture_id(uint32_t)override{return ImTextureID(0);}
    std::vector<uint32_t> deleted_targets;
    void delete_framebuffer(uint32_t id)override{deleted_targets.push_back(id);}
};
struct StartupFixture {
    WindowProbe window; StartupRenderer renderer; ApplicationConfig app{};
    IconProbe icons;
    StateFixture f;
    std::filesystem::path previous_root=Salix::g_project_root_path;
    explicit StartupFixture(const char* rendering_intent="Planar2D") {
        f.gui.icons=&icons; f.init.icon_manager=&icons; f.init.window=&window;
        f.init.app_config=&app; f.init.renderer=&renderer;
        f.init.renderer_type=RendererType::OpenGL;
        app.window_config.width=640; app.window_config.height=480;
        auto root=std::filesystem::current_path();
        f.projects.set_project_to_load((root/"fixture.salixproj").string());
        f.projects.set_loaded_project_directory(root.string());
        std::filesystem::create_directories(root/"Assets"/"Realms");
        std::ofstream descriptor(root/"fixture.salixproj");
        descriptor<<"project_data:\n"
                    "  project_name: StartupFixture\n"
                    "  realms: [{name: Start, path: Assets/Realms/start.yaml}]\n"
                    "  starting_realm: Start\n"
                    "build_settings: {engine_version: '0.1.0', game_dll_name: NeverLoad.dll}\n"
                    "rendering_settings: {version: 1, intent: "<<rendering_intent<<", logical_width: 640, logical_height: 480, pixels_per_unit: 80, presentation: Fit}\n";
        descriptor.close();
        REQUIRE(descriptor.good());
        std::ofstream out(root/"Assets"/"Realms"/"start.yaml");
        out<<"Entities: [{name: Startup, id: 11}]";
        out.close(); REQUIRE(out.good()); register_types();
    }
    ~StartupFixture(){f.state.on_exit();Salix::g_project_root_path=previous_root;}
    void enter(){f.state.on_enter(f.init);}
    std::string log(){return read_text("editor_init.log");}
};
} // namespace
TEST_SUITE("EditorCRI007_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): s.log().find("engine_context.app_config is NULL!")!=std::string::npos.
    TEST_CASE("CRI007 EditorState: entry rejects missing application configuration") {
        StartupFixture s; s.f.init.app_config=nullptr; s.enter(); CHECK(s.log().find("engine_context.app_config is NULL!")!=std::string::npos); CHECK(s.renderer.creates==0);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): s.log().find("Editor requires an OpenGL renderer")!=std::string::npos.
    TEST_CASE("CRI007 EditorState: entry rejects non OpenGL renderer after dependency checks") {
        StartupFixture s; s.f.init.renderer=&s.f.renderer; s.enter(); CHECK(s.log().find("Editor requires an OpenGL renderer")!=std::string::npos); CHECK(s.f.renderer.creates==0); CHECK(s.window.resizes==0);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): s.f.engine.get_mode()==EngineMode::Editor.
    TEST_CASE("CRI007 EditorState: successful startup changes engine mode and creates panels") {
        StartupFixture s; s.enter(); CHECK(s.f.engine.get_mode()==EngineMode::Editor); CHECK(s.renderer.creates==2); CHECK(s.log().find("FINISHED successfully")!=std::string::npos);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): s.window.resizes==1.
    TEST_CASE("CRI007 EditorState: startup synchronizes window and renderer dimensions") {
        StartupFixture s; s.enter(); CHECK(s.window.resizes==1); CHECK(s.window.width==640); CHECK(s.window.height==480); CHECK(s.renderer.resize_calls==1); CHECK(s.renderer.width==640); CHECK(s.renderer.height==480);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): dynamic_cast<EditorCamera*>(s.renderer.camera)!=nullptr.
    TEST_CASE("CRI007 EditorState: startup installs actual editor camera") {
        StartupFixture s; s.enter(); REQUIRE(s.renderer.camera); CHECK(dynamic_cast<EditorCamera*>(s.renderer.camera)!=nullptr); CHECK(s.renderer.camera->get_is_active());
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): log.find(name)!=std::string::npos.
    TEST_CASE("CRI007 EditorState: startup registers all six workflow panels") {
        StartupFixture s; s.enter(); auto log=s.log(); for(const char* name:{"WorldTreePanel registered","ScryingMirrorPanel registered","RealmDesignerPanel registered","RealmPotalPanel registered","ThemeEditorPanel registered","ProjectSettingsPanel registered"})CHECK(log.find(name)!=std::string::npos);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): s.f.gui.get_dialog("SelectIconImage")!=nullptr.
    TEST_CASE("CRI007 EditorState: startup registers theme image dialog through GUI interface") {
        StartupFixture s; s.enter(); CHECK(s.f.gui.get_dialog("SelectIconImage")!=nullptr);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): out.str().find("Vector size: 1")!=std::string::npos.
    TEST_CASE("CRI007 EditorState: startup reads authored realm from selected project directory") {
        StartupFixture s; std::ostringstream out; auto* previous=std::cout.rdbuf(out.rdbuf()); try{s.enter();}catch(...){std::cout.rdbuf(previous);throw;} std::cout.rdbuf(previous); CHECK(out.str().find("Vector size: 1")!=std::string::npos); CHECK(out.str().find("Startup")!=std::string::npos);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): s.renderer.camera==nullptr.
    TEST_CASE("CRI007 EditorState: purge notification clears renderer camera owned by purged entity") {
        StartupFixture s; s.enter(); Entity e; auto* cam=e.add_element<Camera>(); REQUIRE(cam); s.renderer.set_active_camera(cam); BeforeEntityPurgedEvent event(&e); s.f.state.on_event(event); CHECK(s.renderer.camera==nullptr);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): s.renderer.camera==cam.
    TEST_CASE("CRI007 EditorState: purge notification leaves unrelated renderer camera intact") {
        StartupFixture s; s.enter(); Entity a,b; auto* cam=a.add_element<Camera>(); REQUIRE(cam); s.renderer.set_active_camera(cam); BeforeEntityPurgedEvent event(&b); s.f.state.on_event(event); CHECK(s.renderer.camera==cam); s.renderer.set_active_camera(nullptr);
    }
}

#include <Editor/panels/PanelManager.h>
#include <Editor/panels/IPanel.h>
#include <Editor/events/EntitySelectedEvent.h>
namespace {
using namespace EditorCri;
struct FrameFixture {
    GuiFrame gui; StartupFixture startup;
    explicit FrameFixture(const char* rendering_intent="Planar2D"):startup(rendering_intent){ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_DockingEnable; startup.f.state.set_default_layout_file_for_testing((std::filesystem::current_path()/"test-default.layout").string()); startup.enter(); REQUIRE(context()); context()->grid_settings.snap_enabled=false;}
    EditorContext* context(){return startup.f.state.get_context_for_testing();}
    void frame(){gui.frame([&]{startup.f.state.update(.016f);});}
};
}
TEST_SUITE("EditorCRI009_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): f.context()->realm_is_dirty.
    TEST_CASE("CRI009 EditorState: initial frame rebuilds authored preview exactly once") {
        FrameFixture f; REQUIRE(f.context()->preview_realm); CHECK(f.context()->preview_realm->get_entity_by_id(id(11))==nullptr); f.frame(); auto* live=f.context()->preview_realm->get_entity_by_id(id(11)); REQUIRE(live); CHECK(live->get_name()=="Startup"); CHECK_FALSE(f.context()->realm_is_dirty); f.frame(); CHECK(f.context()->preview_realm->get_entity_by_id(id(11))==live);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): calls[0]==1.
    TEST_CASE("CRI009 EditorState: frame drains deferred commands in order") {
        FrameFixture f; std::vector<int> calls; f.context()->add_deferred_command([&]{calls.push_back(1);}); f.context()->add_deferred_command([&]{calls.push_back(2);}); f.frame(); REQUIRE(calls.size()==2); CHECK(calls[0]==1); CHECK(calls[1]==2); CHECK(f.context()->deferred_commands.empty());
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.context()->selected_entity_id==id(11).
    TEST_CASE("CRI009 EditorState: second frame processes queued entity selection") {
        FrameFixture f; f.frame(); EntitySelectedEvent e(id(11)); f.startup.f.events.dispatch(e); f.frame(); CHECK(f.context()->selected_entity_id==id(11)); CHECK(f.startup.f.events.is_queue_empty());
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.startup.renderer.begins==2.
    TEST_CASE("CRI009 EditorState: render invokes two balanced passes then GUI and depth clear") {
        // Both nonplanar modes retain the existing headless render contract.
        const char* intent="Legacy";
        SUBCASE("Legacy") {intent="Legacy";}
        SUBCASE("Spatial") {intent="Spatial";}
        FrameFixture f(intent); f.frame(); f.startup.f.state.render(&f.startup.renderer); CHECK(f.startup.renderer.begins==2); CHECK(f.startup.renderer.ends==2); CHECK(f.startup.renderer.clears==3); CHECK(f.startup.renderer.depth_clears==1); CHECK(f.startup.f.gui.renders==1); CHECK(f.startup.f.gui.platforms==1);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.startup.renderer.begins==0.
    TEST_CASE("CRI009 EditorState: null render argument does not invoke renderer or GUI") {
        FrameFixture f; f.startup.f.state.render(nullptr); CHECK(f.startup.renderer.begins==0); CHECK(f.startup.renderer.clears==0); CHECK(f.startup.f.gui.renders==0);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.startup.f.gui.dialog_frames==2.
    TEST_CASE("CRI009 EditorState: each frame displays dialogs without native rendering") {
        FrameFixture f; f.frame(); f.frame(); CHECK(f.startup.f.gui.dialog_frames==2); CHECK(f.gui.current->StyleVarStack.Size==0); CHECK(f.gui.current->DisabledStackSize==0);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK_FALSE): f.context()->realm_is_dirty.
    TEST_CASE("CRI009 EditorState: dirty preview rebuild replaces authored entity data") {
        FrameFixture f; f.frame(); auto* a=f.context()->editor_realm_manager->get_archetype(id(11)); REQUIRE(a); a->name="Edited"; f.context()->realm_is_dirty=true; f.frame(); REQUIRE(f.context()->preview_realm->get_entity_by_id(id(11))); CHECK(f.context()->preview_realm->get_entity_by_id(id(11))->get_name()=="Edited"); CHECK_FALSE(f.context()->realm_is_dirty);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): f.context()->selected_element_id.is_valid().
    TEST_CASE("CRI009 EditorState: selected element purge clears pointer and stable ID") {
        FrameFixture f; f.frame(); auto* live=f.context()->preview_realm->get_entity_by_id(id(11)); REQUIRE(live); f.context()->selected_element=live->get_transform(); f.context()->selected_element_id=live->get_transform()->get_id(); BeforeElementPurgedEvent e(f.context()->selected_element_id,id(11)); f.startup.f.state.on_event(e); CHECK(f.context()->selected_element==nullptr); CHECK_FALSE(f.context()->selected_element_id.is_valid());
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.context()->selected_entity==nullptr.
    TEST_CASE("CRI009 EditorState: selected entity purge clears borrowed live pointer") {
        FrameFixture f; f.frame(); auto* live=f.context()->preview_realm->get_entity_by_id(id(11)); REQUIRE(live); f.context()->selected_entity=live; BeforeEntityPurgedEvent e(live); f.startup.f.state.on_event(e); CHECK(f.context()->selected_entity==nullptr);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): f.context()->realm_is_dirty.
    TEST_CASE("CRI009 EditorState: game mode frame updates preview without reloading authored model") {
        FrameFixture f; f.frame(); f.startup.f.init.engine_mode=EngineMode::Game; auto* live=f.context()->preview_realm->get_entity_by_id(id(11)); REQUIRE(live); f.frame(); CHECK(f.context()->preview_realm->get_entity_by_id(id(11))==live); CHECK_FALSE(f.context()->realm_is_dirty);
    }
}

#include <Salix/gui/DialogBox.h>
#include <Salix/gui/IGui.h>
namespace {
using namespace EditorCri;
void check_utility_dialog(const char* key,const char* title){
    StartupFixture s;s.enter();auto* d=s.f.gui.get_dialog(key);REQUIRE(d);CHECK(d->get_key()==key);CHECK(d->get_title()==title);CHECK(d->get_type()==Salix::DialogType::File);CHECK_FALSE((d->get_config().flags&ImGuiFileDialogFlags_ConfirmOverwrite)!=0);
}
}
TEST_SUITE("EditorCRI011_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (check_utility_dialog): "SelectImageFile","Select Image File".
    TEST_CASE("CRI011 EditorState: startup registers image utility dialog through GUI interface") {
        check_utility_dialog("SelectImageFile","Select Image File");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (check_utility_dialog): "SelectAudioFile","Select Audio Clip".
    TEST_CASE("CRI011 EditorState: startup registers audio utility dialog through GUI interface") {
        check_utility_dialog("SelectAudioFile","Select Audio Clip");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (check_utility_dialog): "SelectSourceFile","Select Source File".
    TEST_CASE("CRI011 EditorState: startup registers source utility dialog through GUI interface") {
        check_utility_dialog("SelectSourceFile","Select Source File");
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (check_utility_dialog): "SelectFile","Select File".
    TEST_CASE("CRI011 EditorState: startup registers generic utility dialog through GUI interface") {
        check_utility_dialog("SelectFile","Select File");
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): s.log().find("Utility dialogs registered.")!=std::string::npos.
    TEST_CASE("CRI011 EditorState: utility registration logs success without invoking browser") {
        StartupFixture s;s.enter();CHECK(s.log().find("Utility dialogs registered.")!=std::string::npos);CHECK(s.f.gui.shown_dialog.empty());CHECK(s.f.gui.dialog_frames==0);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): s.f.gui.get_dialog(k)==d.
    TEST_CASE("CRI011 EditorState: existing registered dialog retains callback and identity") {
        StartupFixture s;std::string k="SelectImageFile",title="Existing";auto* d=s.f.gui.create_dialog(k,title,Salix::DialogType::File,false);REQUIRE(d);d->set_filters("Existing filter");s.enter();CHECK(s.f.gui.get_dialog(k)==d);CHECK(d->get_filters()=="Existing filter");
    }

    // QA-006 teaching: Personal layout/preferences and project selection are distinct from authored Realm data. Picker actions are validated before replacing a project; cancellation or failed publication must leave current work.
    // Observable (CHECK): a!=b.
    TEST_CASE("CRI011 EditorState: all registered dialogs have independent storage") {
        StartupFixture s;s.enter();auto* a=s.f.gui.get_dialog("SelectImageFile");auto* b=s.f.gui.get_dialog("SelectAudioFile");REQUIRE(a);REQUIRE(b);CHECK(a!=b);a->set_default_path("images");CHECK(b->get_default_path()==".");
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): s.log().find("Utility dialog registration incomplete.")!=std::string::npos.
    TEST_CASE("CRI011 EditorState: failed registration is reported without opening native dialog") {
        StartupFixture s;struct Reset{~Reset(){SDLImGui::set_force_dialog_insert_failure_for_testing(false);}} reset;SDLImGui::set_force_dialog_insert_failure_for_testing(true);s.enter();CHECK(s.log().find("Utility dialog registration incomplete.")!=std::string::npos);CHECK(s.f.gui.shown_dialog.empty());CHECK(s.f.gui.get_dialog("SelectFile")==nullptr);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): s.f.gui.get_dialog("SelectFile")==nullptr.
    TEST_CASE("CRI011 EditorState: startup failure does not register utility dialogs") {
        StartupFixture s;s.f.init.window=nullptr;s.enter();CHECK(s.f.gui.get_dialog("SelectFile")==nullptr);CHECK(s.f.gui.get_dialog("SelectImageFile")==nullptr);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.startup.f.gui.get_dialog("SelectSourceFile")==d.
    TEST_CASE("CRI011 EditorState: frame updates retain registered dialog identity without opening it") {
        FrameFixture f;auto* d=f.startup.f.gui.get_dialog("SelectSourceFile");REQUIRE(d);f.frame();f.frame();CHECK(f.startup.f.gui.get_dialog("SelectSourceFile")==d);CHECK(f.startup.f.gui.shown_dialog.empty());CHECK(f.startup.f.gui.dialog_frames==2);
    }
}

namespace {
using namespace EditorCri;
void open_workflow_panel(const char* name){
    StartupFixture s;s.enter();auto* panel=s.f.state.get_panel_for_testing(name);REQUIRE(panel);
    panel->set_visibility(false);CHECK_FALSE(panel->get_visibility());
    s.f.state.show_panel_for_testing(name);CHECK(panel->get_visibility());
    CHECK(s.f.state.get_panel_for_testing(name)==panel);
}
}
TEST_SUITE("EditorCRI013_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Helper starts the fixture, hides a registered panel, invokes show_panel_for_testing and checks visibility plus same panel pointer.
    TEST_CASE("CRI013 EditorState: theme menu reveals existing theme editor") {
        open_workflow_panel("Theme Editor Panel");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Helper starts the fixture, hides a registered panel, invokes show_panel_for_testing and checks visibility plus same panel pointer.
    TEST_CASE("CRI013 EditorState: settings menu reveals existing project settings") {
        open_workflow_panel("Project Settings Panel");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Helper starts the fixture, hides a registered panel, invokes show_panel_for_testing and checks visibility plus same panel pointer.
    TEST_CASE("CRI013 EditorState: view menu reveals existing world tree") {
        open_workflow_panel("World Tree Panel");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Helper starts the fixture, hides a registered panel, invokes show_panel_for_testing and checks visibility plus same panel pointer.
    TEST_CASE("CRI013 EditorState: view menu reveals existing inspector") {
        open_workflow_panel("Scrying Mirror Panel");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Helper starts the fixture, hides a registered panel, invokes show_panel_for_testing and checks visibility plus same panel pointer.
    TEST_CASE("CRI013 EditorState: view menu reveals existing designer viewport") {
        open_workflow_panel("Realm Designer");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Helper starts the fixture, hides a registered panel, invokes show_panel_for_testing and checks visibility plus same panel pointer.
    TEST_CASE("CRI013 EditorState: view menu reveals existing portal viewport") {
        open_workflow_panel("Realm Portal");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): ctx->editor_camera->get_projection_mode()==ProjectionMode::Orthographic.
    TEST_CASE("CRI013 EditorState: projection menu changes the live editor camera") {
        StartupFixture s;s.enter();auto* ctx=s.f.state.get_context_for_testing();REQUIRE(ctx);REQUIRE(ctx->editor_camera);s.f.state.choose_projection_for_testing(true);CHECK(ctx->editor_camera->get_projection_mode()==ProjectionMode::Orthographic);s.f.state.choose_projection_for_testing(false);CHECK(ctx->editor_camera->get_projection_mode()==ProjectionMode::Perspective);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): s.f.engine.is_running().
    TEST_CASE("CRI013 EditorState: exit menu requests engine shutdown without destroying context") {
        FrameFixture f;f.frame();f.frame();auto& s=f.startup;s.f.engine.is_running(true);
        auto* context=s.f.state.get_context_for_testing();REQUIRE(context);
        s.f.state.request_exit_for_testing();CHECK(s.f.engine.is_running());
        f.frame();CHECK_FALSE(s.f.engine.is_running());CHECK(s.f.state.get_context_for_testing()==context);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): s.f.state.get_panel_for_testing("Missing")==nullptr.
    TEST_CASE("CRI013 EditorState: unknown panel action leaves existing panel unchanged") {
        StartupFixture s;s.enter();auto* p=s.f.state.get_panel_for_testing("World Tree Panel");REQUIRE(p);p->set_visibility(false);s.f.state.show_panel_for_testing("Missing");CHECK_FALSE(p->get_visibility());CHECK(s.f.state.get_panel_for_testing("Missing")==nullptr);
    }

    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): s.get_panel_for_testing("World Tree Panel")==nullptr.
    TEST_CASE("CRI013 EditorState: menu actions before startup are harmless") {
        EditorState s;CHECK_NOTHROW(s.show_panel_for_testing("Theme Editor Panel"));CHECK_NOTHROW(s.choose_projection_for_testing(true));CHECK_NOTHROW(s.request_exit_for_testing());CHECK(s.get_panel_for_testing("World Tree Panel")==nullptr);
    }
}

#include <Salix/gui/imgui/ImGuiFont.h>
namespace {
using namespace EditorCri;
struct StateMenuFixture {
    GuiFrame gui; StartupFixture startup;
    explicit StateMenuFixture(EngineInterface* engine=nullptr,Salix::ProjectManager* projects=nullptr){
        if(engine) startup.f.init.engine=engine;
        if(projects) {
            const auto root=std::filesystem::current_path();
            projects->set_project_to_load((root/"fixture.salixproj").string());
            projects->set_loaded_project_directory(root.string());
            startup.f.init.project_manager=projects;
        }
        startup.enter();startup.f.init.engine->is_running(true);
    }
    void frame(const char* open=nullptr){gui.frame([&]{
        ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(800,600),ImGuiCond_Always);
        ImGui::Begin("CRI014 Menu Host",nullptr,ImGuiWindowFlags_MenuBar|ImGuiWindowFlags_NoSavedSettings);
        if(open){ImGui::PushID("##MenuBar");ImGui::OpenPopup(open);ImGui::PopID();}
        startup.f.state.draw_main_menu_for_testing();
        ImGui::End();
    });}
    void open(const char* menu){
        frame();frame(menu);frame();frame();
        REQUIRE(gui.current->OpenPopupStack.Size==1);
        auto* w=gui.current->OpenPopupStack[0].Window;REQUIRE(w);
        CHECK((w->Flags&ImGuiWindowFlags_ChildMenu)!=0);
        CHECK(w->DC.CursorMaxPos.y>w->DC.CursorStartPos.y);
    }
};
}
TEST_SUITE("EditorCRI014_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): (order==std::vector<int>{1,2}).
    TEST_CASE("CRI014 EditorState: new deferred commands execute next frame without invalidating current batch") {
        FrameFixture f;std::vector<int> order;f.context()->add_deferred_command([&]{order.push_back(1);f.context()->add_deferred_command([&]{order.push_back(3);});});f.context()->add_deferred_command([&]{order.push_back(2);});f.frame();CHECK((order==std::vector<int>{1,2}));REQUIRE(f.context()->deferred_commands.size()==1);f.frame();CHECK((order==std::vector<int>{1,2,3}));CHECK(f.context()->deferred_commands.empty());
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): calls==0.
    TEST_CASE("CRI014 EditorState: large deferred enqueue remains intact for next frame") {
        FrameFixture f;int calls=0;f.context()->add_deferred_command([&]{for(int i=0;i<64;++i)f.context()->add_deferred_command([&]{++calls;});});f.frame();CHECK(calls==0);CHECK(f.context()->deferred_commands.size()==64);f.frame();CHECK(calls==64);CHECK(f.context()->deferred_commands.empty());
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): calls==1.
    TEST_CASE("CRI014 EditorState: callback clearing next frame queue does not cancel current batch") {
        FrameFixture f;int calls=0;f.context()->add_deferred_command([&]{f.context()->add_deferred_command([&]{calls+=100;});f.context()->clear_deferred_commands();});f.context()->add_deferred_command([&]{++calls;});f.frame();CHECK(calls==1);f.frame();CHECK(calls==1);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.gui.current->FontStack.Size==0.
    TEST_CASE("CRI014 EditorState: active synthetic font is pushed and popped in actual frame") {
        FrameFixture f;auto font=std::make_unique<ImGuiFont>("","FixtureFont",13.0f);font->set_imgui_font_ptr(ImGui::GetIO().Fonts->Fonts[0]);REQUIRE(f.startup.f.fonts.register_font(std::move(font)));REQUIRE(f.startup.f.fonts.set_active_font("FixtureFont"));f.frame();f.frame();CHECK(f.gui.current->FontStack.Size==0);CHECK(f.startup.f.gui.dialog_frames==2);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): f.gui.current->FontStack.Size==0.
    TEST_CASE("CRI014 EditorState: font metadata without atlas pointer leaves font stack balanced") {
        FrameFixture f;auto font=std::make_unique<ImGuiFont>("","Unloaded",13.0f);REQUIRE(f.startup.f.fonts.register_font(std::move(font)));REQUIRE(f.startup.f.fonts.set_active_font("Unloaded"));f.frame();CHECK(f.gui.current->FontStack.Size==0);CHECK(f.startup.f.gui.dialog_frames==1);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): m.startup.f.engine.is_running().
    TEST_CASE("CRI014 EditorState: File menu renders actual popup without stopping engine") {
        StateMenuFixture m;m.open("File");CHECK(m.startup.f.engine.is_running());CHECK(m.startup.f.state.get_context_for_testing()!=nullptr);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): p->get_visibility().
    TEST_CASE("CRI014 EditorState: Edit menu renders actual popup without showing hidden settings") {
        StateMenuFixture m;auto* p=m.startup.f.state.get_panel_for_testing("Project Settings Panel");REQUIRE(p);p->set_visibility(false);m.open("Edit");CHECK_FALSE(p->get_visibility());
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): c->get_projection_mode()==original.
    TEST_CASE("CRI014 EditorState: View menu renders actual popup without changing camera projection") {
        StateMenuFixture m;auto* c=m.startup.f.state.get_context_for_testing()->editor_camera;REQUIRE(c);auto original=c->get_projection_mode();m.open("View");CHECK(c->get_projection_mode()==original);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): f.context()->main_camera==nullptr.
    TEST_CASE("CRI014 EditorState: purging current main camera clears borrowed Editor pointer") {
        FrameFixture f;f.frame();auto* e=f.context()->preview_realm->create_entity(id(21),"Camera");auto* c=e->add_element<Camera>();REQUIRE(c);f.context()->main_camera=c;BeforeEntityPurgedEvent event(e);f.startup.f.state.on_event(event);CHECK(f.context()->main_camera==nullptr);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): f.context()->main_camera==c.
    TEST_CASE("CRI014 EditorState: purging unrelated entity retains main camera pointer") {
        FrameFixture f;f.frame();auto* e=f.context()->preview_realm->create_entity(id(21),"Camera");auto* c=e->add_element<Camera>();REQUIRE(c);f.context()->main_camera=c;auto* other=f.context()->preview_realm->get_entity_by_id(id(11));REQUIRE(other);BeforeEntityPurgedEvent event(other);f.startup.f.state.on_event(event);CHECK(f.context()->main_camera==c);
    }
}

namespace {
using namespace EditorCri;
struct StateMenuActionFixture : StateMenuFixture {
    using StateMenuFixture::StateMenuFixture;
    void activate(const char* label) {
        REQUIRE(gui.current->OpenPopupStack.Size > 0);
        auto* popup = gui.current->OpenPopupStack.back().Window;
        REQUIRE(popup);
        // MenuItemEx and BeginMenuEx both use PushID(label) + Selectable("").
        ImGui::ActivateItemByID(ImHashStr("", 0, popup->GetID(label)));
        frame();
    }
    void submenu(const char* label) {
        activate(label);
        frame();
        frame();
        REQUIRE(gui.current->OpenPopupStack.Size == 2);
        REQUIRE(gui.current->OpenPopupStack.back().Window);
        CHECK((gui.current->OpenPopupStack.back().Window->Flags & ImGuiWindowFlags_ChildMenu) != 0);
    }
    void reveal(const char* parent, const char* entry, const char* panel, const char* child = nullptr) {
        auto* p = startup.f.state.get_panel_for_testing(panel);
        REQUIRE(p);
        p->set_visibility(false);
        open(parent);
        if (child) submenu(child);
        CHECK_FALSE(p->get_visibility());
        activate(entry);
        CHECK(p->get_visibility());
        CHECK(startup.f.state.get_panel_for_testing(panel) == p);
    }
};
}
TEST_SUITE("EditorCRI017_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Actual headless menu helper hides the registered panel, activates parent/optional submenu/entry and verifies visibility and unchanged panel identity.
    TEST_CASE("CRI017 EditorState: actual Edit Theme menu reveals registered theme panel") {
        StateMenuActionFixture f;
        f.reveal("Edit", "Theme", "Theme Editor Panel");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Actual headless menu helper hides the registered panel, activates parent/optional submenu/entry and verifies visibility and unchanged panel identity.
    TEST_CASE("CRI017 EditorState: actual Edit Project Settings menu reveals registered settings panel") {
        StateMenuActionFixture f;
        f.reveal("Edit", "Project Settings", "Project Settings Panel");
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): f.startup.f.engine.is_running().
    TEST_CASE("CRI017 EditorState: actual File Exit menu stops engine without replacing editor context") {
        StateMenuActionFixture f;
        auto* context = f.startup.f.state.get_context_for_testing();
        REQUIRE(context);
        f.open("File");
        REQUIRE(f.startup.f.engine.is_running());
        f.activate("Exit");
        CHECK(f.startup.f.engine.is_running());
        f.gui.frame([&]{f.startup.f.state.update(.016f);});
        f.gui.frame([&]{f.startup.f.state.update(.016f);});
        CHECK_FALSE(f.startup.f.engine.is_running());
        CHECK(f.startup.f.state.get_context_for_testing() == context);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Actual headless menu helper hides the registered panel, activates parent/optional submenu/entry and verifies visibility and unchanged panel identity.
    TEST_CASE("CRI017 EditorState: actual View Panels submenu reveals World Tree") {
        StateMenuActionFixture f;
        f.reveal("View", "World Tree", "World Tree Panel", "Panels");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Actual headless menu helper hides the registered panel, activates parent/optional submenu/entry and verifies visibility and unchanged panel identity.
    TEST_CASE("CRI017 EditorState: actual View Panels submenu reveals Scrying Mirror") {
        StateMenuActionFixture f;
        f.reveal("View", "Scrying Mirror", "Scrying Mirror Panel", "Panels");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Actual headless menu helper hides the registered panel, activates parent/optional submenu/entry and verifies visibility and unchanged panel identity.
    TEST_CASE("CRI017 EditorState: actual View Panels submenu reveals Realm Designer") {
        StateMenuActionFixture f;
        f.reveal("View", "Realm Designer", "Realm Designer", "Panels");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (helper or smoke boundary): Actual headless menu helper hides the registered panel, activates parent/optional submenu/entry and verifies visibility and unchanged panel identity.
    TEST_CASE("CRI017 EditorState: actual View Panels submenu reveals Realm Portal") {
        StateMenuActionFixture f;
        f.reveal("View", "Realm Portal", "Realm Portal", "Panels");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): camera->get_projection_mode() == ProjectionMode::Orthographic.
    TEST_CASE("CRI017 EditorState: actual camera menu selects perspective projection") {
        StateMenuActionFixture f;
        auto* camera = f.startup.f.state.get_context_for_testing()->editor_camera;
        REQUIRE(camera);
        camera->set_projection_mode(ProjectionMode::Orthographic);
        f.open("View");
        f.submenu("Editor Camera");
        CHECK(camera->get_projection_mode() == ProjectionMode::Orthographic);
        f.activate("Perspective");
        CHECK(camera->get_projection_mode() == ProjectionMode::Perspective);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): camera->get_projection_mode() == ProjectionMode::Perspective.
    TEST_CASE("CRI017 EditorState: actual camera menu selects orthographic projection") {
        StateMenuActionFixture f;
        auto* camera = f.startup.f.state.get_context_for_testing()->editor_camera;
        REQUIRE(camera);
        camera->set_projection_mode(ProjectionMode::Perspective);
        f.open("View");
        f.submenu("Editor Camera");
        CHECK(camera->get_projection_mode() == ProjectionMode::Perspective);
        f.activate("Orthographic");
        CHECK(camera->get_projection_mode() == ProjectionMode::Orthographic);
    }
}

TEST_SUITE("EditorCRI018_EditorState") {
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): context->editor_camera->get_projection_mode() == projection.
    TEST_CASE("CRI018 EditorState: actual camera debug menu renders diagnostic window without changing projection") {
        StateMenuActionFixture f;
        auto* context = f.startup.f.state.get_context_for_testing();
        REQUIRE(context);
        REQUIRE(context->editor_camera);
        const auto projection = context->editor_camera->get_projection_mode();
        f.open("View");
        f.submenu("Editor Camera");
        f.activate("Debug Window");
        auto* window = ImGui::FindWindowByName("Camera Debug Info");
        REQUIRE(window);
        CHECK((window->WasActive || window->Active));
        CHECK(context->editor_camera->get_projection_mode() == projection);
        CHECK(f.startup.f.engine.is_running());
    }
}

TEST_SUITE("EditorCRI023_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): (gizmo->Flags & ImGuiWindowFlags_NoInputs)==ImGuiWindowFlags_NoInputs.
    TEST_CASE("CRI023 EditorState: running engine initializes gizmo frame and preserves preview across frames") {
        FrameFixture f;
        f.startup.f.engine.running=true;
        f.frame();
        auto* live=f.context()->preview_realm->get_entity_by_id(id(11));
        REQUIRE(live);
        auto* gizmo=ImGui::FindWindowByName("gizmo");
        REQUIRE(gizmo);
        CHECK(gizmo->Active);
        CHECK((gizmo->Flags & ImGuiWindowFlags_NoInputs)==ImGuiWindowFlags_NoInputs);
        f.frame();
        CHECK(f.context()->preview_realm->get_entity_by_id(id(11))==live);
        CHECK(f.startup.f.gui.dialog_frames==2);
        CHECK(f.gui.current->StyleVarStack.Size==0);
        CHECK(f.startup.f.engine.is_running());
    }
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): f.context()->preview_realm->get_entity_by_id(id(11))!=nullptr.
    TEST_CASE("CRI023 EditorState: stopped engine does not begin gizmo frame after running frame") {
        FrameFixture f;
        f.startup.f.engine.running=true;f.frame();
        auto* gizmo=ImGui::FindWindowByName("gizmo");
        REQUIRE(gizmo);
        REQUIRE(gizmo->Active);
        f.startup.f.engine.running=false;f.frame();
        CHECK_FALSE(gizmo->Active);
        CHECK(f.context()->preview_realm->get_entity_by_id(id(11))!=nullptr);
        CHECK(f.startup.f.gui.dialog_frames==2);
    }
}

namespace {
// Keep the existing headless render-pass probe, but expose the actual
// OpenGL backend so its diagnostic cube dependency guards are exercised.
// The real OpenGLRenderer is never initialized with GPU resources.
struct DiagnosticRouteRenderer : StartupRenderer {
    bool bind_backend_camera=true;
    int boxes=0;
    OpenGLRenderer* as_opengl_renderer() override {return this;}
    void set_active_camera(ICamera* c) override {
        StartupRenderer::set_active_camera(c);
        OpenGLRenderer::set_active_camera(bind_backend_camera?c:nullptr);
    }
    void draw_wire_box(const glm::mat4&,const Color&) override {++boxes;}
};
struct DiagnosticErrorCapture {
    std::ostringstream output;
    std::streambuf* previous;
    DiagnosticErrorCapture():previous(std::cerr.rdbuf(output.rdbuf())){}
    ~DiagnosticErrorCapture(){std::cerr.rdbuf(previous);}
};
}
TEST_SUITE("EditorCRI026_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): log.find("simple_3d_shader is null in draw_cube()")!=std::string::npos.
    TEST_CASE("CRI026 EditorState: diagnostic cube missing dependencies does not interrupt headless render passes") {
        GuiFrame gui;
        DiagnosticRouteRenderer renderer;
        StartupFixture s("Spatial");
        s.f.init.renderer=&renderer;
        ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_DockingEnable;
        SUBCASE("backend camera missing") {renderer.bind_backend_camera=false;}
        SUBCASE("backend camera present but shader missing") {renderer.bind_backend_camera=true;}
        s.enter();
        REQUIRE(s.f.state.get_context_for_testing());
        s.f.state.get_context_for_testing()->grid_settings.snap_enabled=false;
        gui.frame([&]{s.f.state.update(.016f);});
        DiagnosticErrorCapture errors;
        s.f.state.render(&renderer);
        const auto log=errors.output.str();
        if(renderer.bind_backend_camera)
            CHECK(log.find("simple_3d_shader is null in draw_cube()")!=std::string::npos);
        else
            CHECK(log.find("Attempted to draw_cube with no active camera set")!=std::string::npos);
        CHECK(renderer.begins==2);
        CHECK(renderer.ends==2);
        CHECK(renderer.clears==3);
        CHECK(renderer.depth_clears==1);
        CHECK(s.f.gui.renders==1);
        CHECK(s.f.gui.platforms==1);
    }
}

TEST_SUITE("EditorCRI044_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK): editor_mode_requests==1.
    TEST_CASE("CRI044 EditorState: startup in live data mode reports unsupported loading path without loading YAML") {
        StartupFixture s;
        int editor_mode_requests=0;
        // The engine receives set_mode after EditorContext creation and
        // before the initial realm load. Supply an existing valid data mode
        // at that dependency boundary; no invalid enum values are injected.
        s.f.engine.mode_callback=[&](EngineMode mode) {
            if(mode!=EngineMode::Editor) return;
            ++editor_mode_requests;
            auto* context=s.f.state.get_context_for_testing();
            REQUIRE(context);
            context->data_mode=EditorDataMode::Live;
        };
        DiagnosticErrorCapture errors;
        s.enter();
        auto* context=s.f.state.get_context_for_testing();
        REQUIRE(context);
        REQUIRE(context->editor_realm_manager);
        CHECK(editor_mode_requests==1);
        CHECK(context->data_mode==EditorDataMode::Live);
        CHECK(context->editor_realm_manager->realm_is_empty());
        CHECK(context->editor_realm_manager->get_archetype(id(11))==nullptr);
        CHECK(errors.output.str().find("Invalid EditorDataMode detected!")!=std::string::npos);
        CHECK(s.f.engine.get_mode()==EngineMode::Editor);
        CHECK(s.renderer.creates==2);
        CHECK(s.window.resizes==1);
    }
}

TEST_SUITE("EditorCRI045_EditorState") {
    using namespace EditorCri;

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): f.context()->realm_is_dirty.
    TEST_CASE("CRI045 EditorState: update inside a genuinely docked window applies existing docking restriction") {
        FrameFixture f;
        const char* guest_name="CRI045 Docked Guest";
        ImGuiID dockspace_id=0;
        bool docked_with_host=false;
        bool restriction_before=false;
        bool restriction_after=false;
        bool current_window_restored=false;
        bool stacks_balanced=false;
        bool editor_host_not_docked=false;

        // Create and submit a genuine dockspace in an independent ImGui
        // window. The docking API establishes all window/node ownership.
        // No fabricated DockNode or HostWindow pointers are installed.
        auto frame=[&](bool update_editor) {
            f.gui.frame([&] {
                ImGui::SetNextWindowPos(ImVec2(20,20),ImGuiCond_Always);
                ImGui::SetNextWindowSize(ImVec2(600,400),ImGuiCond_Always);
                ImGui::Begin("CRI045 Dock Host",nullptr,
                    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking);
                if(!dockspace_id) {
                    dockspace_id=ImGui::GetID("CRI045 Test Dockspace");
                    ImGui::DockBuilderAddNode(dockspace_id,ImGuiDockNodeFlags_DockSpace);
                    ImGui::DockBuilderSetNodeSize(dockspace_id,ImVec2(580,360));
                    ImGui::DockBuilderDockWindow(guest_name,dockspace_id);
                    ImGui::DockBuilderFinish(dockspace_id);
                }
                ImGui::DockSpace(dockspace_id,ImVec2(0,0));
                ImGui::End();

                ImGui::SetNextWindowDockID(dockspace_id,ImGuiCond_Always);
                ImGui::Begin(guest_name);
                ImGui::TextUnformatted("Docked fixture content");
                if(update_editor) {
                    auto* guest=ImGui::GetCurrentWindow();
                    auto* node=guest->DockNode;
                    docked_with_host=node && node->HostWindow;
                    if(docked_with_host) {
                        const auto node_id=node->ID;
                        const int windows=f.gui.current->CurrentWindowStack.Size;
                        const int styles=f.gui.current->StyleVarStack.Size;
                        const int colors=f.gui.current->ColorStack.Size;
                        restriction_before=(node->LocalFlags & ImGuiDockNodeFlags_NoDockingOverOther)!=0;

                        // Execute the existing EditorState frame while the
                        // guest is current, not through a copied test helper.
                        f.startup.f.state.update(.016f);

                        auto* current_node=ImGui::DockBuilderGetNode(node_id);
                        restriction_after=current_node &&
                            (current_node->LocalFlags & ImGuiDockNodeFlags_NoDockingOverOther)!=0;
                        current_window_restored=ImGui::GetCurrentWindow()==guest;
                        stacks_balanced=f.gui.current->CurrentWindowStack.Size==windows &&
                            f.gui.current->StyleVarStack.Size==styles &&
                            f.gui.current->ColorStack.Size==colors;
                        auto* editor_host=ImGui::FindWindowByName("Salix Editor Dockspace");
                        editor_host_not_docked=editor_host &&
                            (editor_host->Flags & ImGuiWindowFlags_NoDocking)!=0 &&
                            editor_host->DockNode==nullptr;
                    }
                }
                ImGui::End();
            });
        };

        frame(false);
        frame(false);
        frame(true);
        REQUIRE(docked_with_host);
        CHECK_FALSE(restriction_before);
        CHECK(restriction_after);
        CHECK(current_window_restored);
        CHECK(stacks_balanced);
        CHECK(editor_host_not_docked);
        REQUIRE(f.context()->preview_realm);
        auto* live=f.context()->preview_realm->get_entity_by_id(id(11));
        REQUIRE(live);
        CHECK_FALSE(f.context()->realm_is_dirty);

        // Preview synchronization runs after the frame's event drain and
        // queues OnMainCameraChangedEvent, even without an authored camera.
        CHECK_FALSE(f.startup.f.events.is_queue_empty());
        // The subsequent regular editor frame must drain that notification
        // without rebuilding the already synchronized preview.
        f.frame();
        CHECK(f.startup.f.events.is_queue_empty());
        CHECK_FALSE(f.context()->realm_is_dirty);
        CHECK(f.context()->preview_realm->get_entity_by_id(id(11))==live);
    }
}

TEST_SUITE("EditorCRI047_EditorState") {
    using namespace EditorCri;

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): f.context()->realm_is_dirty.
    TEST_CASE("CRI047 EditorState: preexisting docked window with editor host name receives both restrictions") {
        FrameFixture f;
        const char* editor_name="Salix Editor Dockspace";
        ImGuiID outer_id=0;
        const ImGuiDockNodeFlags restrictions=ImGuiDockNodeFlags_NoDockingOverOther |
            ImGuiDockNodeFlags_NoDockingSplitOther;
        bool ready=false;
        bool initially_unrestricted=false;
        bool restrictions_applied=false;
        bool same_window=false;
        bool balanced=false;
        bool flags_preserved=false;

        // ImGui uses the first Begin() flags for all subsequent Begin()
        // calls with the same name in a frame. Exercise the real name
        // collision case, with a docked window already submitted by
        // another UI producer. Do not modify any internal node pointers.
        auto frame=[&](bool update_editor) {
            f.gui.frame([&] {
                ImGui::SetNextWindowPos(ImVec2(30,30),ImGuiCond_Always);
                ImGui::SetNextWindowSize(ImVec2(900,650),ImGuiCond_Always);
                ImGui::Begin("CRI047 Outer Dock Host",nullptr,
                    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking);
                if(!outer_id) {
                    outer_id=ImGui::GetID("CRI047 Outer Dockspace");
                    ImGui::DockBuilderAddNode(outer_id,ImGuiDockNodeFlags_DockSpace);
                    ImGui::DockBuilderSetNodeSize(outer_id,ImVec2(880,600));
                    ImGui::DockBuilderDockWindow(editor_name,outer_id);
                    ImGui::DockBuilderFinish(outer_id);
                }
                ImGui::DockSpace(outer_id,ImVec2(0,0));
                ImGui::End();

                ImGui::SetNextWindowDockID(outer_id,ImGuiCond_Always);
                ImGui::Begin(editor_name,nullptr,ImGuiWindowFlags_MenuBar |
                    ImGuiWindowFlags_NoSavedSettings);
                auto* host=ImGui::GetCurrentWindow();
                ImGui::TextUnformatted("Preexisting UI producer");
                const auto node_id=host->DockNode ? host->DockNode->ID : ImGuiID(0);
                const bool has_host=host->DockNode && host->DockNode->HostWindow;
                if(update_editor && has_host)
                    initially_unrestricted=(host->DockNode->LocalFlags & restrictions)==0;
                ImGui::End();

                if(update_editor && has_host) {
                    ready=true;
                    auto* previous=ImGui::GetCurrentWindow();
                    const int windows=f.gui.current->CurrentWindowStack.Size;
                    const int styles=f.gui.current->StyleVarStack.Size;
                    const int colors=f.gui.current->ColorStack.Size;

                    // A second Begin of the named host happens within
                    // update; the first producer's docking state remains.
                    f.startup.f.state.update(.016f);

                    auto* actual=ImGui::FindWindowByName(editor_name);
                    auto* node=ImGui::DockBuilderGetNode(node_id);
                    same_window=actual==host && actual->BeginCount==2 &&
                        node && actual->DockNode==node;
                    restrictions_applied=node && (node->LocalFlags & restrictions)==restrictions;
                    flags_preserved=actual && (actual->Flags & ImGuiWindowFlags_NoDocking)==0;
                    balanced=ImGui::GetCurrentWindow()==previous &&
                        f.gui.current->CurrentWindowStack.Size==windows &&
                        f.gui.current->StyleVarStack.Size==styles &&
                        f.gui.current->ColorStack.Size==colors;
                }
            });
        };

        frame(false);
        frame(false);
        frame(true);
        REQUIRE(ready);
        CHECK(initially_unrestricted);
        CHECK(same_window);
        CHECK(flags_preserved);
        CHECK(restrictions_applied);
        CHECK(balanced);
        REQUIRE(f.context()->preview_realm);
        CHECK(f.context()->preview_realm->get_entity_by_id(id(11))!=nullptr);
        CHECK_FALSE(f.context()->realm_is_dirty);
    }
}

// CRI071b: EditorState must not infer spatial support from legacy IRenderer methods.
namespace {
    struct NonSpatialFrameProbe final : Salix::SDLRenderer {
        int clears = 0;
        void clear() override { ++clears; }
    };
}
TEST_SUITE("CRI071b") {
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): nonspatial.clears == 0.
    TEST_CASE("initialized Editor rejects a nonspatial frame renderer") {
        FrameFixture f("Spatial");
        f.frame();
        NonSpatialFrameProbe nonspatial;
        Salix::IRenderer* common = &nonspatial;
        REQUIRE(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
        f.startup.f.state.render(common);
        CHECK(nonspatial.clears == 0);
        CHECK(f.startup.renderer.begins == 0);
        CHECK(f.startup.renderer.ends == 0);
        CHECK(f.startup.renderer.depth_clears == 0);
        CHECK(f.startup.f.gui.renders == 0);
        // The rejected frame must not prevent normal spatial rendering.
        f.startup.f.state.render(&f.startup.renderer);
        CHECK(f.startup.renderer.begins == 2);
        CHECK(f.startup.renderer.ends == 2);
        CHECK(f.startup.renderer.depth_clears == 1);
        CHECK(f.startup.f.gui.renders == 1);
    }
}

TEST_SUITE("CRI071c") {
    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): dynamic_cast<Salix::OpenGLRenderer*>(common) == nullptr.
    TEST_CASE("headless viewport probe exposes spatial capability without a native backend") {
        EditorCri::RenderProbe renderer;
        Salix::IRenderer* common = &renderer;
        auto* spatial = dynamic_cast<Salix::IRenderer3D*>(common);
        REQUIRE(spatial != nullptr);
        CHECK(dynamic_cast<Salix::OpenGLRenderer*>(common) == nullptr);
        CHECK(dynamic_cast<Salix::ISDLRendererAccess*>(common) == nullptr);
        CHECK(common->get_window() == nullptr);
        EditorCri::FixtureTexture texture;
        const glm::mat4 matrix(1.0f);
        spatial->draw_sprite(&texture, matrix, Salix::Color{});
        REQUIRE(renderer.sprites.size() == 1);
        CHECK(renderer.sprites.front().texture == &texture);
        CHECK(renderer.sprites.front().matrix == matrix);
    }
}

TEST_SUITE("CRI077p2a_Editor") {
    using namespace EditorCri;
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK): context->project_config.project_data.project_name=="StartupFixture".
    TEST_CASE("Editor opens declared Realm instead of old hardcoded path and retains settings") {
        StartupFixture s;
        const auto root=std::filesystem::current_path();
        std::filesystem::create_directories(root/"Assets"/"Scenes");
        {std::ofstream out(root/"Assets"/"Scenes"/"default_realm.yaml");out<<"Entities: [{name: WrongRealm, id: 99}]";}
        s.f.projects.set_loaded_project_directory("StaleDirectory");
        s.enter();
        auto* context=s.f.state.get_context_for_testing();
        REQUIRE(context);
        CHECK(context->project_config.project_data.project_name=="StartupFixture");
        CHECK(context->project_config.project_data.starting_realm=="Start");
        CHECK(context->project_config.rendering_settings.intent==ProjectRenderingIntent::Planar2D);
        CHECK(context->project_config.rendering_settings.pixels_per_unit==80);
        CHECK(context->editor_realm_manager->get_archetype(id(11))!=nullptr);
        CHECK(context->editor_realm_manager->get_archetype(id(99))==nullptr);
        CHECK(s.f.projects.get_active_project()==nullptr);
        CHECK(context->active_project==nullptr);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): context->project_config.project_data.project_name=="JSON Editor".
    TEST_CASE("Editor accepts JSON descriptor pointing to an authored YAML Realm") {
        StartupFixture s;
        const auto root=std::filesystem::current_path();
        {std::ofstream out(root/"fixture.salixproj");
         out<<R"({"project_data":{"project_name":"JSON Editor","realms":[{"name":"Start","path":"Assets/Realms/start.yaml"}],"starting_realm":"Start"},"build_settings":{"engine_version":"0.1.0","game_dll_name":"NeverLoad.dll"}})";}
        s.enter();
        auto* context=s.f.state.get_context_for_testing();
        REQUIRE(context);
        CHECK(context->project_config.project_data.project_name=="JSON Editor");
        CHECK(context->project_config.rendering_settings.is_legacy_default());
        CHECK(context->editor_realm_manager->get_archetype(id(11))!=nullptr);
        CHECK(s.f.projects.get_active_project()==nullptr);
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK): s.log().find("Editor project selection rejected")!=std::string::npos.
    TEST_CASE("Editor rejects malformed descriptor before panel creation or mode change") {
        StartupFixture s;
        const auto before=Salix::g_project_root_path;
        {std::ofstream out("fixture.salixproj");out<<"invalid";}
        s.enter();
        CHECK(s.log().find("Editor project selection rejected")!=std::string::npos);
        CHECK(s.f.state.get_context_for_testing()==nullptr);
        CHECK(s.renderer.creates==0);
        CHECK(s.f.engine.get_mode()==EngineMode::None);
        CHECK(Salix::g_project_root_path==before);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): s.log().find("Editor project selection rejected")!=std::string::npos.
    TEST_CASE("Editor rejects missing or runtime Realm without falling back to old path") {
        for(bool missing:{false,true}) {
            StartupFixture s;
            const auto before=Salix::g_project_root_path;
            const auto path=std::filesystem::path("Assets/Realms/start.yaml");
            if(missing) REQUIRE(std::filesystem::remove(path));
            else {std::ofstream out(path);out<<R"({"value0":{"entities":[]}})";}
            s.enter();
            CHECK(s.log().find("Editor project selection rejected")!=std::string::npos);
            CHECK(s.f.state.get_context_for_testing()==nullptr);
            CHECK(s.renderer.creates==0);
            CHECK(s.f.engine.get_mode()==EngineMode::None);
            CHECK(Salix::g_project_root_path==before);
        }
    }
}


#include <Editor/panels/RealmPortalPanel.h>
#include <Editor/panels/RealmDesignerPanel.h>
TEST_SUITE("CRI077d1a") {
    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): f.startup.renderer.begins==1.
    TEST_CASE("EditorState keeps Designer and GUI running when explicit planar Portal has no native context") {
        FrameFixture f("Planar2D");
        f.frame();
        REQUIRE(f.context()->project_config.rendering_settings.intent==Salix::ProjectRenderingIntent::Planar2D);
        REQUIRE(f.context()->preview_realm);
        auto* live=f.context()->preview_realm->get_entity_by_id(EditorCri::id(11));
        REQUIRE(live);
        REQUIRE(f.context()->active_realm==f.context()->preview_realm.get());
        auto* portal=dynamic_cast<Salix::RealmPortalPanel*>(
            f.startup.f.state.get_panel_for_testing("Realm Portal Panel"));
        REQUIRE(portal);
        REQUIRE(portal->get_framebuffer_id()!=0);
        REQUIRE(portal->get_visibility());
        REQUIRE(f.startup.renderer.get_sdl_gl_context()==nullptr);
        f.startup.f.state.render(&f.startup.renderer);
        CHECK_FALSE(portal->has_planar_frame_for_testing());
        CHECK(f.startup.renderer.begins==1);
        CHECK(f.startup.renderer.ends==1);
        CHECK(f.startup.renderer.clears==2);
        CHECK(f.startup.renderer.depth_clears==1);
        CHECK(f.startup.f.gui.renders==1);
        CHECK(f.startup.f.gui.platforms==1);
        CHECK(f.context()->preview_realm->get_entity_by_id(EditorCri::id(11))==live);
        CHECK(f.context()->project_config.rendering_settings.pixels_per_unit==80);
    }
}


TEST_SUITE("CRI077d3") {
    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (CHECK_FALSE): camera->is_planar_authoring_mode().
    TEST_CASE("Editor startup opts explicit Planar2D into independent XY authoring mode") {
        SUBCASE("Planar2D") {
            StartupFixture s;s.enter();
            auto* ctx=s.f.state.get_context_for_testing();REQUIRE(ctx);REQUIRE(ctx->editor_camera);
            auto* camera=ctx->editor_camera;
            REQUIRE(camera->is_planar_authoring_mode());
            CHECK(camera->get_projection_mode()==Salix::ProjectionMode::Orthographic);
            CHECK(camera->get_transform()->get_position().x==doctest::Approx(4));
            CHECK(camera->get_transform()->get_position().y==doctest::Approx(3));
            s.f.state.choose_projection_for_testing(false);
            CHECK_FALSE(camera->is_planar_authoring_mode());
            CHECK(camera->get_projection_mode()==Salix::ProjectionMode::Perspective);
            s.f.state.choose_projection_for_testing(true);
            CHECK(camera->is_planar_authoring_mode());
            CHECK(ctx->project_config.rendering_settings.pixels_per_unit==80);
        }
        SUBCASE("Spatial") {
            StartupFixture s("Spatial");s.enter();
            auto* ctx=s.f.state.get_context_for_testing();REQUIRE(ctx);REQUIRE(ctx->editor_camera);
            CHECK_FALSE(ctx->editor_camera->is_planar_authoring_mode());
            CHECK(ctx->editor_camera->get_projection_mode()==Salix::ProjectionMode::Perspective);
            s.f.state.choose_projection_for_testing(true);
            CHECK_FALSE(ctx->editor_camera->is_planar_authoring_mode());
        }
        SUBCASE("Legacy") {
            StartupFixture s("Legacy");s.enter();
            auto* ctx=s.f.state.get_context_for_testing();REQUIRE(ctx);REQUIRE(ctx->editor_camera);
            CHECK_FALSE(ctx->editor_camera->is_planar_authoring_mode());
            CHECK(ctx->editor_camera->get_projection_mode()==Salix::ProjectionMode::Perspective);
        }
    }
}


#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/BoxCollider.h>
namespace {
    const char* cri077f1_source=R"yaml(Settings: {name: Saved Ghost}
Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21, position: {x: 0, y: 0, z: 10}}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic, orthographic_size: 7.2}}}
  - {id: 12, name: Ghost, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}}}
)yaml";
    void cri077f1_write_source() {
        std::ofstream out("Assets/Realms/start.yaml",std::ios::binary|std::ios::trunc);
        out<<cri077f1_source;out.close();REQUIRE(out.good());
    }
}
TEST_SUITE("CRI077f1") {
    using namespace EditorCri;
    // QA-006 teaching: Runtime export/draft stages the appropriate saved authored input and destination; runtime export requires valid explicit Planar2D and clean saved work. Rejection must not silently alter authored sources or switch workspace.
    // Observable (CHECK_FALSE): ctx->editor_realm_manager->is_dirty().
    TEST_CASE("Explicit Editor export publishes saved Realm after frame synchronization without changing session") {
        FrameFixture f;
        cri077f1_write_source();
        // Re-load fixture source before first frame to model a clean session.
        f.context()->editor_realm_manager->load_realm_from_file("Assets/Realms/start.yaml");
        f.context()->realm_is_dirty=true;
        f.frame();
        auto* ctx=f.context();auto& state=f.startup.f.state;
        auto* preview=ctx->preview_realm.get();
        auto* ghost=preview->get_entity_by_id(id(12));REQUIRE(ghost);
        const auto* snapshot=ctx->editor_realm_manager->get_snapshot();
        const auto descriptor=read_text("fixture.salixproj");
        const auto source=read_text("Assets/Realms/start.yaml");
        const auto root=Salix::g_project_root_path,cwd=std::filesystem::current_path();
        auto* camera=ctx->main_camera;
        // Mutable launcher selection is not the source of this operation.
        f.startup.f.projects.set_project_to_load((cwd/"other.salixproj").string());
        state.request_runtime_export_for_testing("Ghost runtime.json");
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Ghost runtime.json"));
        f.frame();
        INFO(state.runtime_export_status_for_testing());
        REQUIRE(state.runtime_export_status_for_testing().find("Published:")==0);
        REQUIRE(std::filesystem::is_regular_file("Assets/Realms/Ghost runtime.json"));
        CHECK(read_text("Assets/Realms/start.yaml")==source);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(ctx->preview_realm.get()==preview);CHECK(ctx->active_realm==preview);
        CHECK(preview->get_entity_by_id(id(12))==ghost);CHECK(ctx->main_camera==camera);
        CHECK(ctx->editor_realm_manager->get_snapshot()==snapshot);
        CHECK_FALSE(ctx->editor_realm_manager->is_dirty());
        CHECK(ctx->project_config.project_data.starting_realm=="Start");
        CHECK(Salix::g_project_root_path==root);CHECK(std::filesystem::current_path()==cwd);
        CHECK(f.startup.f.engine.get_mode()==EngineMode::Editor);
        InitContext load{};
        auto runtime=Realm::load_from_file("Assets/Realms/Ghost runtime.json",load);
        REQUIRE(runtime);CHECK(runtime->get_main_camera_entity_id()==id(11));
        auto* loaded=runtime->get_entity_by_id(id(12));REQUIRE(loaded);
        CHECK(loaded->get_transform()->get_scale().x==-2);
        const auto original=read_text("Assets/Realms/Ghost runtime.json");
        state.request_runtime_export_for_testing("Ghost runtime.json");f.frame();
        CHECK(state.runtime_export_status_for_testing().find("Export rejected:")==0);
        CHECK(read_text("Assets/Realms/Ghost runtime.json")==original);
    }

    // QA-006 teaching: Runtime export/draft stages the appropriate saved authored input and destination; runtime export requires valid explicit Planar2D and clean saved work. Rejection must not silently alter authored sources or switch workspace.
    // Observable (CHECK): state.runtime_export_status_for_testing().find("unsaved or pending edits")!=std::string::npos.
    TEST_CASE("Export refuses deferred unsaved changes and leaves authored source untouched") {
        FrameFixture f;cri077f1_write_source();
        auto* ctx=f.context();auto& state=f.startup.f.state;
        ctx->editor_realm_manager->load_realm_from_file("Assets/Realms/start.yaml");
        ctx->realm_is_dirty=true;f.frame();
        const auto source=read_text("Assets/Realms/start.yaml");
        state.request_runtime_export_for_testing("Dirty.json");
        ctx->add_deferred_command([ctx] {
            ctx->editor_realm_manager->get_archetype(id(12))->name="Unsaved";
        });
        f.frame();
        CHECK(state.runtime_export_status_for_testing().find("unsaved or pending edits")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Dirty.json"));
        CHECK(ctx->editor_realm_manager->is_dirty());
        CHECK(ctx->editor_realm_manager->get_archetype(id(12))->name=="Unsaved");
        CHECK(read_text("Assets/Realms/start.yaml")==source);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): state.runtime_export_status_for_testing().find("no active")!=std::string::npos.
    TEST_CASE("Export rejects unentered and exited sessions, nonplanar settings and path input") {
        SUBCASE("unentered") {
            EditorState state;state.request_runtime_export_for_testing("Never.json");
            CHECK(state.runtime_export_status_for_testing().find("no active")!=std::string::npos);
        }
        SUBCASE("exited") {
            StartupFixture s;s.enter();s.f.state.on_exit();
            s.f.state.request_runtime_export_for_testing("Never.json");
            CHECK(s.f.state.runtime_export_status_for_testing().find("no active")!=std::string::npos);
            CHECK_FALSE(std::filesystem::exists("Assets/Realms/Never.json"));
        }
        SUBCASE("Spatial") {
            FrameFixture f("Spatial");
            f.startup.f.state.request_runtime_export_for_testing("Never.json");f.frame();
            CHECK(f.startup.f.state.runtime_export_status_for_testing().find("Planar2D")!=std::string::npos);
            CHECK_FALSE(std::filesystem::exists("Assets/Realms/Never.json"));
        }
        SUBCASE("filename only") {
            FrameFixture f;
            f.startup.f.state.request_runtime_export_for_testing("../Never.json");f.frame();
            CHECK(f.startup.f.state.runtime_export_status_for_testing().find("filename only")!=std::string::npos);
            CHECK_FALSE(std::filesystem::exists("Assets/Never.json"));
        }
    }

    // QA-006 teaching: Runtime export/draft stages the appropriate saved authored input and destination; runtime export requires valid explicit Planar2D and clean saved work. Rejection must not silently alter authored sources or switch workspace.
    // Observable (CHECK): state.runtime_export_status_for_testing().find("Export rejected:")==0.
    TEST_CASE("Invalid saved Realm is rejected through Editor export without producing a runtime artifact") {
        FrameFixture f;auto& state=f.startup.f.state;
        state.request_runtime_export_for_testing("Invalid.json");f.frame();
        INFO(state.runtime_export_status_for_testing());
        CHECK(state.runtime_export_status_for_testing().find("Export rejected:")==0);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Invalid.json"));
        CHECK(read_text("Assets/Realms/start.yaml")=="Entities: [{name: Startup, id: 11}]");
    }
}


TEST_SUITE("CRI077i_Layout") {
    using namespace EditorCri;
    // QA-006 teaching: Personal layout/preferences and project selection are distinct from authored Realm data. Picker actions are validated before replacing a project; cancellation or failed publication must leave current work.
    // Observable (CHECK): tree->DockId!=0.
    TEST_CASE("Initial captured layout docks all four workflow panels") {
        FrameFixture f;f.frame();f.frame();
        auto* tree=ImGui::FindWindowByName("World Tree");
        auto* mirror=ImGui::FindWindowByName("Scrying Mirror");
        auto* designer=ImGui::FindWindowByName("Realm Designer");
        auto* portal=ImGui::FindWindowByName("Realm Portal");
        REQUIRE(tree);REQUIRE(mirror);REQUIRE(designer);REQUIRE(portal);
        CHECK(tree->DockId!=0);CHECK(mirror->DockId!=0);CHECK(designer->DockId!=0);
        CHECK(tree->DockId!=mirror->DockId);CHECK(tree->DockId!=designer->DockId);
        CHECK(mirror->DockId!=designer->DockId);CHECK(designer->DockId==portal->DockId);
        CHECK(f.startup.f.state.layout_status_for_testing().find("initial captured")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("fixture.salixproj.editor-layout"));
        REQUIRE(designer->DockNode);
        CHECK(designer->DockNode->IsCentralNode());
    }

    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK_FALSE): ctx->editor_realm_manager->is_dirty().
    TEST_CASE("Explicit project save restores visibility and docking without touching authored state") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;
        auto* ctx=f.context();
        auto* designer=state.get_panel_for_testing("Realm Designer");
        auto* portal=state.get_panel_for_testing("Realm Portal");
        REQUIRE(designer);REQUIRE(portal);
        const auto source=read_text("Assets/Realms/start.yaml"),descriptor=read_text("fixture.salixproj");
        const auto* snapshot=ctx->editor_realm_manager->get_snapshot();
        auto* preview=ctx->preview_realm.get();
        designer->set_visibility(false);
        state.request_layout_for_testing(true,false);f.frame();
        INFO(state.layout_status_for_testing());
        REQUIRE(state.layout_status_for_testing().find("Saved layout:")==0);
        const auto file="fixture.salixproj.editor-layout";
        REQUIRE(std::filesystem::is_regular_file(file));
        CHECK(read_text(file).find("SALIX_EDITOR_LAYOUT_V1")==0);
        designer->set_visibility(true);portal->set_visibility(false);
        state.request_layout_for_testing(false,false);f.frame();f.frame();
        CHECK_FALSE(designer->get_visibility());CHECK(portal->get_visibility());
        CHECK(read_text("Assets/Realms/start.yaml")==source);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(ctx->editor_realm_manager->get_snapshot()==snapshot);
        CHECK(ctx->preview_realm.get()==preview);
        CHECK_FALSE(ctx->editor_realm_manager->is_dirty());
        state.request_layout_for_testing(true,false);f.frame();
        CHECK(state.layout_status_for_testing().find("Saved layout:")==0);
    }

    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK): read_text("fixture.salixproj.editor-layout")==project.
    TEST_CASE("Personal default is independent of project save and corrupt restore leaves live layout unchanged") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;
        auto* tree=state.get_panel_for_testing("World Tree Panel");REQUIRE(tree);
        tree->set_visibility(false);
        state.request_layout_for_testing(true,true);f.frame();
        REQUIRE(std::filesystem::is_regular_file("test-default.layout"));
        CHECK_FALSE(std::filesystem::exists("fixture.salixproj.editor-layout"));
        tree->set_visibility(true);
        state.request_layout_for_testing(true,false);f.frame();
        const auto project=read_text("fixture.salixproj.editor-layout");
        state.request_layout_for_testing(false,true);f.frame();f.frame();
        CHECK_FALSE(tree->get_visibility());
        CHECK(read_text("fixture.salixproj.editor-layout")==project);
        // read_text reads bytes. Explicit binary fixture writes avoid the
        // Windows CRT translating LF to CRLF before the preservation check.
        // Reject both encodings without changing a single original byte.
        for (const std::string malformed : {"SALIX_EDITOR_LAYOUT_V1\n999999\n",
                                           "SALIX_EDITOR_LAYOUT_V1\r\n999999\r\n"}) {
            std::ofstream out("fixture.salixproj.editor-layout",std::ios::binary|std::ios::trunc);
            out.write(malformed.data(),static_cast<std::streamsize>(malformed.size()));
            out.close();
            REQUIRE(out.good());
            REQUIRE(read_text("fixture.salixproj.editor-layout")==malformed);
            state.request_layout_for_testing(false,false);f.frame();
            CHECK(state.layout_status_for_testing().find("Restore rejected:")==0);
            CHECK_FALSE(tree->get_visibility());
            CHECK(read_text("fixture.salixproj.editor-layout")==malformed);
        }
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): window->DockId==0.
    TEST_CASE("Saved project arrangement wins over default in a fresh Editor context") {
        std::string project,defaults;
        {
            FrameFixture f;f.frame();f.frame();
            auto& state=f.startup.f.state;
            auto* tree=state.get_panel_for_testing("World Tree Panel");REQUIRE(tree);
            tree->set_visibility(false);
            state.request_layout_for_testing(true,true);f.frame();
            REQUIRE(state.layout_status_for_testing().find("Saved layout:")==0);
            defaults=read_text("test-default.layout");
            tree->set_visibility(true);
            auto* mirror=state.get_panel_for_testing("Scrying Mirror Panel");REQUIRE(mirror);
            mirror->set_visibility(false);
            f.gui.frame([&] {
                ImGui::DockBuilderDockWindow("World Tree",0);
                auto* window=ImGui::FindWindowByName("World Tree");REQUIRE(window);
                ImGui::SetWindowPos(window,ImVec2(100,90),ImGuiCond_Always);
                ImGui::SetWindowSize(window,ImVec2(320,300),ImGuiCond_Always);
                state.update(.016f);
            });
            auto* window=ImGui::FindWindowByName("World Tree");REQUIRE(window);
            CHECK(window->DockId==0);
            // Compare the actual captured size/position (ImGui may constrain
            // the originally requested geometry) against the reopened window.
            const auto position=window->Pos;const auto size=window->SizeFull;
            state.request_layout_for_testing(true,false);f.frame();
            REQUIRE(state.layout_status_for_testing().find("Saved layout:")==0);
            project=read_text("fixture.salixproj.editor-layout");
            CHECK(window->Pos.x==doctest::Approx(position.x));
            CHECK(window->SizeFull.x==doctest::Approx(size.x));
        }
        {
            FrameFixture f;
            {std::ofstream out("test-default.layout",std::ios::binary);out<<defaults;}
            {std::ofstream out("fixture.salixproj.editor-layout",std::ios::binary);out<<project;}
            f.frame();f.frame();
            auto& state=f.startup.f.state;
            CHECK(state.layout_status_for_testing()=="Restored project layout.");
            auto* tree=state.get_panel_for_testing("World Tree Panel");REQUIRE(tree);CHECK(tree->get_visibility());
            auto* mirror=state.get_panel_for_testing("Scrying Mirror Panel");REQUIRE(mirror);CHECK_FALSE(mirror->get_visibility());
            auto* window=ImGui::FindWindowByName("World Tree");REQUIRE(window);
            CHECK(window->DockId==0);
            CHECK(window->Pos.x==doctest::Approx(100).epsilon(.02));
            CHECK(window->Pos.y==doctest::Approx(90).epsilon(.02));
            CHECK(window->SizeFull.x==doctest::Approx(320).epsilon(.02));
            CHECK(window->SizeFull.y==doctest::Approx(300).epsilon(.02));
        }
        {
            FrameFixture f;
            {std::ofstream out("test-default.layout",std::ios::binary);out<<defaults;}
            {std::ofstream out("fixture.salixproj.editor-layout",std::ios::binary);out<<"corrupt";}
            f.frame();f.frame();
            auto& state=f.startup.f.state;
            CHECK(state.layout_status_for_testing()=="Restored personal default layout.");
            auto* tree=state.get_panel_for_testing("World Tree Panel");REQUIRE(tree);CHECK_FALSE(tree->get_visibility());
            auto* mirror=state.get_panel_for_testing("Scrying Mirror Panel");REQUIRE(mirror);CHECK(mirror->get_visibility());
            CHECK(read_text("fixture.salixproj.editor-layout")=="corrupt");
        }
    }
}

#include <Editor/management/RealmLoader.h>
TEST_SUITE("CRI077h2_DraftMenu") {
    using namespace EditorCri;
    // QA-006 teaching: Runtime export/draft stages the appropriate saved authored input and destination; runtime export requires valid explicit Planar2D and clean saved work. Rejection must not silently alter authored sources or switch workspace.
    // Observable (CHECK_FALSE): state.authored_draft_window_for_testing().
    TEST_CASE("File menu opens the authored draft window without requesting a write") {
        StateMenuActionFixture f;
        auto& state=f.startup.f.state;
        CHECK_FALSE(state.authored_draft_window_for_testing());
        f.open("File");
        f.activate("Save Realm as Draft...");
        CHECK(state.authored_draft_window_for_testing());
        CHECK(state.authored_draft_status_for_testing().empty());
        CHECK(std::filesystem::exists("Assets/Realms/start.yaml"));
    }

    // QA-006 teaching: Runtime export/draft stages the appropriate saved authored input and destination; runtime export requires valid explicit Planar2D and clean saved work. Rejection must not silently alter authored sources or switch workspace.
    // Observable (CHECK): parsed.document->name=="Edited Ghost".
    TEST_CASE("Draft captures same-frame authored edits and preserves the active session") {
        FrameFixture f;
        cri077f1_write_source();
        auto* ctx=f.context();auto& state=f.startup.f.state;
        auto* manager=ctx->editor_realm_manager.get();
        manager->load_realm_from_file("Assets/Realms/start.yaml");
        ctx->realm_is_dirty=true;f.frame();
        REQUIRE(manager->get_archetype(id(12)));
        REQUIRE(manager->get_snapshot());
        const auto* snapshot=manager->get_snapshot();
        const auto source=read_text("Assets/Realms/start.yaml");
        const auto descriptor=read_text("fixture.salixproj");
        auto* preview=ctx->preview_realm.get();
        auto* camera=ctx->main_camera;
        const auto selection=ctx->selected_entity_id;
        const auto root=Salix::g_project_root_path,cwd=std::filesystem::current_path();
        // The draft destination must not follow the mutable launcher selection.
        f.startup.f.projects.set_project_to_load((cwd/"other.salixproj").string());
        state.request_authored_draft_for_testing("Ghost draft.yaml","Edited Ghost");
        state.request_authored_draft_for_testing("Ignored.yaml","Ignored");
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Ghost draft.yaml"));
        ctx->add_deferred_command([manager] {
            manager->get_archetype(id(12))->name="Same-frame Ghost";
        });
        f.frame();
        INFO(state.authored_draft_status_for_testing());
        REQUIRE(state.authored_draft_status_for_testing().find("Draft saved:")==0);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Ignored.yaml"));
        auto parsed=read_authored_realm_for_conversion("Assets/Realms/Ghost draft.yaml");
        REQUIRE(parsed.document);
        CHECK(parsed.document->name=="Edited Ghost");
        REQUIRE(parsed.document->entities.size()==2);
        CHECK(parsed.document->entities[1].name=="Same-frame Ghost");
        CHECK(parsed.document->entities[1].id==id(12));
        CHECK(manager->get_snapshot()==snapshot);
        CHECK(manager->is_dirty());
        CHECK(ctx->preview_realm.get()==preview);CHECK(ctx->active_realm==preview);
        CHECK(ctx->main_camera==camera);CHECK(ctx->selected_entity_id==selection);
        CHECK(ctx->project_config.project_data.starting_realm=="Start");
        CHECK(read_text("Assets/Realms/start.yaml")==source);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(Salix::g_project_root_path==root);CHECK(std::filesystem::current_path()==cwd);
        const auto saved=read_text("Assets/Realms/Ghost draft.yaml");
        state.request_authored_draft_for_testing("Ghost draft.yaml","Do not replace");
        f.frame();
        CHECK(state.authored_draft_status_for_testing().find("Draft rejected:")==0);
        CHECK(read_text("Assets/Realms/Ghost draft.yaml")==saved);
    }

    // QA-006 teaching: Runtime export/draft stages the appropriate saved authored input and destination; runtime export requires valid explicit Planar2D and clean saved work. Rejection must not silently alter authored sources or switch workspace.
    // Observable (CHECK): state.authored_draft_status_for_testing().find("filename only")!=std::string::npos.
    TEST_CASE("Draft rejects invalid requests and next-frame edits then permits explicit recovery") {
        FrameFixture f("Spatial");
        cri077f1_write_source();
        auto* ctx=f.context();auto& state=f.startup.f.state;
        auto* manager=ctx->editor_realm_manager.get();
        manager->load_realm_from_file("Assets/Realms/start.yaml");
        ctx->realm_is_dirty=true;f.frame();
        const auto source=read_text("Assets/Realms/start.yaml");
        state.request_authored_draft_for_testing("../Escape.yaml","Escape");f.frame();
        CHECK(state.authored_draft_status_for_testing().find("filename only")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Escape.yaml"));
        state.request_authored_draft_for_testing("Blank.yaml","   ");f.frame();
        CHECK(state.authored_draft_status_for_testing().find("nonempty Realm name")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Blank.yaml"));
        state.request_authored_draft_for_testing("Wrong.json","Wrong");f.frame();
        // Native Realm draft support widened the valid extensions; JSON must
        // still be rejected, with the complete current contract in the error.
        CHECK(state.authored_draft_status_for_testing().find("Draft rejected:")==0);
        CHECK(state.authored_draft_status_for_testing().find(
            ".yaml/.yml or native .realmy/.rlmy/.realm/.rlm")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Wrong.json"));
        state.request_authored_draft_for_testing("Later.yml","Later");
        ctx->add_deferred_command([ctx] {
            ctx->add_deferred_command([ctx] {
                ctx->editor_realm_manager->get_archetype(id(12))->name="Next-frame Ghost";
            });
        });
        f.frame();
        CHECK(state.authored_draft_status_for_testing().find("pending edits")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Later.yml"));
        f.frame();
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Later.yml"));
        state.request_authored_draft_for_testing("Later.yml","Later");f.frame();
        INFO(state.authored_draft_status_for_testing());
        REQUIRE(state.authored_draft_status_for_testing().find("Draft saved:")==0);
        auto parsed=read_authored_realm_for_conversion("Assets/Realms/Later.yml");
        REQUIRE(parsed.document);REQUIRE(parsed.document->entities.size()==2);
        CHECK(parsed.document->entities[1].name=="Next-frame Ghost");
        CHECK(read_text("Assets/Realms/start.yaml")==source);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): unentered.authored_draft_status_for_testing().find("no active")!=std::string::npos.
    TEST_CASE("Draft requires an entered session and cancels pending work on exit") {
        EditorState unentered;
        unentered.request_authored_draft_for_testing("Never.yaml","Never");
        CHECK(unentered.authored_draft_status_for_testing().find("no active")!=std::string::npos);
        FrameFixture f;
        auto& state=f.startup.f.state;
        state.request_authored_draft_for_testing("Never.yaml","Never");
        state.on_exit();
        CHECK_FALSE(state.authored_draft_window_for_testing());
        state.request_authored_draft_for_testing("After.yaml","After");
        CHECK(state.authored_draft_status_for_testing().find("no active")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Never.yaml"));
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/After.yaml"));
    }
}

#include <Editor/panels/ScryingMirrorPanel.h>
TEST_SUITE("CRI077h3b1_RealmScope") {
    using namespace EditorCri;
    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): ctx->selected_entity_id.is_valid().
    TEST_CASE("Editor exit expires document scope and clears selection without destroying authored data") {
        FrameFixture f;f.frame();
        auto* ctx=f.context();auto& state=f.startup.f.state;
        auto* manager=ctx->editor_realm_manager.get();
        auto* mirror=dynamic_cast<ScryingMirrorPanel*>(state.get_panel_for_testing("Scrying Mirror Panel"));
        REQUIRE(mirror);
        auto scope=ctx->realm_edit_token();
        ctx->selected_entity_id=id(11);
        ctx->selected_entity=ctx->preview_realm->get_entity_by_id(id(11));
        REQUIRE(ctx->selected_entity);
        EntitySelectedEvent selection(id(11),ctx->selected_entity);
        mirror->on_event(selection);
        CHECK(mirror->get_selected_entity_id_for_testing()==id(11));
        int executed=0;
        ctx->add_deferred_command([&]{++executed;});
        REQUIRE(ctx->deferred_commands.size()==1);
        state.on_exit();
        CHECK(scope.expired());
        CHECK_FALSE(ctx->selected_entity_id.is_valid());CHECK(ctx->selected_entity==nullptr);
        CHECK_FALSE(mirror->get_selected_entity_id_for_testing().is_valid());
        ctx->deferred_commands[0]();
        CHECK(executed==0);
        CHECK(ctx->editor_realm_manager.get()==manager);
        REQUIRE(manager->get_archetype(id(11)));
        CHECK(manager->get_archetype(id(11))->name=="Startup");
    }
}

#include <Editor/management/EditorRealmWorkspace.h>
#include <Editor/panels/WorldTreePanel.h>
TEST_SUITE("CRI077h3b2_RealmBinding") {
    using namespace EditorCri;
    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): second->is_dirty().
    TEST_CASE("Frame boundary switches authored managers and live preview while retaining unsaved edits") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* workspace=state.realm_workspace_for_testing();REQUIRE(workspace);
        auto* first=workspace->active_document();REQUIRE(first);
        auto* original=ctx->editor_realm_manager.get();
        const auto* snapshot=original->get_snapshot();REQUIRE(snapshot);
        const auto source=std::filesystem::absolute("Assets/Realms/start.yaml");
        const auto other=std::filesystem::absolute("Assets/Realms/Other.yaml");
        const auto descriptor=read_text("fixture.salixproj");
        const auto original_bytes=read_text(source.string());
        {std::ofstream out(other,std::ios::binary);out<<cri077f1_source;out.close();REQUIRE(out.good());}
        auto* mirror=dynamic_cast<ScryingMirrorPanel*>(state.get_panel_for_testing("Scrying Mirror Panel"));
        REQUIRE(mirror);
        ctx->selected_entity_id=id(11);
        ctx->selected_entity=ctx->preview_realm->get_entity_by_id(id(11));
        REQUIRE(ctx->selected_entity);
        EntitySelectedEvent e(id(11),ctx->selected_entity);mirror->on_event(e);
        auto token=ctx->realm_edit_token();
        ctx->add_deferred_command([ctx]{ctx->editor_realm_manager->get_archetype(id(11))->name="Unsaved A";});
        state.request_realm_open_for_testing(other.string());
        CHECK(ctx->editor_realm_manager.get()==original);
        f.frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        CHECK(token.expired());CHECK(workspace->size()==2);
        CHECK(first->is_dirty());CHECK(first->manager().get_snapshot()==snapshot);
        CHECK(first->manager().get_archetype(id(11))->name=="Unsaved A");
        auto* second=workspace->active_document();REQUIRE(second);
        auto* second_manager=ctx->editor_realm_manager.get();
        CHECK(second_manager!=original);CHECK(&second->manager()==second_manager);
        CHECK_FALSE(second->is_dirty());
        REQUIRE(ctx->preview_realm->get_entity_by_id(id(12)));
        CHECK(ctx->preview_realm->get_entity_by_id(id(12))->get_name()=="Ghost");
        CHECK(ctx->active_realm==ctx->preview_realm.get());
        REQUIRE(ctx->main_camera);
        auto* live_camera_owner=ctx->preview_realm->get_entity_by_id(id(11));
        REQUIRE(live_camera_owner);
        CHECK(ctx->main_camera==live_camera_owner->get_element<Camera>());
        CHECK(f.startup.renderer.camera==ctx->editor_camera);
        CHECK_FALSE(ctx->selected_entity_id.is_valid());CHECK(ctx->selected_entity==nullptr);
        CHECK_FALSE(mirror->get_selected_entity_id_for_testing().is_valid());
        state.request_runtime_export_for_testing("Active.json");f.frame();
        INFO(state.runtime_export_status_for_testing());
        REQUIRE(state.runtime_export_status_for_testing().find("Published:")==0);
        auto runtime=Realm::load_from_file("Assets/Realms/Active.json",InitContext{});
        REQUIRE(runtime);REQUIRE(runtime->get_entity_by_id(id(12)));
        auto* tree=dynamic_cast<WorldTreePanel*>(state.get_panel_for_testing("World Tree Panel"));
        REQUIRE(tree);
        tree->rename_entity_for_testing(id(12),"Unsaved B");
        CHECK(second->is_dirty());
        state.request_realm_activate_for_testing(first->id());f.frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        CHECK(ctx->editor_realm_manager.get()==original);CHECK(original->get_snapshot()==snapshot);
        REQUIRE(ctx->preview_realm->get_entity_by_id(id(11)));
        CHECK(ctx->preview_realm->get_entity_by_id(id(11))->get_name()=="Unsaved A");
        CHECK(ctx->main_camera==nullptr);CHECK(second->is_dirty());
        state.request_realm_open_for_testing(other.string());f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        CHECK(ctx->editor_realm_manager.get()==second_manager);
        REQUIRE(ctx->preview_realm->get_entity_by_id(id(12)));
        CHECK(ctx->preview_realm->get_entity_by_id(id(12))->get_name()=="Unsaved B");
        CHECK(first->is_dirty());CHECK(second->is_dirty());
        CHECK(read_text("fixture.salixproj")==descriptor);CHECK(read_text(source.string())==original_bytes);
        CHECK(read_text(other.string())==cri077f1_source);
        CHECK(ctx->project_config.project_data.starting_realm=="Start");
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): state.realm_open_status_for_testing().find("Open rejected:")==0.
    TEST_CASE("Malformed and unsupported open preserve the original activation and preview") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* workspace=state.realm_workspace_for_testing();REQUIRE(workspace);
        auto* manager=ctx->editor_realm_manager.get();auto* preview=ctx->preview_realm.get();
        auto token=ctx->realm_edit_token();
        manager->get_archetype(id(11))->name="Retain edits";
        const auto bad=std::filesystem::absolute("Assets/Realms/Bad.yaml");
        const auto custom=std::filesystem::absolute("Assets/Realms/Custom.yaml");
        {std::ofstream out(bad);out<<"Entities: [";}
        {std::ofstream out(custom);out<<"Entities: [{id: 11, name: Custom, elements: {CustomElement: {id: 21}}}]";}
        for (const auto& path : {bad,custom}) {
            state.request_realm_open_for_testing(path.string());f.frame();
            INFO(state.realm_open_status_for_testing());
            CHECK(state.realm_open_status_for_testing().find("Open rejected:")==0);
            CHECK(workspace->size()==1);CHECK(ctx->editor_realm_manager.get()==manager);
            CHECK(ctx->preview_realm.get()==preview);CHECK_FALSE(token.expired());
            CHECK(manager->get_archetype(id(11))->name=="Retain edits");
            CHECK(workspace->active_document()->is_dirty());
        }
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): workspace->active_document()->is_dirty().
    TEST_CASE("Pending next-frame edit rejects switch without dropping commands; retry retains edit") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* workspace=state.realm_workspace_for_testing();REQUIRE(workspace);
        const auto other=std::filesystem::absolute("Assets/Realms/Empty.yaml");
        {std::ofstream out(other);out<<"Settings: {name: Empty}\nEntities: []\n";}
        auto* first=workspace->active_document();
        ctx->add_deferred_command([ctx]{
            ctx->add_deferred_command([ctx]{ctx->editor_realm_manager->get_archetype(id(11))->name="Next frame";});
        });
        state.request_realm_open_for_testing(other.string());f.frame();
        CHECK(state.realm_open_status_for_testing().find("pending edits")!=std::string::npos);
        CHECK(workspace->size()==1);CHECK(ctx->deferred_commands.size()==1);
        f.frame();
        CHECK(ctx->editor_realm_manager->get_archetype(id(11))->name=="Next frame");
        state.request_realm_open_for_testing(other.string());f.frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        CHECK(workspace->size()==2);CHECK(first->is_dirty());
        CHECK(ctx->editor_realm_manager->get_realm_size()==0);
        CHECK(ctx->preview_realm->get_entities().empty());
        CHECK_FALSE(workspace->active_document()->is_dirty());
        auto token=ctx->realm_edit_token();
        state.request_realm_open_for_testing(other.string());f.frame();
        CHECK(state.realm_open_status_for_testing()=="Realm already active.");
        CHECK_FALSE(token.expired());CHECK(workspace->size()==2);
        const auto empty_id=workspace->active_document()->id();
        std::filesystem::remove(other);
        state.request_realm_activate_for_testing(first->id());f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        REQUIRE(ctx->preview_realm->get_entity_by_id(id(11)));
        CHECK(ctx->preview_realm->get_entity_by_id(id(11))->get_name()=="Next frame");
        state.request_realm_activate_for_testing(empty_id);f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        CHECK(ctx->preview_realm->get_entities().empty());
        CHECK_FALSE(workspace->active_document()->source_matches_disk());
        CHECK_FALSE(workspace->active_document()->is_dirty());
        state.request_runtime_export_for_testing("Missing source.json");f.frame();
        CHECK(state.runtime_export_status_for_testing().find("saved source changed")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Missing source.json"));
        state.request_realm_activate_for_testing(9999);f.frame();
        CHECK(state.realm_open_status_for_testing().find("unknown Realm document ID")!=std::string::npos);
        CHECK(workspace->active_document()->id()==empty_id);
    }
}

TEST_SUITE("CRI077h3c1_SaveFrame") {
    using namespace EditorCri;
    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK_FALSE): doc->is_dirty().
    TEST_CASE("Save captures same-frame edit and rebinds Save As without replacing live preview") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* doc=w->active_document();REQUIRE(doc);
        auto* manager=ctx->editor_realm_manager.get();
        auto* preview=ctx->preview_realm.get();
        auto token=ctx->realm_edit_token();
        const auto descriptor=read_text("fixture.salixproj");
        auto* tree=dynamic_cast<WorldTreePanel*>(state.get_panel_for_testing("World Tree Panel"));
        REQUIRE(tree);
        ctx->add_deferred_command([tree]{tree->rename_entity_for_testing(id(11),"Saved edit");});
        state.request_realm_save_for_testing();f.frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(state.realm_save_status_for_testing().find("Saved Realm:")==0);
        CHECK_FALSE(doc->is_dirty());CHECK_FALSE(manager->is_dirty());
        CHECK(doc->source_matches_disk());
        CHECK(read_text("Assets/Realms/start.yaml").find("Saved edit")!=std::string::npos);
        CHECK(ctx->preview_realm.get()==preview);CHECK(ctx->editor_realm_manager.get()==manager);
        CHECK_FALSE(token.expired());
        const auto saved=read_text("Assets/Realms/start.yaml");
        tree->rename_entity_for_testing(id(11),"New copy");
        const auto copy=std::filesystem::absolute("Assets/Realms/Copy.yaml");
        state.request_realm_save_for_testing(copy.string());f.frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(state.realm_save_status_for_testing().find("Saved Realm:")==0);
        CHECK_FALSE(doc->is_dirty());CHECK_FALSE(manager->is_dirty());
        CHECK(std::filesystem::equivalent(doc->source_path(),copy));
        CHECK(read_text("Assets/Realms/start.yaml")==saved);
        CHECK(read_text(copy.string()).find("New copy")!=std::string::npos);
        CHECK(ctx->preview_realm.get()==preview);CHECK(ctx->editor_realm_manager.get()==manager);
        CHECK_FALSE(token.expired());CHECK(w->size()==1);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(ctx->project_config.project_data.starting_realm=="Start");
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): doc->is_dirty().
    TEST_CASE("Queued next-frame edits prevent save; explicit retry captures them") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* doc=w->active_document();REQUIRE(doc);
        const auto original=doc->source_bytes();
        ctx->add_deferred_command([ctx]{
            ctx->add_deferred_command([ctx]{ctx->editor_realm_manager->get_archetype(id(11))->name="Queued save";});
        });
        state.request_realm_save_for_testing();f.frame();
        CHECK(state.realm_save_status_for_testing().find("pending edits")!=std::string::npos);
        CHECK(ctx->deferred_commands.size()==1);CHECK(doc->source_bytes()==original);
        CHECK(read_text("Assets/Realms/start.yaml")==original);
        f.frame();CHECK(doc->is_dirty());
        state.request_realm_save_for_testing();f.frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(state.realm_save_status_for_testing().find("Saved Realm:")==0);
        CHECK_FALSE(doc->is_dirty());CHECK(doc->source_matches_disk());
        CHECK(read_text("Assets/Realms/start.yaml").find("Queued save")!=std::string::npos);
    }

    // QA-006 teaching: Runtime export/draft stages the appropriate saved authored input and destination; runtime export requires valid explicit Planar2D and clean saved work. Rejection must not silently alter authored sources or switch workspace.
    // Observable (CHECK_FALSE): w->active_document()->is_dirty().
    TEST_CASE("Runtime export after Save As follows newly saved source and refuses subsequent disk conflict") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto source=std::filesystem::absolute("Assets/Realms/Original.yaml");
        {std::ofstream out(source,std::ios::binary);out<<cri077f1_source;out.close();REQUIRE(out.good());}
        state.request_realm_open_for_testing(source.string());f.frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        auto* tree=dynamic_cast<WorldTreePanel*>(state.get_panel_for_testing("World Tree Panel"));
        REQUIRE(tree);
        tree->rename_entity_for_testing(id(12),"Saved Ghost Copy");
        const auto copy=std::filesystem::absolute("Assets/Realms/Saved.yaml");
        state.request_realm_save_for_testing(copy.string());f.frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(state.realm_save_status_for_testing().find("Saved Realm:")==0);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        CHECK_FALSE(w->active_document()->is_dirty());
        CHECK_FALSE(ctx->editor_realm_manager->is_dirty());
        CHECK(read_text(source.string())==cri077f1_source);
        state.request_runtime_export_for_testing("Saved.json");f.frame();
        INFO(state.runtime_export_status_for_testing());
        REQUIRE(state.runtime_export_status_for_testing().find("Published:")==0);
        auto runtime=Realm::load_from_file("Assets/Realms/Saved.json",InitContext{});
        REQUIRE(runtime);
        auto* ghost=runtime->get_entity_by_id(id(12));REQUIRE(ghost);
        CHECK(ghost->get_name()=="Saved Ghost Copy");
        {std::ofstream out(copy,std::ios::binary|std::ios::trunc);out<<cri077f1_source;out.close();REQUIRE(out.good());}
        state.request_runtime_export_for_testing("Conflict.json");f.frame();
        CHECK(state.runtime_export_status_for_testing().find("saved source changed")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Conflict.json"));
        CHECK_FALSE(w->active_document()->is_dirty());
        CHECK_FALSE(w->active_document()->source_matches_disk());
    }
}

TEST_SUITE("CRI077h3c2_NewFrame") {
    using namespace EditorCri;
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): ctx->selected_entity_id.is_valid().
    TEST_CASE("New Realm keeps outgoing edits and first Save As preserves new document identity") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        auto* original=ctx->editor_realm_manager.get();
        const auto before=read_text("Assets/Realms/start.yaml");
        const auto descriptor=read_text("fixture.salixproj");
        auto token=ctx->realm_edit_token();
        ctx->add_deferred_command([ctx]{ctx->editor_realm_manager->get_archetype(id(11))->name="Keep A";});
        state.request_realm_new_for_testing("New Realm");f.frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        const auto* doc=w->active_document();REQUIRE(doc);REQUIRE(doc!=first);
        auto* manager=ctx->editor_realm_manager.get();
        CHECK(manager!=original);CHECK(&doc->manager()==manager);
        CHECK(first->is_dirty());CHECK(token.expired());
        CHECK(doc->is_dirty());CHECK_FALSE(doc->has_saved_source());
        CHECK(ctx->preview_realm->get_entities().empty());CHECK(ctx->main_camera==nullptr);
        CHECK(ctx->active_realm==ctx->preview_realm.get());
        CHECK_FALSE(ctx->selected_entity_id.is_valid());
        state.request_runtime_export_for_testing("Unsaved.json");f.frame();
        CHECK(state.runtime_export_status_for_testing().find("unsaved")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/Unsaved.json"));
        state.request_realm_save_for_testing();f.frame();
        CHECK(state.realm_save_status_for_testing().find("requires Save As")!=std::string::npos);
        auto* tree=dynamic_cast<WorldTreePanel*>(state.get_panel_for_testing("World Tree Panel"));
        REQUIRE(tree);tree->queue_add_root_for_testing();f.frame();f.frame();
        REQUIRE(manager->get_realm_size()==1);
        const auto entity_id=manager->get_realm().front().id;
        tree->rename_entity_for_testing(entity_id,"New entity");f.frame();
        const auto target=std::filesystem::absolute("Assets/Realms/New.yaml");
        state.request_realm_save_for_testing(target.string());f.frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(state.realm_save_status_for_testing().find("Saved Realm:")==0);
        CHECK(w->active_document()==doc);CHECK_FALSE(doc->is_dirty());
        CHECK(doc->has_saved_source());CHECK(doc->source_matches_disk());
        CHECK(read_text(target.string()).find("New entity")!=std::string::npos);
        EditorRealmWorkspace reopened(std::filesystem::current_path());
        std::string reopen_error;
        INFO(reopen_error);REQUIRE(reopened.open(target,reopen_error));
        REQUIRE(reopened.active_document());
        CHECK_FALSE(reopened.active_document()->is_dirty());
        const auto* saved_entity=reopened.active_document()->manager().get_archetype(entity_id);
        REQUIRE(saved_entity);CHECK(saved_entity->name=="New entity");
        CHECK(saved_entity->elements.size()==2);
        CHECK(ctx->editor_realm_manager.get()==manager);
        state.request_realm_activate_for_testing(first->id());f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        CHECK(ctx->editor_realm_manager.get()==original);
        REQUIRE(ctx->preview_realm->get_entity_by_id(id(11)));
        CHECK(ctx->preview_realm->get_entity_by_id(id(11))->get_name()=="Keep A");
        state.request_realm_open_for_testing(target.string());f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        CHECK(w->active_document()==doc);CHECK(w->size()==2);
        REQUIRE(ctx->preview_realm->get_entity_by_id(entity_id));
        CHECK(ctx->preview_realm->get_entity_by_id(entity_id)->get_name()=="New entity");
        CHECK(first->is_dirty());CHECK_FALSE(doc->is_dirty());
        CHECK(read_text("Assets/Realms/start.yaml")==before);
        CHECK(read_text("fixture.salixproj")==descriptor);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): state.realm_open_status_for_testing().find("pending edits")!=std::string::npos.
    TEST_CASE("New requests reject pending work and invalid names without switching scope") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        auto token=ctx->realm_edit_token();
        auto* manager=ctx->editor_realm_manager.get();auto* preview=ctx->preview_realm.get();
        ctx->add_deferred_command([ctx]{
            ctx->add_deferred_command([ctx]{ctx->editor_realm_manager->get_archetype(id(11))->name="Pending";});
        });
        state.request_realm_new_for_testing("New");f.frame();
        CHECK(state.realm_open_status_for_testing().find("pending edits")!=std::string::npos);
        CHECK(ctx->deferred_commands.size()==1);CHECK(w->size()==1);
        CHECK_FALSE(token.expired());CHECK(ctx->preview_realm.get()==preview);
        f.frame();CHECK(first->is_dirty());
        state.request_realm_new_for_testing(" ");f.frame();
        CHECK(state.realm_open_status_for_testing().find("New rejected:")==0);
        CHECK(w->size()==1);CHECK(w->active_document()==first);
        CHECK(ctx->editor_realm_manager.get()==manager);CHECK_FALSE(token.expired());
        state.request_realm_new_for_testing("New");f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        CHECK(w->size()==2);CHECK(token.expired());
        const auto* unsaved=w->active_document();REQUIRE(unsaved);
        state.request_realm_activate_for_testing(first->id());f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Opened Realm:")==0);
        state.request_realm_activate_for_testing(unsaved->id());f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Opened unsaved Realm:")==0);
        CHECK(w->active_document()==unsaved);CHECK(unsaved->is_dirty());
        CHECK(unsaved->source_path().empty());CHECK(first->is_dirty());
    }
}

TEST_SUITE("CRI077h3d1_WorkspaceFrame") {
    using namespace EditorCri;
    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("Frame Save All commits saved inactive Realm and reports unsaved active Realm without switching") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Save inactive";
        state.request_realm_new_for_testing("Unsaved");f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        const auto* second=w->active_document();REQUIRE(second);
        auto* manager=ctx->editor_realm_manager.get();auto* preview=ctx->preview_realm.get();
        auto token=ctx->realm_edit_token();
        int completed=0;
        ctx->add_deferred_command([&]{ctx->add_deferred_command([&]{++completed;});});
        state.request_realm_save_all_for_testing();f.frame();
        CHECK(state.realm_save_status_for_testing().find("pending edits")!=std::string::npos);
        CHECK(first->is_dirty());CHECK(completed==0);
        f.frame();CHECK(completed==1);
        state.request_realm_save_all_for_testing();f.frame();
        INFO(state.realm_save_status_for_testing());
        CHECK(state.realm_save_status_for_testing().find("1 saved, 0 unchanged, 1 failed")!=std::string::npos);
        CHECK(state.realm_save_status_for_testing().find("requires Save As")!=std::string::npos);
        CHECK_FALSE(first->is_dirty());CHECK(first->source_matches_disk());
        CHECK(read_text("Assets/Realms/start.yaml").find("Save inactive")!=std::string::npos);
        CHECK(second->is_dirty());CHECK(w->active_document()==second);
        CHECK(ctx->editor_realm_manager.get()==manager);CHECK(ctx->preview_realm.get()==preview);
        CHECK_FALSE(token.expired());
        const auto target=std::filesystem::absolute("Assets/Realms/New.yaml");
        state.request_realm_save_for_testing(target.string());f.frame();
        REQUIRE(state.realm_save_status_for_testing().find("Saved Realm:")==0);
        state.request_realm_save_all_for_testing();f.frame();
        CHECK(state.realm_save_status_for_testing().find("0 saved, 2 unchanged, 0 failed")!=std::string::npos);
        CHECK_FALSE(second->is_dirty());CHECK(second->source_matches_disk());
        CHECK_FALSE(token.expired());CHECK(w->size()==2);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): state.realm_open_status_for_testing().find("Close rejected:")==0.
    TEST_CASE("Active close requires consent, retains replacement edits and blocks last bound close") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);const auto first_id=first->id();
        auto* original=ctx->editor_realm_manager.get();
        const auto bytes=read_text("Assets/Realms/start.yaml");
        original->get_archetype(id(11))->name="Retained";
        state.request_realm_new_for_testing("Discard me");f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        const auto second_id=w->active_document()->id();
        auto token=ctx->realm_edit_token();auto* preview=ctx->preview_realm.get();
        state.request_realm_close_for_testing(second_id);f.frame();
        CHECK(state.realm_open_status_for_testing().find("Close rejected:")==0);
        CHECK(w->size()==2);CHECK(w->active_document()->id()==second_id);
        CHECK_FALSE(token.expired());CHECK(ctx->preview_realm.get()==preview);
        state.request_realm_close_for_testing(second_id,true);f.frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing().find("Closed Realm; activated:")==0);
        CHECK(token.expired());CHECK(w->size()==1);
        CHECK(w->active_document()==first);CHECK(ctx->editor_realm_manager.get()==original);
        REQUIRE(ctx->preview_realm->get_entity_by_id(id(11)));
        CHECK(ctx->preview_realm->get_entity_by_id(id(11))->get_name()=="Retained");
        CHECK(first->is_dirty());CHECK(read_text("Assets/Realms/start.yaml")==bytes);
        auto retained_token=ctx->realm_edit_token();
        state.request_realm_close_for_testing(first_id,true);f.frame();
        CHECK(state.realm_open_status_for_testing().find("last bound Realm")!=std::string::npos);
        CHECK(w->size()==1);CHECK_FALSE(retained_token.expired());
        state.request_realm_new_for_testing("Next");f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        CHECK(w->active_document()->id()>second_id);
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): state.realm_open_status_for_testing().find("pending edits")!=std::string::npos.
    TEST_CASE("Inactive close and pending edits do not invalidate active preview or scope") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto first_id=w->active_document()->id();
        state.request_realm_new_for_testing("Current");f.frame();
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        const auto current=w->active_document();
        auto token=ctx->realm_edit_token();auto* manager=ctx->editor_realm_manager.get();
        auto* preview=ctx->preview_realm.get();
        int executed=0;
        ctx->add_deferred_command([&]{ctx->add_deferred_command([&]{++executed;});});
        state.request_realm_close_for_testing(first_id);f.frame();
        CHECK(state.realm_open_status_for_testing().find("pending edits")!=std::string::npos);
        CHECK(w->size()==2);CHECK(executed==0);
        f.frame();CHECK(executed==1);
        state.request_realm_close_for_testing(first_id);f.frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing()=="Closed Realm.");
        CHECK(w->size()==1);CHECK(w->active_document()==current);
        CHECK(ctx->editor_realm_manager.get()==manager);CHECK(ctx->preview_realm.get()==preview);
        CHECK_FALSE(token.expired());CHECK(current->is_dirty());
        CHECK(std::filesystem::exists("Assets/Realms/start.yaml"));
    }
}

TEST_SUITE("CRI077h3d2_Exit") {
    using namespace EditorCri;
    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("Window close routes through real Engine lease; cancel and save failure keep all documents") {
        Salix::Engine engine;
        GuiFrame gui;StartupFixture startup;
        startup.f.init.engine=&engine;
        ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_DockingEnable;
        startup.f.state.set_default_layout_file_for_testing((std::filesystem::current_path()/"test-default.layout").string());
        startup.enter();engine.is_running(true);
        auto& state=startup.f.state;
        auto frame=[&]{gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Save on exit";
        state.request_realm_new_for_testing("Untitled");frame();
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        const auto* second=w->active_document();REQUIRE(second);
        Salix::ApplicationEventListener listener;REQUIRE(listener.initialize(&engine));
        WindowCloseEvent close;listener.on_event(close);
        CHECK(engine.is_running());frame();
        REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(false,false);frame();
        CHECK(engine.is_running());CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(first->is_dirty());CHECK(second->is_dirty());CHECK(w->size()==2);
        listener.on_event(close);frame();REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(true,false);frame();
        INFO(state.exit_status_for_testing());
        CHECK(engine.is_running());REQUIRE(state.exit_confirmation_for_testing());
        CHECK(state.exit_status_for_testing().find("requires Save As")!=std::string::npos);
        CHECK_FALSE(first->is_dirty());CHECK(second->is_dirty());
        CHECK(read_text("Assets/Realms/start.yaml").find("Save on exit")!=std::string::npos);
        state.resolve_exit_for_testing(false,false);frame();
        CHECK_FALSE(state.exit_confirmation_for_testing());
        const auto target=std::filesystem::absolute("Assets/Realms/New.yaml");
        state.request_realm_save_for_testing(target.string());frame();
        REQUIRE(state.realm_save_status_for_testing().find("Saved Realm:")==0);
        listener.on_event(close);frame();
        CHECK_FALSE(engine.is_running());CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(w->size()==2);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("Exit waits for pending commands and explicit discard leaves saved bytes intact") {
        FrameFixture f;f.frame();f.frame();auto& state=f.startup.f.state;
        auto* ctx=f.context();auto& engine=f.startup.f.engine;engine.is_running(true);
        const auto before=read_text("Assets/Realms/start.yaml");
        ctx->add_deferred_command([ctx]{ctx->add_deferred_command([ctx]{
            ctx->editor_realm_manager->get_archetype(id(11))->name="Deferred edit";
        });});
        state.request_exit_for_testing();f.frame();
        CHECK(engine.is_running());CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(ctx->deferred_commands.size()==1);
        f.frame();REQUIRE(state.exit_confirmation_for_testing());
        CHECK(engine.is_running());
        auto token=ctx->realm_edit_token();
        state.resolve_exit_for_testing(false,true);f.frame();
        INFO(state.exit_status_for_testing());
        CHECK_FALSE(engine.is_running());CHECK(token.expired());
        CHECK(read_text("Assets/Realms/start.yaml")==before);
        CHECK(ctx->editor_realm_manager->get_archetype(id(11))->name=="Deferred edit");
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("Save All and Exit publishes edits before stopping a saved session") {
        FrameFixture f;f.frame();f.frame();auto& state=f.startup.f.state;
        auto* ctx=f.context();auto& engine=f.startup.f.engine;engine.is_running(true);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Final save";
        state.request_exit_for_testing();f.frame();REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(true,false);f.frame();
        INFO(state.exit_status_for_testing());
        CHECK_FALSE(engine.is_running());CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(read_text("Assets/Realms/start.yaml").find("Final save")!=std::string::npos);
        CHECK_FALSE(state.realm_workspace_for_testing()->active_document()->is_dirty());
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): doc->is_dirty().
    TEST_CASE("Clean retained model with externally changed source blocks exit save and supports cancel") {
        FrameFixture f;f.frame();f.frame();auto& state=f.startup.f.state;
        auto& engine=f.startup.f.engine;engine.is_running(true);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* doc=w->active_document();REQUIRE(doc);
        const auto original=doc->source_bytes();
        {std::ofstream out("Assets/Realms/start.yaml",std::ios::binary|std::ios::trunc);
         out<<"Entities: []";out.close();REQUIRE(out.good());}
        CHECK_FALSE(doc->is_dirty());CHECK_FALSE(doc->source_matches_disk());
        state.request_exit_for_testing();f.frame();REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(true,false);f.frame();
        CHECK(engine.is_running());CHECK(state.exit_confirmation_for_testing());
        CHECK(state.exit_status_for_testing().find("saved source changed")!=std::string::npos);
        CHECK(doc->source_bytes()==original);CHECK(read_text("Assets/Realms/start.yaml")=="Entities: []");
        state.resolve_exit_for_testing(false,false);f.frame();
        CHECK(engine.is_running());CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(w->active_document()==doc);CHECK(doc->requires_close_confirmation());
    }
}

TEST_SUITE("CRI077h3d3_RealmMenu") {
    using namespace EditorCri;
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (REQUIRE_FALSE): ctx->realm_is_dirty.
    TEST_CASE("Actual File menu creates a new Realm and routes first Save to Save As") {
        StateMenuActionFixture f;
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        // Menu-only frames do not run EditorState's startup preview rebuild
        // or event drain. The first full frame can queue OnMainCameraChanged
        // after the drain; the second consumes it. Exercise the real menu
        // from a settled session, without clearing queues or bypassing guards.
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        REQUIRE(ctx->preview_realm);
        REQUIRE(ctx->preview_realm->get_entity_by_id(id(11)));
        REQUIRE(ctx->event_manager);
        REQUIRE(ctx->event_manager->is_queue_empty());
        REQUIRE(ctx->deferred_commands.empty());
        REQUIRE(ctx->sync_queue.empty());
        REQUIRE_FALSE(ctx->realm_is_dirty);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        const auto descriptor=read_text("fixture.salixproj");
        const auto original=read_text("Assets/Realms/start.yaml");
        f.open("File");f.activate("New Realm...");
        REQUIRE(state.realm_form_for_testing()=="New");
        CHECK_FALSE(state.submit_realm_form_for_testing(" "));
        REQUIRE(state.submit_realm_form_for_testing("Menu Realm"));frame();frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(state.realm_open_status_for_testing().find("Created Realm:")==0);
        REQUIRE(w->size()==2);
        const auto* doc=w->active_document();REQUIRE(doc!=first);CHECK(doc->is_dirty());
        f.open("File");f.activate("Save Realm");
        REQUIRE(state.realm_form_for_testing()=="SaveAs");
        CHECK_FALSE(state.submit_realm_form_for_testing("../Outside.yaml"));
        CHECK_FALSE(state.submit_realm_form_for_testing("Wrong.json"));
        REQUIRE(state.submit_realm_form_for_testing("Menu.yaml"));frame();frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(doc->has_saved_source());CHECK_FALSE(doc->is_dirty());
        CHECK(w->active_document()==doc);CHECK(std::filesystem::exists("Assets/Realms/Menu.yaml"));
        CHECK(read_text("Assets/Realms/start.yaml")==original);
        CHECK(read_text("fixture.salixproj")==descriptor);
        f.open("File");f.activate("Open Realm...");
        REQUIRE(state.realm_form_for_testing()=="Open");
        REQUIRE(state.submit_realm_form_for_testing("start.yaml"));frame();frame();
        REQUIRE(w->active_document()==first);CHECK(w->size()==2);
        f.open("Realms");
        const auto label="["+std::to_string(doc->id())+"] Menu Realm (Menu.yaml)";
        f.activate(label.c_str());frame();frame();
        CHECK(w->active_document()==doc);CHECK(w->size()==2);
    }

    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("Actual File Save All and close confirmation preserve independent unsaved work") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Save from menu";
        state.request_realm_new_for_testing("Close me");frame();frame();
        REQUIRE(w->size()==2);
        const auto* second=w->active_document();const auto second_id=second->id();
        f.open("File");f.activate("Save All Realms");frame();frame();
        INFO(state.realm_save_status_for_testing());
        CHECK(state.realm_save_status_for_testing().find("1 saved, 0 unchanged, 1 failed")!=std::string::npos);
        CHECK_FALSE(first->is_dirty());CHECK(second->is_dirty());
        f.open("File");f.activate("Close Realm");
        REQUIRE(state.realm_form_for_testing()=="Close");
        state.choose_realm_close_for_testing(false,false);
        frame();CHECK(w->size()==2);CHECK(w->active_document()==second);
        f.open("File");f.activate("Close Realm");
        REQUIRE(state.realm_form_for_testing()=="Close");
        state.choose_realm_close_for_testing(true,false);
        REQUIRE(state.realm_form_for_testing()=="SaveAs");
        const auto occupied=read_text("Assets/Realms/start.yaml");
        REQUIRE(state.submit_realm_form_for_testing("start.yaml"));frame();frame();
        CHECK(state.realm_save_status_for_testing().find("Save rejected:")==0);
        CHECK(w->size()==2);CHECK(w->active_document()==second);CHECK(second->is_dirty());
        CHECK(read_text("Assets/Realms/start.yaml")==occupied);
        f.open("File");f.activate("Close Realm");
        REQUIRE(state.realm_form_for_testing()=="Close");
        state.choose_realm_close_for_testing(true,false);
        REQUIRE(state.realm_form_for_testing()=="SaveAs");
        REQUIRE(state.submit_realm_form_for_testing("Close me.yaml"));
        frame();frame();
        INFO(state.realm_open_status_for_testing());
        REQUIRE(w->size()==1);CHECK(w->active_document()==first);
        CHECK(std::filesystem::exists("Assets/Realms/Close me.yaml"));
        CHECK(read_text("Assets/Realms/start.yaml").find("Save from menu")!=std::string::npos);
        state.request_realm_activate_for_testing(second_id);frame();
        CHECK(state.realm_open_status_for_testing().find("unknown Realm document ID")!=std::string::npos);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): state.realm_open_status_for_testing().find("changed since discard")!=std::string::npos.
    TEST_CASE("Discard confirmation rejects edits arriving after consent and allows explicit retry") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        state.request_realm_new_for_testing("Other");frame();frame();
        REQUIRE(w->size()==2);
        state.request_realm_activate_for_testing(first->id());frame();frame();
        REQUIRE(w->active_document()==first);
        ctx->editor_realm_manager->get_archetype(id(11))->name="First edit";
        f.open("File");f.activate("Close Realm");
        REQUIRE(state.realm_form_for_testing()=="Close");
        state.choose_realm_close_for_testing(false,true);
        ctx->add_deferred_command([ctx]{ctx->editor_realm_manager->get_archetype(id(11))->name="Late edit";});
        frame();frame();
        INFO(state.realm_open_status_for_testing());
        CHECK(state.realm_open_status_for_testing().find("changed since discard")!=std::string::npos);
        REQUIRE(w->size()==2);CHECK(w->active_document()==first);CHECK(first->is_dirty());
        f.open("File");f.activate("Close Realm");
        REQUIRE(state.realm_form_for_testing()=="Close");
        state.choose_realm_close_for_testing(false,true);frame();frame();
        REQUIRE(w->size()==1);
        CHECK(read_text("Assets/Realms/start.yaml")=="Entities: [{name: Startup, id: 11}]");
    }
}

TEST_SUITE("CRI077h3d3_RealmMenu") {
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("New Realm modal is rendered and actual Cancel button leaves workspace unchanged") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        f.open("File");f.activate("New Realm...");
        REQUIRE(state.realm_form_for_testing()=="New");
        frame();frame();
        auto* modal=ImGui::FindWindowByName("Realm operation##RealmWorkspaceForm");
        REQUIRE(modal);CHECK(modal->Active);
        CHECK((modal->Flags&ImGuiWindowFlags_Modal)!=0);
        CHECK(modal->Size.x<=540.0f);
        ImGui::ActivateItemByID(modal->GetID("Cancel"));
        frame();frame();
        CHECK(state.realm_form_for_testing().empty());
        CHECK(w->size()==1);CHECK(w->active_document()==first);
        CHECK_FALSE(first->is_dirty());
        CHECK(f.gui.current->StyleVarStack.Size==0);
    }
}

TEST_SUITE("CRI077h3d4a_SessionExit") {
    using namespace EditorCri;
    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): mirror->get_selected_entity_id_for_testing().is_valid().
    TEST_CASE("Explicit Editor exit detaches subscribers and targets before fresh session on same services") {
        FrameFixture f;f.frame();f.frame();
        auto& startup=f.startup;auto& state=startup.f.state;
        auto* ctx=f.context();REQUIRE(ctx);
        auto* mirror=dynamic_cast<ScryingMirrorPanel*>(state.get_panel_for_testing("Scrying Mirror Panel"));
        auto* designer=dynamic_cast<RealmDesignerPanel*>(state.get_panel_for_testing("Realm Designer Panel"));
        auto* portal=dynamic_cast<RealmPortalPanel*>(state.get_panel_for_testing("Realm Portal Panel"));
        REQUIRE(mirror);REQUIRE(designer);REQUIRE(portal);
        auto a=designer->get_framebuffer_id(),b=portal->get_framebuffer_id();
        REQUIRE(a!=0);REQUIRE(b!=0);REQUIRE(a!=b);
        auto& renderer=startup.renderer;
        const auto deleted=renderer.deleted_targets.size();
        auto token=ctx->realm_edit_token();
        const auto before=read_text("Assets/Realms/start.yaml");
        state.on_exit();
        CHECK(token.expired());CHECK(renderer.get_active_camera()==nullptr);
        CHECK(designer->get_framebuffer_id()==0);CHECK(portal->get_framebuffer_id()==0);
        REQUIRE(renderer.deleted_targets.size()==deleted+2);
        CHECK(renderer.deleted_targets[deleted]==a);CHECK(renderer.deleted_targets[deleted+1]==b);
        // A live old object makes failure deterministic rather than dereferencing
        // freed memory if a subscription accidentally remains.
        startup.f.events.dispatch(EntitySelectedEvent(id(11)));
        startup.f.events.process_queue();
        CHECK_FALSE(mirror->get_selected_entity_id_for_testing().is_valid());
        CHECK_FALSE(ctx->selected_entity_id.is_valid());
        const auto creates=renderer.creates;
        f.frame();state.render(&renderer);
        CHECK(renderer.creates==creates);CHECK(renderer.deleted_targets.size()==deleted+2);
        CHECK(read_text("Assets/Realms/start.yaml")==before);
        EditorState fresh;fresh.on_enter(startup.f.init);
        auto* fresh_ctx=fresh.get_context_for_testing();REQUIRE(fresh_ctx);
        REQUIRE(fresh_ctx!=ctx);
        f.gui.frame([&]{fresh.update(.016f);});
        f.gui.frame([&]{fresh.update(.016f);});
        auto* fresh_camera=renderer.get_active_camera();REQUIRE(fresh_camera);
        state.on_exit(); // Must not detach the new session's camera or targets.
        CHECK(renderer.get_active_camera()==fresh_camera);
        startup.f.events.dispatch(EntitySelectedEvent(id(11)));
        startup.f.events.process_queue();
        auto* fresh_mirror=dynamic_cast<ScryingMirrorPanel*>(fresh.get_panel_for_testing("Scrying Mirror Panel"));
        REQUIRE(fresh_mirror);
        CHECK(fresh_mirror->get_selected_entity_id_for_testing()==id(11));
        CHECK_FALSE(mirror->get_selected_entity_id_for_testing().is_valid());
        fresh.on_exit();
        CHECK(renderer.get_active_camera()==nullptr);
        CHECK(read_text("Assets/Realms/start.yaml")==before);
    }
}

TEST_SUITE("CRI077h3d4c_CloseProject") {
    using namespace EditorCri;
    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): state.exit_status_for_testing().find("Documents changed")!=std::string::npos.
    TEST_CASE("Actual File Close Project checks exact retained edits and cancels without exiting") {
        Salix::Engine engine;StateMenuActionFixture f(&engine);
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto original=read_text("Assets/Realms/start.yaml");
        ctx->editor_realm_manager->get_archetype(id(11))->name="First edit";
        f.open("File");f.activate("Close Project");
        REQUIRE(state.close_project_requested_for_testing());
        frame();REQUIRE(state.exit_confirmation_for_testing());
        auto token=ctx->realm_edit_token();
        // Same document and same dirty label, but a new authored edit
        // invalidates the original discard consent.
        ctx->editor_realm_manager->get_archetype(id(11))->name="Second edit";
        state.resolve_exit_for_testing(false,true);frame();
        CHECK(state.exit_confirmation_for_testing());
        CHECK(state.exit_status_for_testing().find("Documents changed")!=std::string::npos);
        CHECK_FALSE(token.expired());CHECK(engine.is_running());
        state.resolve_exit_for_testing(false,false);frame();
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(engine.is_running());CHECK(w->active_document()->is_dirty());
        CHECK(read_text("Assets/Realms/start.yaml")==original);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("Close Project Save All failure retains inactive edits and unnamed document") {
        Salix::Engine engine;GuiFrame gui;StartupFixture startup;
        startup.f.init.engine=&engine;
        ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_DockingEnable;
        startup.f.state.set_default_layout_file_for_testing((std::filesystem::current_path()/"test-default.layout").string());
        startup.enter();engine.is_running(true);
        auto& state=startup.f.state;
        auto frame=[&]{gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Persist me";
        state.request_realm_new_for_testing("Unnamed");frame();frame();
        REQUIRE(w->size()==2);const auto* second=w->active_document();
        REQUIRE(second!=first);
        state.request_close_project_for_testing();frame();
        REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(true,false);frame();
        INFO(state.exit_status_for_testing());
        CHECK(engine.is_running());CHECK(state.exit_confirmation_for_testing());
        CHECK(state.close_project_requested_for_testing());
        CHECK(state.exit_status_for_testing().find("requires Save As")!=std::string::npos);
        CHECK_FALSE(first->is_dirty());CHECK(second->is_dirty());
        CHECK(read_text("Assets/Realms/start.yaml").find("Persist me")!=std::string::npos);
        CHECK(w->active_document()==second);
        state.resolve_exit_for_testing(false,false);frame();
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK(engine.is_running());CHECK(w->size()==2);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("Engine rejection of clean Close Project never stops or detaches the Editor") {
        Salix::Engine engine;GuiFrame gui;StartupFixture startup;
        startup.f.init.engine=&engine;
        ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_DockingEnable;
        startup.f.state.set_default_layout_file_for_testing((std::filesystem::current_path()/"test-default.layout").string());
        startup.enter();engine.is_running(true);
        auto& state=startup.f.state;
        auto frame=[&]{gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        auto token=ctx->realm_edit_token();
        REQUIRE_FALSE(w->active_document()->requires_close_confirmation());
        state.request_close_project_for_testing();frame();
        INFO(state.exit_status_for_testing());
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(state.exit_status_for_testing().find("rejected by Engine")!=std::string::npos);
        CHECK(engine.is_running());CHECK_FALSE(token.expired());
        CHECK(w->size()==1);CHECK(ctx->preview_realm!=nullptr);
        // A subsequent ordinary quit still uses the same live lease.
        Salix::ApplicationEventListener listener;REQUIRE(listener.initialize(&engine));
        WindowCloseEvent close;listener.on_event(close);CHECK(engine.is_running());
        frame();CHECK_FALSE(engine.is_running());
    }
}

TEST_SUITE("CRI077h3d4c_CloseProject") {
    using namespace EditorCri;
    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): engine.is_running().
    TEST_CASE("Active Editor file dialog blocks Close Project request") {
        Salix::Engine engine;GuiFrame gui;StartupFixture startup;
        startup.f.init.engine=&engine;
        ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_DockingEnable;
        startup.f.state.set_default_layout_file_for_testing((std::filesystem::current_path()/"test-default.layout").string());
        startup.enter();engine.is_running(true);
        auto& state=startup.f.state;
        auto frame=[&]{gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        std::string key="SelectImageFile";
        // Mark the real SDLImGui registry active, without opening native UI.
        startup.f.gui.SDLImGui::show_dialog_by_key(key);
        REQUIRE(startup.f.gui.is_dialog_open(key));
        state.request_close_project_for_testing();frame();
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(engine.is_running());CHECK(w->size()==1);
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): engine.get_mode()==EngineMode::Editor.
    TEST_CASE("Native OpenGL Editor returns to Launcher and opens a second authored project") {
        namespace fs=std::filesystem;
        TempRealm first,second;
        const auto root_a=fs::path(first.path()).parent_path();
        const auto root_b=fs::path(second.path()).parent_path();
        const auto a=root_a/"ProjectA.salixproj",b=root_b/"ProjectB.salixproj";
        std::string error;
        REQUIRE(create_authored_project(a,error));
        REQUIRE(create_authored_project(b,error));
        const auto source_a=root_a/"Assets"/"Realms"/"Main.yaml";
        const auto source_b=root_b/"Assets"/"Realms"/"Main.yaml";
        const auto original_a=read_text(source_a.string()),original_b=read_text(source_b.string());
        const auto descriptor_a=read_text(a.string()),descriptor_b=read_text(b.string());
        struct Environment {
            fs::path cwd=fs::current_path(),root=Salix::g_project_root_path;
            ImGuiContext* imgui=ImGui::GetCurrentContext();
            ImGuiContext* input=ImGuiInputManager::get_context_for_testing();
            std::string video;bool had_video=false;
            Environment(){
                if(const char* value=SDL_getenv("SDL_VIDEODRIVER")){had_video=true;video=value;}
                SDL_Quit();SDL_setenv("SDL_VIDEODRIVER","windows",1);
            }
            ~Environment(){
                set_imgui_context(imgui);ImGui::SetCurrentContext(imgui);
                ImGuiInputManager::set_context_for_testing(input);
                Salix::g_project_root_path=root;
                std::error_code ec;fs::current_path(cwd,ec);
                SDL_Quit();
                if(had_video) SDL_setenv("SDL_VIDEODRIVER",video.c_str(),1);
                else _putenv_s("SDL_VIDEODRIVER","");
            }
        } environment;
        auto repo=fs::absolute(fs::path(__FILE__)).parent_path();
        while(!fs::exists(repo/"Assets"/"Shaders") && repo!=repo.parent_path())
            repo=repo.parent_path();
        REQUIRE(fs::exists(repo/"Assets"/"Shaders"));
        fs::current_path(repo);
        Salix::Engine engine;
        ApplicationConfig config;
        config.renderer_type=RendererType::OpenGL;
        config.gui_type=GuiType::ImGui;
        config.initial_state=AppStateType::Launch;
        config.window_config.title="CRI077 Close Project";
        config.window_config.width=960;config.window_config.height=640;
        REQUIRE(engine.initialize(config));
        struct Cleanup {
            Salix::Engine& engine;
            ~Cleanup(){
                // On failure, explicitly detach an Editor while services live.
                if(auto* state=engine.current_state_for_testing()) state->on_exit();
                engine.shutdown();
            }
        } cleanup{engine};
        auto* gui=engine.make_context().gui;REQUIRE(gui);
        auto* native=gui->get_context();REQUIRE(native);
        ImGui::SetCurrentContext(native);set_imgui_context(native);
        ImGuiInputManager::set_context_for_testing(native);
        ImGui::GetIO().IniFilename=nullptr;
        ImGui::GetIO().LogFilename=nullptr;
        ImGui::GetIO().ConfigFlags&=~ImGuiConfigFlags_ViewportsEnable;
        // Keep the Editor's initialization log in our owned temporary folder.
        fs::current_path(root_a);
        auto* projects=engine.make_context().project_manager;REQUIRE(projects);
        auto* gl=dynamic_cast<IRenderer3D*>(engine.get_renderer());REQUIRE(gl);
        auto* dummy=gl->get_active_camera();REQUIRE(dummy);
        auto enter=[&](const fs::path& path){
            projects->set_project_to_load(path.string());
            projects->set_loaded_project_directory(path.parent_path().string());
            Salix::g_project_root_path=path.parent_path();
            engine.switch_state(AppStateType::Editor);
            REQUIRE(engine.get_mode()==EngineMode::Editor);
            auto* state=dynamic_cast<EditorState*>(engine.current_state_for_testing());
            REQUIRE(state);
            INFO(state->realm_open_status_for_testing());
            REQUIRE(state->realm_workspace_for_testing());
            return state;
        };
        auto update=[&]{
            gui->new_frame();
            engine.get_event_manager()->process_queue();
            REQUIRE(engine.current_state_for_testing());
            engine.current_state_for_testing()->update(.016f);
        };
        auto frame=[&]{update();engine.present_frame_for_testing();};
        auto* editor=enter(a);frame();frame();
        auto* ctx=editor->get_context_for_testing();REQUIRE(ctx);
        auto token=ctx->realm_edit_token();
        REQUIRE_FALSE(editor->realm_workspace_for_testing()->active_document()->requires_close_confirmation());
        const auto session_a=root_a/"ProjectA.salixproj.editor-workspace";
        const auto session_b=root_b/"ProjectB.salixproj.editor-workspace";
        editor->request_close_project_for_testing();update();
        REQUIRE(engine.return_to_launcher_pending_for_testing());
        CHECK(engine.get_mode()==EngineMode::Editor);
        CHECK_FALSE(token.expired());
        // Late event aborts the queued return; the next frame must not turn
        // the consumed close authorization into an application quit.
        engine.get_event_manager()->dispatch(EntitySelectedEvent(id(11)));
        engine.present_frame_for_testing();
        CHECK(engine.get_mode()==EngineMode::Editor);
        frame();
        CHECK(engine.is_running());CHECK_FALSE(token.expired());
        CHECK_FALSE(editor->close_project_requested_for_testing());
        CHECK(editor->exit_status_for_testing().find("interrupted")!=std::string::npos);
        CHECK_FALSE(fs::exists(session_a));
        auto* archetype=ctx->editor_realm_manager->get_archetype(id(11));REQUIRE(archetype);
        archetype->name="Discarded Camera";
        editor->request_close_project_for_testing();frame();
        REQUIRE(editor->exit_confirmation_for_testing());
        editor->resolve_exit_for_testing(false,true);update();
        INFO(editor->exit_status_for_testing());
        REQUIRE(engine.return_to_launcher_pending_for_testing());
        CHECK_FALSE(token.expired());
        engine.present_frame_for_testing();
        REQUIRE(engine.get_mode()==EngineMode::Launch);
        CHECK(token.expired());CHECK(engine.is_running());
        CHECK(gl->get_active_camera()==dummy);
        CHECK(projects->get_project_to_load().empty());
        CHECK(Salix::g_project_root_path.empty());
        CHECK(read_text(source_a.string())==original_a);
        CHECK(fs::is_regular_file(session_a));
        CHECK_FALSE(fs::exists(session_b));
        frame(); // Actual fresh Launcher UI on the same services.
        auto* editor_b=enter(b);frame();frame();
        auto* ctx_b=editor_b->get_context_for_testing();REQUIRE(ctx_b);
        REQUIRE(ctx_b->editor_realm_manager->get_archetype(id(11)));
        CHECK(ctx_b->editor_realm_manager->get_archetype(id(11))->name!="Discarded Camera");
        CHECK(fs::equivalent(Salix::g_project_root_path,root_b));
        ctx_b->editor_realm_manager->get_archetype(id(11))->name="Saved Camera";
        editor_b->request_close_project_for_testing();frame();
        REQUIRE(editor_b->exit_confirmation_for_testing());
        editor_b->resolve_exit_for_testing(true,false);update();
        INFO(editor_b->exit_status_for_testing());
        REQUIRE(engine.return_to_launcher_pending_for_testing());
        engine.present_frame_for_testing();
        REQUIRE(engine.get_mode()==EngineMode::Launch);
        CHECK(engine.is_running());CHECK(gl->get_active_camera()==dummy);
        CHECK(read_text(source_a.string())==original_a);
        CHECK(read_text(source_b.string())!=original_b);
        CHECK(read_text(source_b.string()).find("Saved Camera")!=std::string::npos);
        CHECK(fs::is_regular_file(session_b));
        CHECK(read_text(a.string())==descriptor_a);
        CHECK(read_text(b.string())==descriptor_b);
        CHECK(fs::current_path()==root_a);
    }
}

TEST_SUITE("CRI077h3d5_WorkspaceSession") {
    using namespace EditorCri;
    // QA-006 teaching: Entry validates borrowed engine services, native renderer type, configuration and source/log prerequisites before creating a session. A rejected or unentered state must not perform frame/panel work; fixture verifies the specific dependency boundary.
    // Observable (REQUIRE_FALSE): f.startup.f.engine.is_running().
    TEST_CASE("Saved Realm list and active source restore on fresh Editor entry without changing startup descriptor") {
        FrameFixture f;f.frame();f.frame();
        auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto root=std::filesystem::current_path();
        const auto descriptor=read_text("fixture.salixproj");
        const auto before=read_text("Assets/Realms/start.yaml");
        const auto preference=root/"fixture.salixproj.editor-workspace";
        const auto a=root/"Assets"/"Realms"/"A space.yaml";
        const auto b=root/"Assets"/"Realms"/"B.yaml";
        {std::ofstream out(a);out<<"Settings: {name: A}\nEntities: [{id: 11, name: A entity}]";}
        {std::ofstream out(b);out<<"Settings: {name: B}\nEntities: [{id: 11, name: B entity}]";}
        state.request_realm_open_for_testing(a.string());f.frame();REQUIRE(w->size()==2);
        state.request_realm_open_for_testing(b.string());f.frame();REQUIRE(w->size()==3);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Saved B edit";
        f.startup.f.engine.is_running(true);
        state.request_exit_for_testing();f.frame();REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(false,false);f.frame();
        CHECK(f.startup.f.engine.is_running());CHECK_FALSE(std::filesystem::exists(preference));
        state.request_exit_for_testing();f.frame();REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(true,false);f.frame();
        REQUIRE_FALSE(f.startup.f.engine.is_running());
        REQUIRE(std::filesystem::is_regular_file(preference));
        CHECK(read_text("Assets/Realms/start.yaml")==before);
        CHECK(read_text("fixture.salixproj")==descriptor);
        state.on_exit();
        EditorState reopened;
        reopened.set_default_layout_file_for_testing((root/"test-default.layout").string());
        reopened.on_enter(f.startup.f.init);
        const auto* restored=reopened.realm_workspace_for_testing();REQUIRE(restored);
        REQUIRE(restored->size()==3);
        auto docs=restored->documents();
        CHECK(docs[0]->source_path().filename()=="start.yaml");
        CHECK(docs[1]->source_path().filename()=="A space.yaml");
        CHECK(docs[2]->source_path().filename()=="B.yaml");
        CHECK(restored->active_document()==docs[2]);
        CHECK_FALSE(docs[0]->is_dirty());CHECK_FALSE(docs[1]->is_dirty());CHECK_FALSE(docs[2]->is_dirty());
        auto* fresh=reopened.get_context_for_testing();REQUIRE(fresh);
        CHECK(&docs[2]->manager()==fresh->editor_realm_manager.get());
        f.startup.f.engine.is_running(true);
        f.gui.frame([&]{reopened.update(.016f);});
        f.gui.frame([&]{reopened.update(.016f);});
        auto* entity=fresh->preview_realm->get_entity_by_id(id(11));REQUIRE(entity);
        CHECK(entity->get_name()=="Saved B edit");
        CHECK(fresh->project_config.project_data.starting_realm=="Start");
        reopened.request_realm_activate_for_testing(docs[1]->id());
        f.gui.frame([&]{reopened.update(.016f);});
        REQUIRE(restored->active_document()==docs[1]);
        REQUIRE(fresh->preview_realm->get_entity_by_id(id(11)));
        CHECK(fresh->preview_realm->get_entity_by_id(id(11))->get_name()=="A entity");
        reopened.on_exit();
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (REQUIRE_FALSE): f.startup.f.engine.is_running().
    TEST_CASE("Discard retains saved paths but not unnamed documents or discarded data") {
        FrameFixture f;f.frame();f.frame();auto& state=f.startup.f.state;auto* ctx=f.context();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto root=std::filesystem::current_path();
        const auto a=root/"Assets"/"Realms"/"A.yaml";
        {std::ofstream out(a);out<<"Settings: {name: A}\nEntities: [{id: 11, name: Saved A}]";}
        const auto start_id=w->active_document()->id();
        state.request_realm_open_for_testing(a.string());f.frame();REQUIRE(w->size()==2);
        state.request_realm_close_for_testing(start_id);f.frame();REQUIRE(w->size()==1);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Discard me";
        state.request_realm_new_for_testing("Never saved");f.frame();REQUIRE(w->size()==2);
        f.startup.f.engine.is_running(true);
        state.request_exit_for_testing();f.frame();REQUIRE(state.exit_confirmation_for_testing());
        state.resolve_exit_for_testing(false,true);f.frame();REQUIRE_FALSE(f.startup.f.engine.is_running());
        state.on_exit();
        EditorState reopened;reopened.set_default_layout_file_for_testing((root/"test-default.layout").string());
        reopened.on_enter(f.startup.f.init);
        const auto* restored=reopened.realm_workspace_for_testing();REQUIRE(restored);
        REQUIRE(restored->size()==1);
        CHECK(restored->active_document()->source_path().filename()=="A.yaml");
        REQUIRE(restored->active_document()->manager().get_archetype(id(11)));
        CHECK(restored->active_document()->manager().get_archetype(id(11))->name=="Saved A");
        CHECK_FALSE(restored->active_document()->is_dirty());
        reopened.on_exit();
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): fallback->size()==1.
    TEST_CASE("Malformed preference falls back; missing entries skip and preserve valid order") {
        FrameFixture f;auto& state=f.startup.f.state;
        auto root=std::filesystem::current_path();
        auto file=root/"fixture.salixproj.editor-workspace";
        auto a=root/"Assets"/"Realms"/"A.yaml";
        {std::ofstream out(a);out<<"Settings: {name: A}\nEntities: []\n";}
        const auto* original=state.realm_workspace_for_testing();REQUIRE(original);
        // A fresh state is required for each startup attempt.
        state.on_exit();
        {std::ofstream out(file);out<<"SALIX_EDITOR_WORKSPACE_V1\n2 0\n\"../Outside.yaml\"\n\"A.yaml\"\n";}
        EditorState rejected;rejected.on_enter(f.startup.f.init);
        const auto* fallback=rejected.realm_workspace_for_testing();REQUIRE(fallback);
        CHECK(fallback->size()==1);CHECK(fallback->active_document()->source_path().filename()=="start.yaml");
        CHECK(rejected.realm_open_status_for_testing().find("dot segments")!=std::string::npos);
        rejected.on_exit();
        {std::ofstream out(file);out<<"SALIX_EDITOR_WORKSPACE_V1\n3 1\n\"A.yaml\"\n\"Missing.yaml\"\n\"start.yaml\"\n";}
        EditorState partial;partial.on_enter(f.startup.f.init);
        const auto* restored=partial.realm_workspace_for_testing();REQUIRE(restored);
        REQUIRE(restored->size()==2);
        CHECK(restored->documents()[0]->source_path().filename()=="A.yaml");
        CHECK(restored->documents()[1]->source_path().filename()=="start.yaml");
        CHECK(restored->active_document()==restored->documents()[0]);
        CHECK(partial.realm_open_status_for_testing().find("Missing.yaml")!=std::string::npos);
        CHECK(read_text(file.string()).find("Missing.yaml")!=std::string::npos);
        partial.on_exit();
    }
}

TEST_SUITE("CRI078a2_SaveProject") {
    using namespace EditorCri;
    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("File Save Project saves configuration and inactive dirty Realm without touching preferences") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();REQUIRE(first);
        ctx->editor_realm_manager->get_archetype(id(11))->name="First edit";
        auto root=std::filesystem::current_path();
        auto a=root/"Assets/Realms/A.yaml";
        {std::ofstream out(a);out<<"Settings: {name: A}\nEntities: [{id: 11, name: A entity}]";}
        state.request_realm_open_for_testing(a.string());frame();frame();
        REQUIRE(w->size()==2);const auto* active=w->active_document();
        ctx->editor_realm_manager->get_archetype(id(11))->name="Second edit";
        ctx->project_config.project_data.project_name="Saved project";
        const auto workspace=root/"fixture.salixproj.editor-workspace";
        const auto layout=root/"fixture.salixproj.editor-layout";
        {std::ofstream out(workspace);out<<"unchanged workspace";}
        {std::ofstream out(layout);out<<"unchanged layout";}
        auto token=ctx->realm_edit_token();auto* preview=ctx->preview_realm.get();
        f.open("File");f.activate("Save Project");frame();frame();
        INFO(state.realm_save_status_for_testing());
        CHECK(state.realm_save_status_for_testing().find("Project saved:")==0);
        CHECK_FALSE(first->is_dirty());CHECK_FALSE(active->is_dirty());
        CHECK(w->active_document()==active);CHECK(ctx->preview_realm.get()==preview);CHECK_FALSE(token.expired());
        CHECK(read_text("Assets/Realms/start.yaml").find("First edit")!=std::string::npos);
        CHECK(read_text(a.string()).find("Second edit")!=std::string::npos);
        ProjectConfig loaded;std::string error;
        REQUIRE(read_project_descriptor(root/"fixture.salixproj",loaded,error));
        CHECK(loaded.project_data.project_name=="Saved project");
        CHECK(loaded.project_data.starting_realm=="Start");CHECK(loaded.project_data.realms.size()==1);
        CHECK(read_text(workspace.string())=="unchanged workspace");CHECK(read_text(layout.string())=="unchanged layout");
        const auto descriptor=read_text("fixture.salixproj");
        f.open("File");f.activate("Save Project");frame();frame();
        CHECK(state.realm_save_status_for_testing().find("0 saved, 2 unchanged, 0 failed")!=std::string::npos);
        CHECK(read_text("fixture.salixproj")==descriptor);
    }

    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("Save Project collects multiple inactive and active unnamed destinations and cancel writes nothing") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();
        ctx->editor_realm_manager->get_archetype(id(11))->name="Retained edit";
        const auto original=read_text("Assets/Realms/start.yaml"),descriptor=read_text("fixture.salixproj");
        state.request_realm_new_for_testing("First unnamed");frame();frame();
        REQUIRE(w->size()==2);const auto* a=w->active_document();
        state.request_realm_new_for_testing("Second unnamed");frame();frame();
        REQUIRE(w->size()==3);const auto* b=w->active_document();
        ctx->project_config.project_data.project_name="Retained config";
        auto token=ctx->realm_edit_token();auto* preview=ctx->preview_realm.get();
        f.open("File");f.activate("Save Project");
        REQUIRE(state.realm_form_for_testing()=="SaveAs");
        CHECK(state.realm_form_document_for_testing()==a->id());
        CHECK_FALSE(state.submit_realm_form_for_testing("../escape.yaml"));
        CHECK_FALSE(state.submit_realm_form_for_testing("start.yaml"));
        REQUIRE(state.submit_realm_form_for_testing("A.yaml"));
        REQUIRE(state.realm_form_for_testing()=="SaveAs");
        CHECK(state.realm_form_document_for_testing()==b->id());
        CHECK_FALSE(state.submit_realm_form_for_testing("A.yaml"));
        state.cancel_realm_form_for_testing();frame();
        CHECK(state.realm_save_status_for_testing().find("incomplete")!=std::string::npos);
        CHECK(first->is_dirty());CHECK(a->is_dirty());CHECK(b->is_dirty());
        CHECK_FALSE(std::filesystem::exists("Assets/Realms/A.yaml"));
        CHECK(read_text("Assets/Realms/start.yaml")==original);CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(ctx->project_config.project_data.project_name=="Retained config");
        f.open("File");f.activate("Save Project");
        REQUIRE(state.submit_realm_form_for_testing("A.yaml"));
        REQUIRE(state.submit_realm_form_for_testing("B.yaml"));frame();frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(state.realm_save_status_for_testing().find("Project saved:")==0);
        CHECK_FALSE(first->is_dirty());CHECK_FALSE(a->is_dirty());CHECK_FALSE(b->is_dirty());
        CHECK(a->source_path().filename()=="A.yaml");CHECK(b->source_path().filename()=="B.yaml");
        CHECK(w->active_document()==b);CHECK(ctx->preview_realm.get()==preview);CHECK_FALSE(token.expired());
        CHECK(std::filesystem::exists("Assets/Realms/A.yaml"));CHECK(std::filesystem::exists("Assets/Realms/B.yaml"));
        CHECK(read_text("fixture.salixproj").find("Retained config")!=std::string::npos);
        CHECK_FALSE(std::filesystem::exists("fixture.salixproj.editor-workspace"));
    }

    // QA-006 teaching: Editor frame owns the order of pending edits, synchronization, event delivery and panel presentation. Actions must use the active context/identity and the correct render capability; headless UI/probe observations are not full-process or native pixel acceptance.
    // Observable (CHECK_FALSE): first->is_dirty().
    TEST_CASE("Realm failure retains dirty work and defers descriptor publication; retry uses saved baselines") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* first=w->active_document();
        ctx->editor_realm_manager->get_archetype(id(11))->name="Saved first";
        const auto descriptor=read_text("fixture.salixproj");
        state.request_realm_new_for_testing("Unnamed");frame();frame();
        REQUIRE(w->size()==2);const auto* second=w->active_document();
        ctx->project_config.project_data.project_name="Pending config";
        f.open("File");f.activate("Save Project");
        REQUIRE(state.submit_realm_form_for_testing("Race.yaml"));
        {std::ofstream out("Assets/Realms/Race.yaml");out<<"Entities: []";}
        frame();frame();INFO(state.realm_save_status_for_testing());
        CHECK(state.realm_save_status_for_testing().find("Save Project incomplete: configuration not saved")==0);
        CHECK_FALSE(first->is_dirty());CHECK(second->is_dirty());
        CHECK(read_text("Assets/Realms/Race.yaml")=="Entities: []");
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml").find("Saved first")!=std::string::npos);
        f.open("File");f.activate("Save Project");
        REQUIRE(state.submit_realm_form_for_testing("Recovered.yaml"));frame();frame();
        CHECK(state.realm_save_status_for_testing().find("Project saved:")==0);
        CHECK_FALSE(second->is_dirty());CHECK(read_text("fixture.salixproj").find("Pending config")!=std::string::npos);
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): w->active_document()->is_dirty().
    TEST_CASE("External descriptor edit reports incomplete even when all Realms are successfully saved") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        ctx->editor_realm_manager->get_archetype(id(11))->name="Saved Realm edit";
        ctx->project_config.project_data.project_name="Pending config";
        {std::ofstream out("fixture.salixproj",std::ios::app);out<<"# external edit\n";}
        const auto external=read_text("fixture.salixproj");
        f.open("File");f.activate("Save Project");frame();frame();
        INFO(state.realm_save_status_for_testing());
        CHECK(state.realm_save_status_for_testing().find("Save Project incomplete: configuration rejected:")==0);
        CHECK(state.realm_save_status_for_testing().find("changed outside")!=std::string::npos);
        CHECK_FALSE(w->active_document()->is_dirty());
        CHECK(read_text("Assets/Realms/start.yaml").find("Saved Realm edit")!=std::string::npos);
        CHECK(read_text("fixture.salixproj")==external);
        CHECK(ctx->project_config.project_data.project_name=="Pending config");
        CHECK_FALSE(std::filesystem::exists("fixture.salixproj.editor-workspace"));
    }
}

TEST_SUITE("CRI078b1_OpenProject") {
    using namespace EditorCri;
    // QA-006 teaching: Personal layout/preferences and project selection are distinct from authored Realm data. Picker actions are validated before replacing a project; cancellation or failed publication must leave current work.
    // Observable (CHECK): f.startup.f.gui.shown_dialog=="EditorChooseExistingProject".
    TEST_CASE("Editor File Open Project picker cancels and rejects invalid or already open targets without losing work") {
        Salix::Engine engine;StateMenuActionFixture f(&engine);
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        auto token=ctx->realm_edit_token();
        auto* entity=ctx->editor_realm_manager->get_archetype(id(11));REQUIRE(entity);
        entity->name="Retained";
        const auto original=read_text("Assets/Realms/start.yaml");
        const auto root=std::filesystem::current_path();
        f.open("File");f.activate("Open Project...");
        CHECK(f.startup.f.gui.shown_dialog=="EditorChooseExistingProject");
        auto* dialog=f.startup.f.gui.get_dialog("EditorChooseExistingProject");REQUIRE(dialog);
        CHECK(std::filesystem::equivalent(dialog->get_default_path(),root));
        auto old_callback=dialog->get_callback();REQUIRE(old_callback);
        Salix::FileDialogResult cancel{};old_callback(cancel);frame();
        CHECK_FALSE(state.close_project_requested_for_testing());
        f.open("File");f.activate("Open Project...");
        auto callback=dialog->get_callback();REQUIRE(callback);
        Salix::FileDialogResult invalid{};invalid.is_ok=true;
        invalid.file_path_name=(root/"missing.salixproj").string();
        old_callback(invalid); // Expired cancellation callback must do nothing.
        frame();CHECK_FALSE(state.close_project_requested_for_testing());
        // GuiProbe does not mark dialogs active; exercise the actual fresh
        // callback in a menu-only frame before ordinary update.
        f.open("File");f.activate("Open Project...");
        callback=dialog->get_callback();REQUIRE(callback);
        callback(invalid);frame();
        CHECK(state.realm_open_status_for_testing().find("Open Project rejected:")==0);
        state.select_open_project_for_testing((root/"fixture.salixproj").string());frame();
        CHECK(state.realm_open_status_for_testing().find("already open")!=std::string::npos);
        CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(w->active_document()->is_dirty());CHECK_FALSE(token.expired());
        CHECK(entity->name=="Retained");CHECK(engine.is_running());
        CHECK(read_text("Assets/Realms/start.yaml")==original);
    }

    // QA-006 teaching: Project configuration and authored document persistence are separately gated commands. Verify the selected file/form, dirty-state and failure result; saving one artifact does not authorize saving or discarding other work.
    // Observable (CHECK): state.realm_open_status_for_testing().find("Save Project")!=std::string::npos.
    TEST_CASE("Open Project rejects unsaved configuration and preserves it for explicit Save Project") {
        Salix::Engine engine;GuiFrame gui;StartupFixture startup;
        startup.f.init.engine=&engine;startup.enter();engine.is_running(true);
        auto& state=startup.f.state;
        auto frame=[&]{gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        const auto original=read_text("fixture.salixproj");
        ctx->project_config.project_data.project_name="Unsaved config";
        state.select_open_project_for_testing((std::filesystem::current_path()/"fixture.salixproj").string());frame();
        CHECK(state.realm_open_status_for_testing().find("Save Project")!=std::string::npos);
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK(ctx->project_config.project_data.project_name=="Unsaved config");
        CHECK(read_text("fixture.salixproj")==original);CHECK(engine.is_running());
    }
    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (REQUIRE_FALSE): editor->realm_workspace_for_testing()->active_document()->is_dirty().
    TEST_CASE("Native OpenGL Editor switches project after cancel, failed save and late invalidation") {
        namespace fs=std::filesystem;
        TempRealm first,second,storage;
        const auto root_a=fs::path(first.path()).parent_path();
        const auto root_b=fs::path(second.path()).parent_path();
        const auto a=root_a/"ProjectA.salixproj",b=root_b/"ProjectB.salixproj";
        const auto docs=fs::path(storage.path()).parent_path()/"Documents";
        REQUIRE(fs::create_directory(docs));
        const auto storage_paths=derive_user_storage_paths(docs,{});
        const auto navigation=storage_paths.preferences_directory/"ProjectNavigation.yaml";
        std::string error;
        REQUIRE(create_authored_project(a,error));
        REQUIRE(create_authored_project(b,error));
        const auto source_a=root_a/"Assets"/"Realms"/"Main.yaml";
        const auto source_b=root_b/"Assets"/"Realms"/"Main.yaml";
        const auto original_a=read_text(source_a.string()),original_b=read_text(source_b.string());
        const auto descriptor_a=read_text(a.string()),descriptor_b=read_text(b.string());
        struct Environment {
            fs::path cwd=fs::current_path(),root=Salix::g_project_root_path;
            ImGuiContext* imgui=ImGui::GetCurrentContext();
            ImGuiContext* input=ImGuiInputManager::get_context_for_testing();
            std::string video;bool had_video=false;
            Environment(){
                if(const char* value=SDL_getenv("SDL_VIDEODRIVER")){had_video=true;video=value;}
                SDL_Quit();SDL_setenv("SDL_VIDEODRIVER","windows",1);
            }
            ~Environment(){
                set_imgui_context(imgui);ImGui::SetCurrentContext(imgui);
                ImGuiInputManager::set_context_for_testing(input);
                Salix::g_project_root_path=root;
                std::error_code ec;fs::current_path(cwd,ec);
                SDL_Quit();
                if(had_video) SDL_setenv("SDL_VIDEODRIVER",video.c_str(),1);
                else _putenv_s("SDL_VIDEODRIVER","");
            }
        } environment;
        auto repo=fs::absolute(fs::path(__FILE__)).parent_path();
        while(!fs::exists(repo/"Assets"/"Shaders") && repo!=repo.parent_path())
            repo=repo.parent_path();
        REQUIRE(fs::exists(repo/"Assets"/"Shaders"));
        fs::current_path(repo);
        Salix::Engine engine(storage_paths);
        ApplicationConfig config;
        config.renderer_type=RendererType::OpenGL;
        config.gui_type=GuiType::ImGui;
        config.initial_state=AppStateType::Launch;
        config.window_config.title="CRI078 Open Project";
        config.window_config.width=960;config.window_config.height=640;
        REQUIRE(engine.initialize(config));
        auto* window=engine.get_renderer()->get_window();REQUIRE(window);
        auto* native_window=static_cast<SDL_Window*>(window->get_native_handle());REQUIRE(native_window);
        auto title=[&]{return std::string(SDL_GetWindowTitle(native_window));};
        CHECK(title()==config.window_config.title);
        struct Cleanup {
            Salix::Engine& engine;
            ~Cleanup(){
                // On failure, explicitly detach an Editor while services live.
                if(auto* state=engine.current_state_for_testing()) state->on_exit();
                engine.shutdown();
            }
        } cleanup{engine};
        auto* gui=engine.make_context().gui;REQUIRE(gui);
        auto* native=gui->get_context();REQUIRE(native);
        ImGui::SetCurrentContext(native);set_imgui_context(native);
        ImGuiInputManager::set_context_for_testing(native);
        ImGui::GetIO().IniFilename=nullptr;
        ImGui::GetIO().LogFilename=nullptr;
        ImGui::GetIO().ConfigFlags&=~ImGuiConfigFlags_ViewportsEnable;
        // Keep the Editor's initialization log in our owned temporary folder.
        fs::current_path(root_a);
        auto* projects=engine.make_context().project_manager;REQUIRE(projects);
        projects->remember_editor_project_directory(root_a.string());
        REQUIRE(fs::is_regular_file(navigation));
        const auto navigation_a=read_text(navigation.string());
        auto* gl=dynamic_cast<IRenderer3D*>(engine.get_renderer());REQUIRE(gl);
        auto* dummy=gl->get_active_camera();REQUIRE(dummy);
        auto enter=[&](const fs::path& path){
            projects->set_project_to_load(path.string());
            projects->set_loaded_project_directory(path.parent_path().string());
            Salix::g_project_root_path=path.parent_path();
            engine.switch_state(AppStateType::Editor);
            REQUIRE(engine.get_mode()==EngineMode::Editor);
            auto* state=dynamic_cast<EditorState*>(engine.current_state_for_testing());
            REQUIRE(state);
            INFO(state->realm_open_status_for_testing());
            REQUIRE(state->realm_workspace_for_testing());
            return state;
        };
        auto update=[&]{
            gui->new_frame();
            engine.get_event_manager()->process_queue();
            REQUIRE(engine.current_state_for_testing());
            engine.current_state_for_testing()->update(.016f);
        };
        auto frame=[&]{update();engine.present_frame_for_testing();};
        auto* editor=enter(a);frame();frame();
        CHECK(title()=="ProjectA - Main.yaml - CRI078 Open Project");
        auto* ctx=editor->get_context_for_testing();REQUIRE(ctx);
        auto token=ctx->realm_edit_token();
        REQUIRE_FALSE(editor->realm_workspace_for_testing()->active_document()->requires_close_confirmation());
        const auto session_a=root_a/"ProjectA.salixproj.editor-workspace";
        const auto session_b=root_b/"ProjectB.salixproj.editor-workspace";

        ctx->editor_realm_manager->get_archetype(id(11))->name="Saved Camera A";
        editor->select_open_project_for_testing(b.string());frame();
        REQUIRE(editor->exit_confirmation_for_testing());
        CHECK_FALSE(token.expired());
        editor->resolve_exit_for_testing(false,false);frame();
        CHECK_FALSE(editor->close_project_requested_for_testing());
        CHECK(ctx->editor_realm_manager->get_archetype(id(11))->name=="Saved Camera A");
        CHECK(read_text(source_a.string())==original_a);
        CHECK(read_text(navigation.string())==navigation_a);
        CHECK(title()=="ProjectA - Main.yaml* - CRI078 Open Project");
        // Unnamed document blocks Save All and Open, preserving successful saves.
        editor->request_realm_new_for_testing("Unnamed");frame();frame();
        REQUIRE(editor->realm_workspace_for_testing()->size()==2);
        CHECK(title()=="ProjectA - Unnamed (unsaved)* - CRI078 Open Project");
        editor->select_open_project_for_testing(b.string());frame();
        REQUIRE(editor->exit_confirmation_for_testing());
        editor->resolve_exit_for_testing(true,false);frame();
        REQUIRE(editor->exit_confirmation_for_testing());
        CHECK(engine.get_mode()==EngineMode::Editor);
        CHECK(editor->exit_status_for_testing().find("requires Save As")!=std::string::npos);
        editor->resolve_exit_for_testing(false,false);frame();
        CHECK_FALSE(editor->close_project_requested_for_testing());
        CHECK(read_text(source_a.string()).find("Saved Camera A")!=std::string::npos);
        editor->request_realm_save_for_testing((root_a/"Assets/Realms/Second.yaml").string());frame();frame();
        REQUIRE_FALSE(editor->realm_workspace_for_testing()->active_document()->is_dirty());
        CHECK(title()=="ProjectA - Second.yaml - CRI078 Open Project");
        editor->select_open_project_for_testing(b.string());update();
        REQUIRE(engine.return_to_launcher_pending_for_testing());
        REQUIRE(fs::remove(b));
        engine.present_frame_for_testing();
        CHECK(engine.get_mode()==EngineMode::Editor);
        CHECK_FALSE(fs::exists(session_a));
        frame();CHECK(engine.is_running());
        CHECK_FALSE(editor->close_project_requested_for_testing());
        CHECK(editor->exit_status_for_testing().find("interrupted")!=std::string::npos);
        CHECK(title()=="ProjectA - Second.yaml - CRI078 Open Project");
        CHECK(read_text(navigation.string())==navigation_a);
        {std::ofstream out(b,std::ios::binary);out<<descriptor_b;REQUIRE(out.good());}
        // Switch after explicit discard, preserving the just-saved source.
        const auto saved_a=read_text(source_a.string());
        const auto* workspace=editor->realm_workspace_for_testing();
        const auto first_id=workspace->documents().front()->id();
        editor->request_realm_activate_for_testing(first_id);frame();frame();
        CHECK(title()=="ProjectA - Main.yaml - CRI078 Open Project");
        REQUIRE(ctx->editor_realm_manager->get_archetype(id(11)));
        ctx->editor_realm_manager->get_archetype(id(11))->name="Discarded Camera A";
        auto final_token=ctx->realm_edit_token();
        editor->select_open_project_for_testing(b.string());frame();
        REQUIRE(editor->exit_confirmation_for_testing());
        editor->resolve_exit_for_testing(false,true);update();
        REQUIRE(engine.return_to_launcher_pending_for_testing());
        CHECK_FALSE(final_token.expired());
        engine.present_frame_for_testing();
        REQUIRE(engine.get_mode()==EngineMode::Launch);
        CHECK(final_token.expired());CHECK(gl->get_active_camera()==dummy);
        CHECK(title()==config.window_config.title);
        CHECK(projects->get_project_to_load().empty());CHECK(Salix::g_project_root_path.empty());
        CHECK(fs::is_regular_file(session_a));CHECK_FALSE(fs::exists(session_b));
        frame(); // One-shot automatic Launcher selection, no second click.
        REQUIRE(engine.get_mode()==EngineMode::Editor);
        auto* editor_b=dynamic_cast<EditorState*>(engine.current_state_for_testing());REQUIRE(editor_b);
        frame();frame();
        auto* ctx_b=editor_b->get_context_for_testing();REQUIRE(ctx_b);
        REQUIRE(editor_b->realm_workspace_for_testing());
        CHECK(title()=="ProjectB - Main.yaml - CRI078 Open Project");
        CHECK(ctx_b->editor_realm_manager->get_archetype(id(11))->name!="Saved Camera A");
        CHECK(fs::equivalent(Salix::g_project_root_path,root_b));
        CHECK(fs::equivalent(projects->editor_project_browse_directory(),root_b));
        {ProjectManager fresh(storage_paths);CHECK(fs::equivalent(fresh.editor_project_browse_directory(),root_b));}
        CHECK(read_text(navigation.string())!=navigation_a);
        CHECK(read_text(source_b.string())==original_b);
        CHECK(read_text(source_a.string())==saved_a);
        CHECK(read_text(a.string())==descriptor_a);CHECK(read_text(b.string())==descriptor_b);
        CHECK(engine.is_running());
        // Save All and Open succeeds with a named dirty Realm.
        REQUIRE(ctx_b->editor_realm_manager->get_archetype(id(11)));
        ctx_b->editor_realm_manager->get_archetype(id(11))->name="Saved Camera B";
        editor_b->select_open_project_for_testing(a.string());frame();
        REQUIRE(editor_b->exit_confirmation_for_testing());
        editor_b->resolve_exit_for_testing(true,false);update();
        REQUIRE(engine.return_to_launcher_pending_for_testing());
        engine.present_frame_for_testing();
        REQUIRE(engine.get_mode()==EngineMode::Launch);
        frame();REQUIRE(engine.get_mode()==EngineMode::Editor);
        auto* reopened=dynamic_cast<EditorState*>(engine.current_state_for_testing());REQUIRE(reopened);
        frame();frame();
        const auto* restored=reopened->realm_workspace_for_testing();REQUIRE(restored);
        CHECK(restored->size()==2);
        CHECK(title()=="ProjectA - Main.yaml - CRI078 Open Project");
        auto* restored_ctx=reopened->get_context_for_testing();REQUIRE(restored_ctx);
        REQUIRE(restored_ctx->editor_realm_manager->get_archetype(id(11)));
        CHECK(restored_ctx->editor_realm_manager->get_archetype(id(11))->name=="Saved Camera A");
        CHECK(read_text(source_b.string()).find("Saved Camera B")!=std::string::npos);
        CHECK(read_text(source_a.string())==saved_a);
        CHECK(read_text(a.string())==descriptor_a);CHECK(read_text(b.string())==descriptor_b);
        CHECK(fs::is_regular_file(session_b));
        CHECK(fs::equivalent(projects->editor_project_browse_directory(),root_a));
        {ProjectManager fresh(storage_paths);CHECK(fs::equivalent(fresh.editor_project_browse_directory(),root_a));}

        // Native New Project continuation, sharing the already initialized engine.
        const auto root_c=fs::path(storage.path()).parent_path()/"ProjectC";
        REQUIRE(fs::create_directory(root_c));
        const auto new_file=root_c/"ProjectC.salixproj";
        const auto navigation_before=read_text(navigation.string());
        auto retained_token=restored_ctx->realm_edit_token();
        restored_ctx->editor_realm_manager->get_archetype(id(11))->name="Save before creating C";
        reopened->select_new_project_for_testing(new_file.string());frame();
        REQUIRE(reopened->exit_confirmation_for_testing());
        CHECK(fs::is_empty(root_c));
        reopened->resolve_exit_for_testing(false,false);frame();
        CHECK_FALSE(reopened->close_project_requested_for_testing());
        CHECK(fs::is_empty(root_c));CHECK_FALSE(retained_token.expired());
        CHECK(read_text(navigation.string())==navigation_before);
        CHECK(read_text(source_a.string())==saved_a);
        // A late occupied destination must preserve the current session.
        reopened->select_new_project_for_testing(new_file.string());frame();
        REQUIRE(reopened->exit_confirmation_for_testing());
        {std::ofstream out(root_c/"occupied");out<<"keep";}
        reopened->resolve_exit_for_testing(false,true);frame();
        CHECK(engine.get_mode()==EngineMode::Editor);
        CHECK_FALSE(reopened->close_project_requested_for_testing());
        CHECK_FALSE(retained_token.expired());
        CHECK_FALSE(fs::exists(new_file));CHECK(read_text((root_c/"occupied").string())=="keep");
        CHECK(restored_ctx->editor_realm_manager->get_archetype(id(11))->name=="Save before creating C");
        CHECK(read_text(source_a.string())==saved_a);
        CHECK(read_text(navigation.string())==navigation_before);
        REQUIRE(fs::remove(root_c/"occupied"));
        reopened->select_new_project_for_testing(new_file.string());frame();
        REQUIRE(reopened->exit_confirmation_for_testing());CHECK(fs::is_empty(root_c));
        reopened->resolve_exit_for_testing(true,false);update();
        REQUIRE(engine.return_to_launcher_pending_for_testing());
        CHECK(fs::is_regular_file(new_file));CHECK_FALSE(retained_token.expired());
        CHECK(read_text(source_a.string()).find("Save before creating C")!=std::string::npos);
        engine.present_frame_for_testing();REQUIRE(engine.get_mode()==EngineMode::Launch);
        CHECK(retained_token.expired());frame();REQUIRE(engine.get_mode()==EngineMode::Editor);
        auto* editor_c=dynamic_cast<EditorState*>(engine.current_state_for_testing());REQUIRE(editor_c);
        frame();frame();REQUIRE(editor_c->realm_workspace_for_testing());
        CHECK(title()=="ProjectC - Main.yaml - CRI078 Open Project");
        CHECK(fs::equivalent(projects->editor_project_browse_directory(),root_c));
        CHECK(fs::is_regular_file(root_c/"Assets/Realms/Main.yaml"));
        CHECK(read_text(a.string())==descriptor_a);CHECK(read_text(b.string())==descriptor_b);
    }
}

TEST_SUITE("CRI078b1c_Preferences") {
    using namespace EditorCri;
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK): state.get_context_for_testing()==context.
    TEST_CASE("Editor Edit Preferences opens shared storage window without changing project or Realm") {
        StateMenuActionFixture f;
        auto& state=f.startup.f.state;
        auto* context=state.get_context_for_testing();REQUIRE(context);
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto descriptor=read_text("fixture.salixproj");
        const auto realm=read_text("Assets/Realms/start.yaml");
        f.open("Edit");f.activate("Preferences");frame();
        REQUIRE(ImGui::FindWindowByName("Preferences"));
        CHECK(ImGui::FindWindowByName("Preferences")->Active);
        CHECK(state.get_context_for_testing()==context);
        CHECK(f.startup.f.engine.is_running());
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml")==realm);
    }
}

TEST_SUITE("CRI078b2_PersonalLayout") {
    using namespace EditorCri;
    // QA-006 teaching: Personal layout/preferences and project selection are distinct from authored Realm data. Picker actions are validated before replacing a project; cancellation or failed publication must leave current work.
    // Observable (CHECK): read_text(current.string())==original.
    TEST_CASE("Editor restores and saves personal layout using injected storage independently of project layout") {
        namespace fs=std::filesystem;
        // Manager must outlive the EditorState and its explicit exit.
        std::unique_ptr<Salix::ProjectManager> projects;
        GuiFrame gui;StartupFixture startup;
        ImGui::GetIO().ConfigFlags|=ImGuiConfigFlags_DockingEnable;
        const auto root=fs::current_path();
        REQUIRE(fs::create_directory(root/"Documents"));
        const auto paths=Salix::derive_user_storage_paths(root/"Documents",root/"Local");
        const auto legacy=paths.cache_directory.parent_path()/"EditorLayout.v1";
        const auto current=paths.preferences_directory/"EditorLayout.v1";
        fs::create_directories(legacy.parent_path());
        std::string original="SALIX_EDITOR_LAYOUT_V1\n1 0\nL 0\n";
        for(int i=0;i<7;++i)
            original+=std::string("0 ")+(i>=1 && i<=3?"1":"0")+" 0.1 0.1 0.4 0.4 0 -1\n";
        {std::ofstream out(legacy,std::ios::binary);out<<original;out.close();REQUIRE(out.good());}
        projects=std::make_unique<Salix::ProjectManager>(paths);
        projects->set_project_to_load((root/"fixture.salixproj").string());
        projects->set_loaded_project_directory(root.string());
        startup.f.init.project_manager=projects.get();
        const auto descriptor=read_text("fixture.salixproj"),realm=read_text("Assets/Realms/start.yaml");
        startup.enter();
        CHECK_FALSE(fs::exists(current));
        auto& state=startup.f.state;
        auto frame=[&]{gui.frame([&]{state.update(.016f);});};
        frame();frame();
        REQUIRE(fs::is_regular_file(current));CHECK(read_text(current.string())==original);
        CHECK(state.layout_status_for_testing().find("Migrated")!=std::string::npos);
        auto* tree=state.get_panel_for_testing("World Tree Panel");REQUIRE(tree);CHECK_FALSE(tree->get_visibility());
        tree->set_visibility(true);state.request_layout_for_testing(true,true);frame();
        INFO(state.layout_status_for_testing());
        REQUIRE(state.layout_status_for_testing().find("Saved layout:")==0);
        const auto saved=read_text(current.string());CHECK(saved!=original);
        CHECK(read_text(legacy.string())==original);
        CHECK_FALSE(fs::exists("fixture.salixproj.editor-layout"));
        state.request_layout_for_testing(true,false);frame();
        CHECK(fs::is_regular_file("fixture.salixproj.editor-layout"));
        CHECK(read_text(current.string())==saved);
        CHECK(read_text("fixture.salixproj")==descriptor);CHECK(read_text("Assets/Realms/start.yaml")==realm);
        CHECK_FALSE(fs::exists(paths.preferences_directory/"ProjectNavigation.yaml"));
        CHECK_FALSE(fs::exists(paths.cache_directory));
    }
}

TEST_SUITE("CRI078b3_NewProject") {
    using namespace EditorCri;
    // QA-006 teaching: Personal layout/preferences and project selection are distinct from authored Realm data. Picker actions are validated before replacing a project; cancellation or failed publication must leave current work.
    // Observable (CHECK): f.startup.f.gui.shown_dialog=="EditorChooseNewProjectLocation".
    TEST_CASE("Editor New Project picker cancellation and invalid selections retain current work") {
        Salix::Engine engine;StateMenuActionFixture f(&engine);
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto root=std::filesystem::current_path(),target=root/"New";
        REQUIRE(std::filesystem::create_directory(target));
        const auto original=read_text("fixture.salixproj");
        f.open("File");f.activate("New Project...");
        CHECK(f.startup.f.gui.shown_dialog=="EditorChooseNewProjectLocation");
        auto* dialog=f.startup.f.gui.get_dialog("EditorChooseNewProjectLocation");REQUIRE(dialog);
        auto callback=dialog->get_callback();REQUIRE(callback);
        Salix::FileDialogResult cancel{};callback(cancel);frame();
        Salix::FileDialogResult selected{};selected.is_ok=true;selected.file_path_name=(target/"New.salixproj").string();
        callback(selected);frame();CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK(std::filesystem::is_empty(target));
        state.select_new_project_for_testing((root/"Existing.salixproj").string());frame();
        CHECK(state.realm_open_status_for_testing().find("empty project folder")!=std::string::npos);
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        ctx->project_config.project_data.project_name="Unsaved config";
        state.select_new_project_for_testing(selected.file_path_name);frame();
        CHECK(state.realm_open_status_for_testing().find("Save Project")!=std::string::npos);
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK(std::filesystem::is_empty(target));CHECK(read_text("fixture.salixproj")==original);
    }
}

TEST_SUITE("CRI078b4_ConfigurationProtection") {
    using namespace EditorCri;
    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): engine.is_running().
    TEST_CASE("File Exit retains modified configuration and permits explicit Save Project then exit") {
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        auto& engine=f.startup.f.engine;
        engine.is_running(true);
        auto token=ctx->realm_edit_token();
        const auto original=read_text("fixture.salixproj");
        const auto realm=read_text("Assets/Realms/start.yaml");
        ctx->project_config.project_data.project_name="Retained configuration";
        f.open("File");f.activate("Exit");frame();
        CHECK(engine.is_running());CHECK_FALSE(token.expired());
        CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(state.exit_status_for_testing().find("Save Project")!=std::string::npos);
        CHECK(ctx->project_config.project_data.project_name=="Retained configuration");
        CHECK(read_text("fixture.salixproj")==original);
        CHECK(read_text("Assets/Realms/start.yaml")==realm);
        CHECK_FALSE(std::filesystem::exists("fixture.salixproj.editor-workspace"));
        f.open("File");f.activate("Save Project");frame();frame();
        REQUIRE(state.realm_save_status_for_testing().find("Project saved:")==0);
        CHECK(read_text("fixture.salixproj").find("Retained configuration")!=std::string::npos);
        f.open("File");f.activate("Exit");frame();
        CHECK_FALSE(engine.is_running());CHECK(token.expired());
        CHECK(read_text("Assets/Realms/start.yaml")==realm);
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (REQUIRE_FALSE): workspace->active_document()->is_dirty().
    TEST_CASE("Close Project and native close reject unsaved configuration even when Realms are clean") {
        Salix::Engine engine;StateMenuActionFixture f(&engine);
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        auto token=ctx->realm_edit_token();
        const auto before=read_text("fixture.salixproj");
        const auto* workspace=state.realm_workspace_for_testing();REQUIRE(workspace);
        REQUIRE_FALSE(workspace->active_document()->is_dirty());
        ctx->project_config.project_data.project_name="Configuration only";
        f.open("File");f.activate("Close Project");frame();
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(state.exit_status_for_testing().find("Save Project")!=std::string::npos);
        CHECK(engine.is_running());CHECK_FALSE(token.expired());
        Salix::ApplicationEventListener listener;REQUIRE(listener.initialize(&engine));
        WindowCloseEvent close;listener.on_event(close);frame();
        CHECK(engine.is_running());CHECK_FALSE(token.expired());
        CHECK(state.exit_status_for_testing().find("Save Project")!=std::string::npos);
        CHECK(ctx->project_config.project_data.project_name=="Configuration only");
        CHECK(read_text("fixture.salixproj")==before);
        CHECK_FALSE(std::filesystem::exists("fixture.salixproj.editor-workspace"));
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK_FALSE): state.realm_workspace_for_testing()->active_document()->is_dirty().
    TEST_CASE("Late configuration change invalidates Realm discard consent and failed Save Project retains config") {
        Salix::Engine engine;StateMenuActionFixture f(&engine);
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        auto token=ctx->realm_edit_token();
        const auto realm=read_text("Assets/Realms/start.yaml");
        ctx->editor_realm_manager->get_archetype(id(11))->name="Dirty Realm";
        state.request_close_project_for_testing();frame();
        REQUIRE(state.exit_confirmation_for_testing());
        ctx->project_config.project_data.project_name="Late configuration";
        state.resolve_exit_for_testing(false,true);frame();
        CHECK_FALSE(state.close_project_requested_for_testing());
        CHECK_FALSE(state.exit_confirmation_for_testing());
        CHECK(state.exit_status_for_testing().find("Save Project")!=std::string::npos);
        CHECK(engine.is_running());CHECK_FALSE(token.expired());
        CHECK(read_text("Assets/Realms/start.yaml")==realm);
        CHECK(state.realm_workspace_for_testing()->active_document()->is_dirty());
        CHECK_FALSE(engine.return_to_launcher_pending_for_testing());
        // The existing descriptor conflict protection remains authoritative.
        {std::ofstream out("fixture.salixproj",std::ios::binary|std::ios::app);out<<"# external edit\n";}
        const auto external=read_text("fixture.salixproj");
        f.open("File");f.activate("Save Project");frame();frame();
        REQUIRE(state.realm_save_status_for_testing().find("configuration rejected")!=std::string::npos);
        CHECK(read_text("fixture.salixproj")==external);
        CHECK(ctx->project_config.project_data.project_name=="Late configuration");
        CHECK_FALSE(state.realm_workspace_for_testing()->active_document()->is_dirty());
        CHECK(read_text("Assets/Realms/start.yaml").find("Dirty Realm")!=std::string::npos);
        state.request_exit_for_testing();frame();
        CHECK(engine.is_running());CHECK_FALSE(token.expired());
        CHECK(state.exit_status_for_testing().find("Save Project")!=std::string::npos);
        CHECK(read_text("fixture.salixproj")==external);
        CHECK_FALSE(std::filesystem::exists("fixture.salixproj.editor-workspace"));
    }
}

TEST_SUITE("CRI078b5_SaveWorkspace") {
    using namespace EditorCri;
    // QA-006 teaching: Workspace persistence records saved document references and active selection only; unsaved authored work remains separate. Publication requires a stable session and no pending interactions; errors must retain live work.
    // Observable (CHECK_FALSE): restored->active_document()->is_dirty().
    TEST_CASE("File Save Workspace stores named references and active selection without saving authored changes") {
        namespace fs=std::filesystem;
        StateMenuActionFixture f;
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto root=fs::current_path();
        const auto target=root/"Assets/Realms/Second.yaml";
        const auto session=root/"fixture.salixproj.editor-workspace";
        {std::ofstream out(target,std::ios::binary);out<<"Settings: {name: Second}\nEntities: [{id: 11, name: Saved Second}]\n";}
        const auto source=read_text(target.string());
        const auto initial=read_text("Assets/Realms/start.yaml");
        const auto descriptor=read_text("fixture.salixproj");
        const auto* workspace=state.realm_workspace_for_testing();REQUIRE(workspace);
        const auto start_id=workspace->active_document()->id();
        state.request_realm_open_for_testing(target.string());frame();
        REQUIRE(workspace->size()==2);
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        REQUIRE(ctx->editor_realm_manager->get_archetype(id(11)));
        ctx->editor_realm_manager->get_archetype(id(11))->name="Unsaved Second";
        ctx->project_config.project_data.project_name="Unsaved Configuration";
        const auto* active=workspace->active_document();
        REQUIRE(active->is_dirty());
        auto token=ctx->realm_edit_token();
        f.open("File");f.activate("Save Workspace");
        CHECK_FALSE(fs::exists(session));
        frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(state.realm_save_status_for_testing().find("Workspace saved:")==0);
        REQUIRE(fs::is_regular_file(session));
        const auto saved=read_text(session.string());
        CHECK(saved=="SALIX_EDITOR_WORKSPACE_V1\n2 1\n\"start.yaml\"\n\"Second.yaml\"\n");
        CHECK(read_text(target.string())==source);
        CHECK(read_text("Assets/Realms/start.yaml")==initial);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK_FALSE(fs::exists("fixture.salixproj.editor-layout"));
        CHECK(active==workspace->active_document());CHECK(active->is_dirty());
        CHECK_FALSE(token.expired());
        CHECK(ctx->project_config.project_data.project_name=="Unsaved Configuration");
        // Save Project is not Save Workspace: it may save authored data,
        // but must not change the explicitly captured active selection.
        state.request_realm_activate_for_testing(start_id);frame();frame();
        REQUIRE(workspace->active_document()->id()==start_id);
        f.open("File");f.activate("Save Project");frame();frame();
        REQUIRE(state.realm_save_status_for_testing().find("Project saved:")==0);
        CHECK(read_text(session.string())==saved);
        CHECK(read_text(target.string()).find("Unsaved Second")!=std::string::npos);
        CHECK(read_text("fixture.salixproj").find("Unsaved Configuration")!=std::string::npos);
        state.on_exit();
        EditorState reopened;
        reopened.set_default_layout_file_for_testing((root/"test-default.layout").string());
        reopened.on_enter(f.startup.f.init);
        const auto* restored=reopened.realm_workspace_for_testing();REQUIRE(restored);
        REQUIRE(restored->size()==2);
        CHECK(restored->active_document()->source_path().filename()=="Second.yaml");
        CHECK_FALSE(restored->active_document()->is_dirty());
        reopened.on_exit();
    }

    // QA-006 teaching: Exit/close resolves current documents and configuration, pending queues and UI before authorizing state replacement. Cancel or stale discard consent retains work; explicit save and lease checks are distinct from native close delivery.
    // Observable (CHECK): status.find("Omitted unnamed Realm")!=std::string::npos.
    TEST_CASE("Save Workspace reports unnamed and changed sources as omissions without discarding them") {
        namespace fs=std::filesystem;
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto root=fs::current_path(),other=root/"Assets/Realms/Changed.yaml";
        {std::ofstream out(other,std::ios::binary);out<<"Settings: {name: Changed}\nEntities: []\n";}
        state.request_realm_open_for_testing(other.string());frame();
        const auto* workspace=state.realm_workspace_for_testing();REQUIRE(workspace);
        REQUIRE(workspace->size()==2);
        {std::ofstream out(other,std::ios::binary|std::ios::app);out<<"# external change\n";}
        const auto changed=read_text(other.string()),descriptor=read_text("fixture.salixproj");
        state.request_realm_new_for_testing("Unsaved");frame();
        REQUIRE(workspace->size()==3);
        const auto* active=workspace->active_document();REQUIRE(active);REQUIRE(active->is_dirty());
        f.open("File");f.activate("Save Workspace");frame();
        const auto status=state.realm_save_status_for_testing();
        INFO(status);REQUIRE(status.find("Workspace saved:")==0);
        CHECK(status.find("Omitted unnamed Realm")!=std::string::npos);
        CHECK(status.find("Omitted changed or missing source")!=std::string::npos);
        CHECK(read_text("fixture.salixproj.editor-workspace")=="SALIX_EDITOR_WORKSPACE_V1\n1 0\n\"start.yaml\"\n");
        CHECK(read_text(other.string())==changed);CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(workspace->size()==3);CHECK(workspace->active_document()==active);CHECK(active->is_dirty());
        CHECK_FALSE(fs::exists("Assets/Realms/Unsaved.yaml"));
    }

    // QA-006 teaching: The EditorState fixture checks session/UI state and explicit command outcome, preserving borrowed service lifetime and separate authored/runtime data.
    // Observable (CHECK): state.realm_save_status_for_testing().find("Save Workspace rejected:")==0.
    TEST_CASE("Save Workspace reports publication failure without modifying live work or obstructing directory") {
        namespace fs=std::filesystem;
        StateMenuActionFixture f;auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto session=fs::current_path()/"fixture.salixproj.editor-workspace";
        REQUIRE(fs::create_directory(session));
        {std::ofstream out(session/"keep",std::ios::binary);out<<"retained";}
        const auto source=read_text("Assets/Realms/start.yaml"),descriptor=read_text("fixture.salixproj");
        auto* ctx=state.get_context_for_testing();REQUIRE(ctx);
        auto* entity=ctx->editor_realm_manager->get_archetype(id(11));REQUIRE(entity);
        entity->name="Retained work";
        auto token=ctx->realm_edit_token();
        f.open("File");f.activate("Save Workspace");frame();
        INFO(state.realm_save_status_for_testing());
        CHECK(state.realm_save_status_for_testing().find("Save Workspace rejected:")==0);
        CHECK(fs::is_directory(session));CHECK(read_text((session/"keep").string())=="retained");
        CHECK(read_text("Assets/Realms/start.yaml")==source);CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(entity->name=="Retained work");CHECK_FALSE(token.expired());
        CHECK(state.realm_workspace_for_testing()->active_document()->is_dirty());
        CHECK(f.startup.f.engine.is_running());
    }
}

TEST_SUITE("CRI078b6_WorkspacePreferences") {
    using namespace EditorCri;
    // QA-006 teaching: Workspace persistence records saved document references and active selection only; unsaved authored work remains separate. Publication requires a stable session and no pending interactions; errors must retain live work.
    // Observable (REQUIRE_FALSE): f.startup.f.engine.is_running().
    TEST_CASE("Disabled automatic workspace policy keeps explicit snapshot and starts at declared Realm until reenabled") {
        namespace fs=std::filesystem;
        TempRealm storage;
        const auto docs=fs::path(storage.path()).parent_path()/"Documents";
        REQUIRE(fs::create_directory(docs));
        const auto paths=Salix::derive_user_storage_paths(docs,{});
        Salix::ProjectManager projects(paths);
        REQUIRE(projects.set_workspace_persistence(false));
        StateMenuActionFixture f(nullptr,&projects);
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto root=fs::current_path(),second=root/"Assets/Realms/Second.yaml";
        const auto session=root/"fixture.salixproj.editor-workspace";
        {std::ofstream out(second,std::ios::binary);out<<"Settings: {name: Second}\nEntities: []\n";}
        const auto descriptor=read_text("fixture.salixproj"),realm=read_text("Assets/Realms/start.yaml");
        const auto* workspace=state.realm_workspace_for_testing();REQUIRE(workspace);
        const auto start=workspace->active_document()->id();
        state.request_realm_open_for_testing(second.string());frame();REQUIRE(workspace->size()==2);
        f.open("File");f.activate("Save Workspace");frame();
        REQUIRE(state.realm_save_status_for_testing().find("Workspace saved:")==0);
        const auto saved=read_text(session.string());
        CHECK(saved.find("\"Second.yaml\"")!=std::string::npos);
        state.request_realm_activate_for_testing(start);frame();frame();
        REQUIRE(workspace->active_document()->id()==start);
        state.request_exit_for_testing();frame();
        REQUIRE_FALSE(f.startup.f.engine.is_running());
        CHECK(read_text(session.string())==saved);
        state.on_exit();
        EditorState disabled;disabled.on_enter(f.startup.f.init);
        const auto* fallback=disabled.realm_workspace_for_testing();REQUIRE(fallback);
        REQUIRE(fallback->size()==1);
        CHECK(fallback->active_document()->source_path().filename()=="start.yaml");
        CHECK(read_text(session.string())==saved);
        disabled.on_exit();
        REQUIRE(projects.set_workspace_persistence(true));
        EditorState enabled;enabled.on_enter(f.startup.f.init);
        const auto* restored=enabled.realm_workspace_for_testing();REQUIRE(restored);
        REQUIRE(restored->size()==2);
        CHECK(restored->active_document()->source_path().filename()=="Second.yaml");
        CHECK(read_text(session.string())==saved);
        CHECK(read_text("fixture.salixproj")==descriptor);CHECK(read_text("Assets/Realms/start.yaml")==realm);
        CHECK_FALSE(fs::exists(paths.preferences_directory/"ProjectNavigation.yaml"));
        enabled.on_exit();
    }
}

TEST_SUITE("CRI078c2_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): doc->is_dirty().
    TEST_CASE("Actual menu creates a native YAML Realm and restores its saved identity") {
        namespace fs=std::filesystem;
        StateMenuActionFixture f;
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* initial=w->active_document();REQUIRE(initial);
        const auto descriptor=read_text("fixture.salixproj"),legacy=read_text("Assets/Realms/start.yaml");
        f.open("File");f.activate("New Realm...");
        REQUIRE(state.realm_form_for_testing()=="New");
        REQUIRE(state.submit_realm_form_for_testing("Native Realm"));frame();frame();
        REQUIRE(w->size()==2);
        const auto* doc=w->active_document();REQUIRE(doc!=initial);
        f.open("File");f.activate("Save Realm");
        REQUIRE(state.realm_form_for_testing()=="SaveAs");
        REQUIRE(state.submit_realm_form_for_testing("Native.realmy"));frame();frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(doc->has_saved_source());
        CHECK_FALSE(doc->is_dirty());
        REQUIRE_FALSE(doc->document_guid().empty());
        const auto guid=doc->document_guid(),saved=read_text("Assets/Realms/Native.realmy");
        CHECK(w->active_document()==doc);
        f.open("File");f.activate("Open Realm...");
        REQUIRE(state.submit_realm_form_for_testing("start.yaml"));frame();frame();
        REQUIRE(w->active_document()==initial);
        f.open("File");f.activate("Open Realm...");
        REQUIRE(state.submit_realm_form_for_testing("Native.realmy"));frame();frame();
        REQUIRE(w->active_document()==doc);CHECK(w->size()==2);
        f.open("File");f.activate("Save Workspace");frame();
        REQUIRE(state.realm_save_status_for_testing().find("Workspace saved:")==0);
        state.on_exit();
        EditorState reopened;
        reopened.set_default_layout_file_for_testing((fs::current_path()/"test-default.layout").string());
        reopened.on_enter(f.startup.f.init);
        const auto* restored=reopened.realm_workspace_for_testing();REQUIRE(restored);
        REQUIRE(restored->size()==2);
        CHECK(restored->active_document()->source_path().filename()=="Native.realmy");
        CHECK(restored->active_document()->document_guid()==guid);
        CHECK_FALSE(restored->active_document()->is_dirty());
        CHECK(read_text("Assets/Realms/Native.realmy")==saved);
        CHECK(read_text("Assets/Realms/start.yaml")==legacy);
        CHECK(read_text("fixture.salixproj")==descriptor);
        reopened.on_exit();
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): w->active_document()->is_dirty().
    TEST_CASE("Declared native starting Realm binds strict authored model and captured GUID") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        auto descriptor=read_text("fixture.salixproj");
        const auto pos=descriptor.find("Assets/Realms/start.yaml");
        REQUIRE(pos!=std::string::npos);
        descriptor.replace(pos,std::string("Assets/Realms/start.yaml").size(),"Assets/Realms/start.rlmy");
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        std::string error;
        const auto bytes=encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Native Startup}\nEntities: [{name: Startup, id: 11}]\n"),
            guid,error);
        REQUIRE(bytes.has_value());
        {std::ofstream out("fixture.salixproj",std::ios::binary|std::ios::trunc);out<<descriptor;out.close();REQUIRE(out.good());}
        {std::ofstream out("Assets/Realms/start.rlmy",std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        s.f.state.set_default_layout_file_for_testing((fs::current_path()/"test-default.layout").string());
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==1);
        REQUIRE(w->active_document());
        CHECK(w->active_document()->document_guid()==guid);
        CHECK(w->active_document()->source_bytes()==*bytes);
        CHECK(w->active_document()->name()=="Native Startup");
        CHECK_FALSE(w->active_document()->is_dirty());
        auto* ctx=s.f.state.get_context_for_testing();REQUIRE(ctx);
        CHECK(&w->active_document()->manager()==ctx->editor_realm_manager.get());
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.rlmy")==*bytes);
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK): s.f.state.get_context_for_testing()==nullptr.
    TEST_CASE("Malformed native starting graph rejects before Editor context construction") {
        GuiFrame gui;StartupFixture s;
        const auto root_before=Salix::g_project_root_path;
        auto descriptor=read_text("fixture.salixproj");
        const auto pos=descriptor.find("Assets/Realms/start.yaml");
        REQUIRE(pos!=std::string::npos);
        descriptor.replace(pos,std::string("Assets/Realms/start.yaml").size(),"Assets/Realms/bad.realmy");
        std::string error;
        const auto bytes=encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Bad}\nEntities: [{name: Orphan, id: 11, parent: 99}]\n"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out("fixture.salixproj",std::ios::binary|std::ios::trunc);out<<descriptor;out.close();REQUIRE(out.good());}
        {std::ofstream out("Assets/Realms/bad.realmy",std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        s.enter();
        CHECK(s.f.state.get_context_for_testing()==nullptr);
        CHECK(s.f.state.realm_workspace_for_testing()==nullptr);
        CHECK(s.log().find("Native Realm startup rejected")!=std::string::npos);
        CHECK(s.renderer.creates==0);
        CHECK(Salix::g_project_root_path==root_before);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/bad.realmy")==*bytes);
    }
}

TEST_SUITE("CRI078c3_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): doc->is_dirty().
    TEST_CASE("Actual menu creates a native binary Realm and restores its saved identity") {
        namespace fs=std::filesystem;
        StateMenuActionFixture f;
        auto& state=f.startup.f.state;
        auto frame=[&]{f.gui.frame([&]{state.update(.016f);});};
        frame();frame();
        const auto* w=state.realm_workspace_for_testing();REQUIRE(w);
        const auto* initial=w->active_document();REQUIRE(initial);
        const auto descriptor=read_text("fixture.salixproj"),legacy=read_text("Assets/Realms/start.yaml");
        f.open("File");f.activate("New Realm...");
        REQUIRE(state.realm_form_for_testing()=="New");
        REQUIRE(state.submit_realm_form_for_testing("Native Realm"));frame();frame();
        REQUIRE(w->size()==2);
        const auto* doc=w->active_document();REQUIRE(doc!=initial);
        f.open("File");f.activate("Save Realm");
        REQUIRE(state.realm_form_for_testing()=="SaveAs");
        REQUIRE(state.submit_realm_form_for_testing("Native.realm"));frame();frame();
        INFO(state.realm_save_status_for_testing());
        REQUIRE(doc->has_saved_source());
        CHECK_FALSE(doc->is_dirty());
        REQUIRE_FALSE(doc->document_guid().empty());
        const auto guid=doc->document_guid(),saved=read_text("Assets/Realms/Native.realm");
        CHECK(w->active_document()==doc);
        f.open("File");f.activate("Open Realm...");
        REQUIRE(state.submit_realm_form_for_testing("start.yaml"));frame();frame();
        REQUIRE(w->active_document()==initial);
        f.open("File");f.activate("Open Realm...");
        REQUIRE(state.submit_realm_form_for_testing("Native.realm"));frame();frame();
        REQUIRE(w->active_document()==doc);CHECK(w->size()==2);
        f.open("File");f.activate("Save Workspace");frame();
        REQUIRE(state.realm_save_status_for_testing().find("Workspace saved:")==0);
        state.on_exit();
        EditorState reopened;
        reopened.set_default_layout_file_for_testing((fs::current_path()/"test-default.layout").string());
        reopened.on_enter(f.startup.f.init);
        const auto* restored=reopened.realm_workspace_for_testing();REQUIRE(restored);
        REQUIRE(restored->size()==2);
        CHECK(restored->active_document()->source_path().filename()=="Native.realm");
        CHECK(restored->active_document()->document_guid()==guid);
        CHECK_FALSE(restored->active_document()->is_dirty());
        CHECK(read_text("Assets/Realms/Native.realm")==saved);
        CHECK(read_text("Assets/Realms/start.yaml")==legacy);
        CHECK(read_text("fixture.salixproj")==descriptor);
        reopened.on_exit();
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): w->active_document()->is_dirty().
    TEST_CASE("Declared binary starting Realm binds strict authored model and captured GUID") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        auto descriptor=read_text("fixture.salixproj");
        const auto pos=descriptor.find("Assets/Realms/start.yaml");
        REQUIRE(pos!=std::string::npos);
        descriptor.replace(pos,std::string("Assets/Realms/start.yaml").size(),"Assets/Realms/start.rlm");
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        std::string error;
        const auto bytes=encode_native_realm_binary(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Native Startup}\nEntities: [{name: Startup, id: 11}]\n"),
            guid,error);
        REQUIRE(bytes.has_value());
        {std::ofstream out("fixture.salixproj",std::ios::binary|std::ios::trunc);out<<descriptor;out.close();REQUIRE(out.good());}
        {std::ofstream out("Assets/Realms/start.rlm",std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        s.f.state.set_default_layout_file_for_testing((fs::current_path()/"test-default.layout").string());
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==1);
        REQUIRE(w->active_document());
        CHECK(w->active_document()->document_guid()==guid);
        CHECK(w->active_document()->source_bytes()==*bytes);
        CHECK(w->active_document()->name()=="Native Startup");
        CHECK_FALSE(w->active_document()->is_dirty());
        auto* ctx=s.f.state.get_context_for_testing();REQUIRE(ctx);
        CHECK(&w->active_document()->manager()==ctx->editor_realm_manager.get());
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.rlm")==*bytes);
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK): s.f.state.get_context_for_testing()==nullptr.
    TEST_CASE("Malformed binary starting graph rejects before Editor context construction") {
        GuiFrame gui;StartupFixture s;
        const auto root_before=Salix::g_project_root_path;
        auto descriptor=read_text("fixture.salixproj");
        const auto pos=descriptor.find("Assets/Realms/start.yaml");
        REQUIRE(pos!=std::string::npos);
        descriptor.replace(pos,std::string("Assets/Realms/start.yaml").size(),"Assets/Realms/bad.realm");
        std::string error;
        const auto bytes=encode_native_realm_binary(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Bad}\nEntities: [{name: Orphan, id: 11, parent: 99}]\n"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out("fixture.salixproj",std::ios::binary|std::ios::trunc);out<<descriptor;out.close();REQUIRE(out.good());}
        {std::ofstream out("Assets/Realms/bad.realm",std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        s.enter();
        CHECK(s.f.state.get_context_for_testing()==nullptr);
        CHECK(s.f.state.realm_workspace_for_testing()==nullptr);
        CHECK(s.log().find("Native Realm startup rejected")!=std::string::npos);
        CHECK(s.renderer.creates==0);
        CHECK(Salix::g_project_root_path==root_before);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/bad.realm")==*bytes);
    }
}

TEST_SUITE("CRI078c4_EditorState") {
    using namespace EditorCri;
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): w->active_document()->is_dirty().
    TEST_CASE("Explicit external binary Realm becomes active without changing declared startup") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto descriptor=read_text("fixture.salixproj"),startup=read_text("Assets/Realms/start.yaml");
        std::string error;
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        const auto bytes=encode_native_realm_binary(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: External}\nEntities: [{name: Chosen, id: 11}]"),guid,error);
        REQUIRE(bytes.has_value());
        const auto file=fs::current_path()/"Assets/Realms/Other.realm";
        {std::ofstream out(file,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(file).string(),error));
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==2);
        REQUIRE(w->active_document());
        CHECK(w->active_document()->document_guid()==guid);
        CHECK(w->active_document()->name()=="External");
        CHECK(w->active_document()->source_bytes()==*bytes);
        CHECK_FALSE(w->active_document()->is_dirty());
        CHECK(s.f.projects.consume_editor_realm_target().empty());
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml")==startup);
        CHECK(read_text("Assets/Realms/Other.realm")==*bytes);
    }
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): w->active_document()->is_dirty().
    TEST_CASE("Explicit external native YAML Realm activates with its GUID and leaves authored sources unchanged") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto descriptor=read_text("fixture.salixproj"),startup=read_text("Assets/Realms/start.yaml");
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        std::string error;
        const auto bytes=encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: External Native YAML}\nEntities: [{name: Chosen, id: 11}]"),
            guid,error);
        REQUIRE(bytes.has_value());
        const auto file=fs::current_path()/"Assets/Realms/Other.realmy";
        {std::ofstream out(file,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(file).string(),error));
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==2);
        REQUIRE(w->active_document());
        CHECK(w->active_document()->source_path().filename()=="Other.realmy");
        CHECK(w->active_document()->document_guid()==guid);
        CHECK(w->active_document()->name()=="External Native YAML");
        CHECK(w->active_document()->source_bytes()==*bytes);
        CHECK_FALSE(w->active_document()->is_dirty());
        CHECK(s.f.state.realm_open_status_for_testing().find("External Realm opened:")==0);
        CHECK(s.f.projects.consume_editor_realm_target().empty());
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml")==startup);
        CHECK(read_text("Assets/Realms/Other.realmy")==*bytes);
    }
    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK): w->active_document()->source_path().filename()=="start.yaml".
    TEST_CASE("Malformed native YAML graph is rejected after preflight while the declared workspace remains usable") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto descriptor=read_text("fixture.salixproj"),startup=read_text("Assets/Realms/start.yaml");
        std::string error;
        const auto malformed=encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1\nSettings: {name: Invalid}\nEntities: [{name: Orphan, id: 12, parent: 99}]"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(malformed.has_value());
        const auto file=fs::current_path()/"Assets/Realms/Malformed.realmy";
        {std::ofstream out(file,std::ios::binary);out<<*malformed;out.close();REQUIRE(out.good());}
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(file).string(),error));
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==1);
        REQUIRE(w->active_document());
        CHECK(w->active_document()->source_path().filename()=="start.yaml");
        CHECK(s.f.state.realm_open_status_for_testing().find("External Realm rejected:")==0);
        CHECK(s.f.projects.consume_editor_realm_target().empty());
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml")==startup);
        CHECK(read_text("Assets/Realms/Malformed.realmy")==*malformed);
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK): w->active_document()->source_path().filename()=="start.yaml".
    TEST_CASE("External Realm replaced after preflight is rejected without disturbing the startup Realm") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto descriptor=read_text("fixture.salixproj"),startup=read_text("Assets/Realms/start.yaml");
        std::string error;
        const auto valid=encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1\nSettings: {name: Before}\nEntities: []"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(valid.has_value());
        const auto file=fs::current_path()/"Assets/Realms/Changed.realmy";
        {std::ofstream out(file,std::ios::binary);out<<*valid;out.close();REQUIRE(out.good());}
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(file).string(),error));
        const std::string corrupted="Invalid authored bytes, not a native envelope\n";
        {std::ofstream out(file,std::ios::binary|std::ios::trunc);
         out<<corrupted;out.close();REQUIRE(out.good());}
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==1);
        REQUIRE(w->active_document());
        CHECK(w->active_document()->source_path().filename()=="start.yaml");
        CHECK(s.f.state.realm_open_status_for_testing().find("External Realm rejected:")==0);
        CHECK(s.f.projects.consume_editor_realm_target().empty());
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml")==startup);
        CHECK(read_text("Assets/Realms/Changed.realmy")==corrupted);
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK_FALSE): w->active_document()->is_dirty().
    TEST_CASE("External legacy authored YAML with realm suffix opens without conversion or descriptor changes") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto descriptor=read_text("fixture.salixproj"),startup=read_text("Assets/Realms/start.yaml");
        const std::string legacy="RealmFileVersion: 1\nSettings: {name: Legacy External}\nEntities: [{id: 11, name: Legacy}]\n";
        const auto file=fs::current_path()/"Assets/Realms/Legacy.realm";
        {std::ofstream out(file,std::ios::binary);out<<legacy;out.close();REQUIRE(out.good());}
        std::string error;
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(file).string(),error));
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==2);
        REQUIRE(w->active_document());
        CHECK(w->active_document()->source_path().filename()=="Legacy.realm");
        CHECK(w->active_document()->name()=="Legacy External");
        CHECK(w->active_document()->source_bytes()==legacy);
        CHECK_FALSE(w->active_document()->is_dirty());
        CHECK(s.f.state.realm_open_status_for_testing().find("External Realm opened:")==0);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml")==startup);
        CHECK(read_text("Assets/Realms/Legacy.realm")==legacy);
    }

    // QA-006 teaching: Authored workspace selection resolves the project, file format, captured source/GUID and strict graph before binding/staging preview. Explicit external selection has precedence but must not rewrite declared startup or session metadata. Rejected or changed input preserves a usable previous workspace.
    // Observable (CHECK): w->active_document()->source_path().filename()=="start.yaml".
    TEST_CASE("External malformed graph preserves the usable declared workspace") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto descriptor=read_text("fixture.salixproj");
        const auto file=fs::current_path()/"Assets/Realms/Bad.yaml";
        {std::ofstream out(file);out<<"Entities: [{name: Orphan, id: 12, parent: 99}]";out.close();REQUIRE(out.good());}
        std::string error;
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(file).string(),error));
        s.enter();
        const auto* w=s.f.state.realm_workspace_for_testing();REQUIRE(w);
        REQUIRE(w->size()==1);
        CHECK(w->active_document()->source_path().filename()=="start.yaml");
        CHECK(s.f.state.realm_open_status_for_testing().find("External Realm rejected:")==0);
        CHECK(s.f.projects.consume_editor_realm_target().empty());
        CHECK(read_text("fixture.salixproj")==descriptor);
    }
}

TEST_SUITE("CRI078c4_ExternalWorkspacePrecedence") {
    using namespace EditorCri;
    // QA-006 teaching: Workspace persistence records saved document references and active selection only; unsaved authored work remains separate. Publication requires a stable session and no pending interactions; errors must retain live work.
    // Observable (CHECK): workspace->active_document()->source_path().filename()=="Chosen.yaml".
    TEST_CASE("Explicit external Realm wins over remembered active document without rewriting session") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto root=fs::current_path();
        const auto remembered=root/"Assets/Realms/Remembered.yaml";
        const auto chosen=root/"Assets/Realms/Chosen.yaml";
        {std::ofstream out(remembered);out<<"Settings: {name: Remembered}\nEntities: []";out.close();REQUIRE(out.good());}
        {std::ofstream out(chosen);out<<"Settings: {name: Chosen}\nEntities: []";out.close();REQUIRE(out.good());}
        const auto session=root/"fixture.salixproj.editor-workspace";
        const std::string saved="SALIX_EDITOR_WORKSPACE_V1\n2 1\n\"start.yaml\"\n\"Remembered.yaml\"\n";
        {std::ofstream out(session,std::ios::binary);out<<saved;out.close();REQUIRE(out.good());}
        const auto descriptor=read_text("fixture.salixproj");
        std::string error;
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(chosen).string(),error));
        s.enter();
        const auto* workspace=s.f.state.realm_workspace_for_testing();REQUIRE(workspace);
        REQUIRE(workspace->size()==3);
        CHECK(workspace->active_document()->source_path().filename()=="Chosen.yaml");
        CHECK(workspace->active_document()->name()=="Chosen");
        CHECK(read_text(session.string())==saved);
        CHECK(read_text("fixture.salixproj")==descriptor);
    }
    // QA-006 teaching: Workspace persistence records saved document references and active selection only; unsaved authored work remains separate. Publication requires a stable session and no pending interactions; errors must retain live work.
    // Observable (CHECK_FALSE): workspace->active_document()->is_dirty().
    TEST_CASE("Explicit native YAML takes precedence over restored workspace without rewriting it") {
        namespace fs=std::filesystem;
        GuiFrame gui;StartupFixture s;
        const auto root=fs::current_path();
        const auto remembered=root/"Assets/Realms/Remembered.yaml";
        {std::ofstream out(remembered);out<<"Settings: {name: Remembered}\nEntities: []\n";out.close();REQUIRE(out.good());}
        std::string error;
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        const auto encoded=encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1\nSettings: {name: Selected Native}\nEntities: []"),
            guid,error);
        REQUIRE(encoded.has_value());
        const auto chosen=root/"Assets/Realms/Selected.realmy";
        {std::ofstream out(chosen,std::ios::binary);out<<*encoded;out.close();REQUIRE(out.good());}
        const auto session=root/"fixture.salixproj.editor-workspace";
        const std::string saved="SALIX_EDITOR_WORKSPACE_V1\n2 1\n\"start.yaml\"\n\"Remembered.yaml\"\n";
        {std::ofstream out(session,std::ios::binary);out<<saved;out.close();REQUIRE(out.good());}
        const auto descriptor=read_text("fixture.salixproj");
        const auto startup=read_text("Assets/Realms/start.yaml");
        REQUIRE(s.f.projects.select_editor_realm_target(fs::canonical(chosen).string(),error));
        s.enter();
        const auto* workspace=s.f.state.realm_workspace_for_testing();REQUIRE(workspace);
        REQUIRE(workspace->size()==3);
        REQUIRE(workspace->active_document());
        CHECK(workspace->active_document()->source_path().filename()=="Selected.realmy");
        CHECK(workspace->active_document()->document_guid()==guid);
        CHECK(workspace->active_document()->name()=="Selected Native");
        CHECK(workspace->active_document()->source_bytes()==*encoded);
        CHECK_FALSE(workspace->active_document()->is_dirty());
        CHECK(s.f.state.realm_open_status_for_testing().find("External Realm opened:")==0);
        CHECK(read_text(session.string())==saved);
        CHECK(read_text("fixture.salixproj")==descriptor);
        CHECK(read_text("Assets/Realms/start.yaml")==startup);
        CHECK(read_text("Assets/Realms/Selected.realmy")==*encoded);
    }
}
