#include <doctest.h>
#include <cstdlib>
#include <SDL.h>
#include <Salix/core/ApplicationConfig.h>
#include <Salix/core/Engine.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/window/WindowConfig.h>
#include <Salix/ecs/Transform.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <Tests/SalixEngine/mocking/rendering/MockITexture.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <memory>
#include <string>
#include <filesystem>
#include <atomic>
#include <limits>

TEST_SUITE("Salix::rendering::IRendererBatch1347") {
    TEST_CASE("renderer interface initialization captures requested window configuration") {
        MockIRenderer renderer;
        Salix::WindowConfig config;
        config.title = "Unit Renderer";
        config.width = 960;
        config.height = 540;
        Salix::IRenderer* interface_ptr = &renderer;
        CHECK(interface_ptr->initialize(config));
        CHECK(renderer.initialized);
        CHECK(renderer.initialize_calls == 1);
        CHECK(renderer.last_window_config.title == "Unit Renderer");
        CHECK(renderer.last_window_config.width == 960);
        CHECK(renderer.last_window_config.height == 540);
    }

    TEST_CASE("renderer interface initialization failure remains observable without backend") {
        MockIRenderer renderer;
        renderer.initialize_result = false;
        Salix::IRenderer* interface_ptr = &renderer;
        CHECK_FALSE(interface_ptr->initialize(Salix::WindowConfig{}));
        CHECK(renderer.initialize_calls == 1);
    }

    TEST_CASE("renderer frame lifecycle and spatial depth calls remain independently observable") {
        MockSpatialRenderer renderer;
        Salix::IRenderer3D* interface_ptr = &renderer;
        interface_ptr->begin_frame();
        interface_ptr->clear_depth_buffer();
        interface_ptr->clear();
        interface_ptr->end_frame();
        CHECK(renderer.begin_frame_calls == 1);
        CHECK(renderer.clear_depth_calls == 1);
        CHECK(renderer.clear_calls == 1);
        CHECK(renderer.end_frame_calls == 1);
    }

    TEST_CASE("renderer pixels per unit roundtrips through interface") {
        MockIRenderer renderer;
        Salix::IRenderer* interface_ptr = &renderer;
        interface_ptr->set_pixels_per_unit(64.0f);
        CHECK(interface_ptr->get_pixels_per_unit() == doctest::Approx(64.0f));
    }

    TEST_CASE("optional render target lifecycle preserves mock binding state") {
        MockTargetRenderer renderer;
        Salix::IRenderTargetProvider* interface_ptr = &renderer;
        const uint32_t id = interface_ptr->create_framebuffer(320, 180);
        CHECK(id == 1u);
        CHECK(renderer.last_framebuffer_width == 320);
        CHECK(renderer.last_framebuffer_height == 180);
        interface_ptr->bind_framebuffer(id);
        CHECK(interface_ptr->get_current_framebuffer_binding() == static_cast<GLint>(id));
        CHECK(interface_ptr->get_framebuffer_texture_id(id) == static_cast<ImTextureID>(1001u));
        interface_ptr->unbind_framebuffer();
        CHECK(interface_ptr->get_current_framebuffer_binding() == 0);
        interface_ptr->restore_framebuffer_binding(7);
        CHECK(interface_ptr->get_current_framebuffer_binding() == 7);
        interface_ptr->delete_framebuffer(id);
        CHECK(renderer.last_deleted_framebuffer == id);
    }

    TEST_CASE("renderer viewport and resize calls preserve independent dimensions") {
        MockIRenderer renderer;
        Salix::IRenderer* interface_ptr = &renderer;
        interface_ptr->set_viewport(10, 20, 800, 600);
        interface_ptr->on_window_resize(1920, 1080);
        CHECK(renderer.viewport_x == 10);
        CHECK(renderer.viewport_y == 20);
        CHECK(renderer.viewport_width == 800);
        CHECK(renderer.viewport_height == 600);
        CHECK(renderer.resized_width == 1920);
        CHECK(renderer.resized_height == 1080);
    }

    TEST_CASE("spatial renderer active camera is a nonowning interface reference") {
        MockSpatialRenderer renderer;
        MockICamera camera;
        Salix::IRenderer3D* interface_ptr = &renderer;
        interface_ptr->set_active_camera(&camera);
        CHECK(interface_ptr->get_active_camera() == &camera);
        interface_ptr->set_active_camera(nullptr);
        CHECK(interface_ptr->get_active_camera() == nullptr);
    }

    TEST_CASE("renderer texture loading records path and supports controlled failure") {
        MockIRenderer renderer;
        Salix::IRenderer* interface_ptr = &renderer;
        std::unique_ptr<Salix::ITexture> texture(interface_ptr->load_texture("Assets/Images/unit.png"));
        REQUIRE(texture != nullptr);
        CHECK(renderer.last_texture_path == "Assets/Images/unit.png");
        CHECK(renderer.load_texture_calls == 1);
        renderer.should_texture_load_fail = true;
        CHECK(interface_ptr->load_texture("Assets/Images/missing.png") == nullptr);
        CHECK(renderer.last_texture_path == "Assets/Images/missing.png");
        CHECK(renderer.load_texture_calls == 2);
    }

    TEST_CASE("renderer sprite draw records object identity and flip state") {
        MockIRenderer renderer;
        MockITexture texture;
        Salix::Transform transform;
        Salix::Color color{};
        Salix::IRenderer* interface_ptr = &renderer;
        interface_ptr->draw_sprite(&texture, &transform, color, Salix::SpriteFlip::Horizontal);
        CHECK(renderer.draw_sprite_call_count == 1);
        CHECK(renderer.last_texture == &texture);
        CHECK(renderer.last_transform == &transform);
        CHECK(renderer.last_flip_state == Salix::SpriteFlip::Horizontal);
    }

    TEST_CASE("spatial renderer line and sphere state remains isolated from backend implementation") {
        MockSpatialRenderer renderer;
        Salix::IRenderer3D* interface_ptr = &renderer;
        interface_ptr->set_line_width(3.5f);
        CHECK(interface_ptr->get_line_width() == doctest::Approx(3.5f));
        interface_ptr->draw_line(glm::vec3(0.0f), glm::vec3(1.0f), Salix::Color{});
        interface_ptr->draw_sphere(glm::vec3(0.0f), 4.0f, Salix::Color{}, 24);
        CHECK(renderer.draw_line_calls == 1);
        CHECK(renderer.draw_sphere_calls == 1);
        CHECK(renderer.last_sphere_radius == doctest::Approx(4.0f));
        CHECK(renderer.last_sphere_segments == 24);
    }
}

TEST_SUITE("Salix::rendering::IRendererBatch6647") {
    TEST_CASE("batch6647 fresh mock renderer exposes canonical pixels per unit and line width") {
        MockSpatialRenderer renderer;
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(100.0f));
        CHECK(renderer.get_line_width() == doctest::Approx(1.0f));
    }

    TEST_CASE("batch6647 negative pixels per unit roundtrips without normalization") {
        MockIRenderer renderer;
        renderer.set_pixels_per_unit(-66.47f);
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(-66.47f));
    }

    TEST_CASE("batch6647 zero line width roundtrips without changing pixels per unit") {
        MockSpatialRenderer renderer;
        renderer.set_line_width(0.0f);
        CHECK(renderer.get_line_width() == doctest::Approx(0.0f));
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(100.0f));
    }

    TEST_CASE("batch6647 framebuffer identifiers increment monotonically") {
        MockTargetRenderer renderer;
        const auto first = renderer.create_framebuffer(64, 47);
        const auto second = renderer.create_framebuffer(66, 46);
        CHECK(first == 1u);
        CHECK(second == 2u);
    }

    TEST_CASE("batch6647 framebuffer texture identifier is deterministic from framebuffer id") {
        MockTargetRenderer renderer;
        CHECK(renderer.get_framebuffer_texture_id(0u) == static_cast<ImTextureID>(1000u));
        CHECK(renderer.get_framebuffer_texture_id(47u) == static_cast<ImTextureID>(1047u));
    }

    TEST_CASE("batch6647 begin render pass binds requested framebuffer and records call") {
        MockTargetRenderer renderer;
        renderer.begin_render_pass(66u);
        CHECK(renderer.begin_render_pass_calls == 1);
        CHECK(renderer.get_current_framebuffer_binding() == 66);
    }

    TEST_CASE("batch6647 end render pass is independently observable") {
        MockTargetRenderer renderer;
        renderer.end_render_pass();
        renderer.end_render_pass();
        CHECK(renderer.end_render_pass_calls == 2);
    }

    TEST_CASE("batch6647 viewport accepts signed coordinates and zero extent") {
        MockIRenderer renderer;
        renderer.set_viewport(-66, 47, 0, 0);
        CHECK(renderer.viewport_x == -66);
        CHECK(renderer.viewport_y == 47);
        CHECK(renderer.viewport_width == 0);
        CHECK(renderer.viewport_height == 0);
    }

    TEST_CASE("batch6647 typed SDL access transports exact borrowed pointer") {
        MockSDLRenderer renderer;
        auto* native = reinterpret_cast<SDL_Renderer*>(static_cast<std::uintptr_t>(6647));
        renderer.native_renderer = native;
        Salix::ISDLRendererAccess* access = &renderer;
        CHECK(access->get_sdl_renderer() == native);
    }

    TEST_CASE("batch6647 draw texture records exact texture pointer and destination rectangle") {
        MockIRenderer renderer;
        MockITexture texture(66, 47, ImTextureID(6647));
        const Salix::Rect destination{-66, 47, 664, 7};
        renderer.draw_texture(&texture, destination);
        CHECK(renderer.draw_texture_calls == 1);
        CHECK(renderer.last_texture == &texture);
        CHECK(renderer.last_dest_rect == destination);
    }
}

namespace {
struct Batch7578RendererDriverGuard {
    bool had_video = false;
    bool had_render = false;
    std::string old_video;
    std::string old_render;
    Batch7578RendererDriverGuard() {
        if (const char* v = SDL_getenv("SDL_VIDEODRIVER")) { had_video = true; old_video = v; }
        if (const char* v = SDL_getenv("SDL_RENDER_DRIVER")) { had_render = true; old_render = v; }
        SDL_Quit();
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
        SDL_setenv("SDL_RENDER_DRIVER", "software", 1);
    }
    ~Batch7578RendererDriverGuard() {
        SDL_Quit();
        if (had_video) SDL_setenv("SDL_VIDEODRIVER", old_video.c_str(), 1); else _putenv_s("SDL_VIDEODRIVER", "");
        if (had_render) SDL_setenv("SDL_RENDER_DRIVER", old_render.c_str(), 1); else _putenv_s("SDL_RENDER_DRIVER", "");
    }
};

struct Batch7578SDLRendererProbe {
    Batch7578RendererDriverGuard driver;
    Salix::Engine engine;
    bool initialized = true;
    Batch7578SDLRendererProbe() {
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = Salix::GuiType::None;
        config.initial_state = Salix::AppStateType::None;
        initialized = engine.initialize(config);
    }
    ~Batch7578SDLRendererProbe() { engine.shutdown(); }
    Salix::IRenderer* renderer() { return engine.get_renderer(); }
};
}

TEST_SUITE("Salix::rendering::IRendererBatch7578") {
    TEST_CASE("batch7578 failed SDL initialization does not expose spatial depth or camera capability") {
        Batch7578SDLRendererProbe run; REQUIRE_FALSE(run.initialized); REQUIRE(run.renderer() != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer()) == nullptr);
    }
    TEST_CASE("batch7578 SDL common renderer does not expose spatial camera operations") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer()) == nullptr);
        CHECK(dynamic_cast<Salix::OpenGLRenderer*>(run.renderer()) == nullptr);
    }
    TEST_CASE("batch7578 failed SDL renderer does not expose render targets") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer()) == nullptr);
    }
    TEST_CASE("batch7578 SDL concrete viewport stub accepts arbitrary rectangle") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        CHECK_NOTHROW(run.renderer()->set_viewport(-75, 78, 757, 578));
    }
    TEST_CASE("batch7578 optional target binding restoration is observable") {
        MockTargetRenderer r; Salix::IRenderTargetProvider* targets = &r;
        targets->restore_framebuffer_binding(7578); CHECK(targets->get_current_framebuffer_binding() == 7578);
    }
    TEST_CASE("batch7578 optional target pass begins at selected binding") {
        MockTargetRenderer r; Salix::IRenderTargetProvider* targets = &r;
        targets->begin_render_pass(7578u); CHECK(r.begin_render_pass_calls == 1); CHECK(targets->get_current_framebuffer_binding() == 7578);
    }
    TEST_CASE("batch7578 optional target pass completion is observable") {
        MockTargetRenderer r; Salix::IRenderTargetProvider* targets = &r;
        targets->end_render_pass(); CHECK(r.end_render_pass_calls == 1);
    }
    TEST_CASE("batch7578 SDL pixels per unit is configurable before backend initialization") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        run.renderer()->set_pixels_per_unit(75.78f); CHECK(run.renderer()->get_pixels_per_unit() == doctest::Approx(75.78f));
    }
    TEST_CASE("batch7578 offscreen capability does not require spatial renderer") {
        MockTargetRenderer r; Salix::IRenderer* common = &r;
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(common) != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
    }
    TEST_CASE("batch7578 SDL renderer does not advertise spatial debug drawing") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer()) == nullptr);
    }
}

namespace {
struct Batch7678RendererNativeGuard {
    bool had_video = false;
    std::string old_video;
    Batch7678RendererNativeGuard() {
        if (const char* value = SDL_getenv("SDL_VIDEODRIVER")) { had_video = true; old_video = value; }
        SDL_Quit();
        SDL_setenv("SDL_VIDEODRIVER", "windows", 1);
        _putenv_s("SDL_RENDER_DRIVER", "");
    }
    ~Batch7678RendererNativeGuard() {
        SDL_Quit();
        if (had_video) SDL_setenv("SDL_VIDEODRIVER", old_video.c_str(), 1); else _putenv_s("SDL_VIDEODRIVER", "");
    }
};

struct Batch7678NativeSDLRenderer {
    Batch7678RendererNativeGuard driver;
    Salix::Engine engine;
    bool initialized = false;
    Batch7678NativeSDLRenderer() {
        Salix::ApplicationConfig config;
        config.renderer_type = Salix::RendererType::SDL;
        config.gui_type = Salix::GuiType::None;
        config.initial_state = Salix::AppStateType::Launch;
        config.window_config.title = "Batch7678 IRenderer";
        config.window_config.width = 96;
        config.window_config.height = 64;
        initialized = engine.initialize(config);
    }
    ~Batch7678NativeSDLRenderer() { engine.shutdown(); }
    Salix::IRenderer* renderer() { return engine.get_renderer(); }
};
}

TEST_SUITE("Salix::rendering::IRendererBatch7678") {
    TEST_CASE("batch7678 native SDL renderer exposes renderer and owned SDL window handles") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized); REQUIRE(run.renderer() != nullptr);
        auto* native = dynamic_cast<Salix::SDLRenderer*>(run.renderer()); REQUIRE(native != nullptr);
        CHECK(native->get_sdl_renderer() != nullptr);
        REQUIRE(run.renderer()->get_window() != nullptr);
        auto* native_window = static_cast<SDL_Window*>(run.renderer()->get_window()->get_native_handle());
        REQUIRE(native_window != nullptr);
        CHECK(native->get_sdl_window() == native_window);
    }
    TEST_CASE("batch7678 native SDL renderer clear executes against live backend") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->clear());
    }
    TEST_CASE("batch7678 native SDL renderer begin and end frame execute") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->begin_frame());
        CHECK_NOTHROW(run.renderer()->end_frame());
    }
    TEST_CASE("batch7678 native SDL renderer missing texture returns null") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK(run.renderer()->load_texture("__batch7678_missing_texture__.png") == nullptr);
    }
    TEST_CASE("batch7678 native SDL renderer null draw texture remains safe") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->draw_texture(nullptr, Salix::Rect{0,0,32,32}));
    }
    TEST_CASE("batch7678 native SDL renderer null sprite remains safe") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        Salix::Transform transform;
        CHECK_NOTHROW(run.renderer()->draw_sprite(nullptr, &transform, Salix::Color{}, Salix::SpriteFlip::Both));
    }
    TEST_CASE("batch7678 native SDL renderer positive resize updates logical backend") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->on_window_resize(80, 48));
    }
    TEST_CASE("batch7678 native SDL renderer lacks offscreen capability") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer()) == nullptr);
    }
    TEST_CASE("batch7678 initialized SDL remains common-only") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer()) == nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer()) == nullptr);
    }
    TEST_CASE("batch7678 native SDL renderer pixel density roundtrips") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        run.renderer()->set_pixels_per_unit(76.78f);
        CHECK(run.renderer()->get_pixels_per_unit() == doctest::Approx(76.78f));
    }
}

namespace {
std::filesystem::path batch7778_make_sdl_bmp(int w,int h){
    static std::atomic<unsigned> seq{0};auto path=std::filesystem::temp_directory_path()/("batch7778_renderer_"+std::to_string(++seq)+".bmp");
    SDL_Surface* s=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32);if(!s)return {};
    SDL_FillRect(s,nullptr,SDL_MapRGBA(s->format,40,80,120,255));if(SDL_SaveBMP(s,path.string().c_str())!=0)path.clear();SDL_FreeSurface(s);return path;
}
struct Batch7778TempFile{std::filesystem::path path;~Batch7778TempFile(){std::error_code ec;if(!path.empty())std::filesystem::remove(path,ec);}};
}

TEST_SUITE("Salix::rendering::IRendererBatch7778") {
    TEST_CASE("batch7778 native SDL renderer loads real BMP texture") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(3,2)};REQUIRE(!f.path.empty());std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK(t->get_width()==3);CHECK(t->get_height()==2); }
    TEST_CASE("batch7778 native SDL renderer loaded texture exposes ImGui id") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(2,2)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK(t->get_imgui_texture_id()!=static_cast<ImTextureID>(0)); }
    TEST_CASE("batch7778 native SDL renderer draws loaded texture") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(4,3)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,16,12})); }
    TEST_CASE("batch7778 native SDL renderer draws same texture twice") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(5,4)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->draw_texture(t.get(),Salix::Rect{1,2,20,16});CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{3,4,10,8})); }
    TEST_CASE("batch7778 native SDL renderer clear then texture draw remains safe") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(2,3)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->clear();CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,8,12})); }
    TEST_CASE("batch7778 native SDL renderer begin frame then texture draw remains safe") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(3,3)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->begin_frame();run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,9,9});CHECK_NOTHROW(run.renderer()->end_frame()); }
    TEST_CASE("batch7778 native SDL renderer preserves loaded texture dimensions after resize") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(6,2)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->on_window_resize(80,60);CHECK(t->get_width()==6);CHECK(t->get_height()==2); }
    TEST_CASE("batch7778 native SDL renderer loads two independent textures") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile a{batch7778_make_sdl_bmp(2,4)},b{batch7778_make_sdl_bmp(4,2)};std::unique_ptr<Salix::ITexture> ta(run.renderer()->load_texture(a.path.string().c_str())),tb(run.renderer()->load_texture(b.path.string().c_str()));REQUIRE(ta!=nullptr);REQUIRE(tb!=nullptr);CHECK(ta->get_imgui_texture_id()!=tb->get_imgui_texture_id()); }
    TEST_CASE("batch7778 native SDL renderer texture draws without offscreen capability") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(2,2)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer())==nullptr);CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,2,2})); }
    TEST_CASE("batch7778 native SDL renderer texture deletion occurs before engine teardown") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(1,1)};auto* t=run.renderer()->load_texture(f.path.string().c_str());REQUIRE(t!=nullptr);CHECK_NOTHROW(delete t); }
}

TEST_SUITE("Salix::rendering::IRendererBatch7878") {
    TEST_CASE("batch7878 DLL SDL renderer base OpenGL cast default is null") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);CHECK(dynamic_cast<Salix::OpenGLRenderer*>(run.renderer())==nullptr); }
    TEST_CASE("batch7878 initialized SDL renderer does not expose spatial matrix submission") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer())==nullptr); }
    TEST_CASE("batch7878 spatial matrix submission preserves texture and identity matrix") { MockSpatialRenderer r; MockITexture t; Salix::IRenderer3D* spatial=&r; const glm::mat4 model(1.0f); spatial->draw_sprite(&t,model,Salix::Color{}); CHECK(r.matrix_sprite_calls==1); CHECK(r.last_texture==&t); CHECK(r.last_model_matrix==model); CHECK(r.draw_sprite_call_count==0); }
    TEST_CASE("batch7878 spatial line width default is one") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; CHECK(spatial->get_line_width()==doctest::Approx(1.0f)); }
    TEST_CASE("batch7878 spatial sphere submission preserves default segments") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; spatial->draw_sphere(glm::vec3(0.0f),1.0f,Salix::Color{}); CHECK(r.draw_sphere_calls==1); CHECK(r.last_sphere_segments==16); CHECK(r.last_sphere_radius==doctest::Approx(1.0f)); }
    TEST_CASE("batch7878 spatial sphere submission preserves center and explicit segments") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; spatial->draw_sphere(glm::vec3(1.0f),2.0f,Salix::Color{},7); CHECK(r.draw_sphere_calls==1); CHECK(r.last_sphere_center==glm::vec3(1.0f)); CHECK(r.last_sphere_radius==doctest::Approx(2.0f)); CHECK(r.last_sphere_segments==7); }
    TEST_CASE("batch7878 spatial line style is isolated from common pixel density") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; spatial->set_line_width(7.878f); CHECK(spatial->get_line_width()==doctest::Approx(7.878f)); CHECK(spatial->get_pixels_per_unit()==doctest::Approx(100.0f)); }
    TEST_CASE("batch7878 spatial wire box submission preserves matrix") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; const glm::mat4 matrix(2.0f); spatial->draw_wire_box(matrix,Salix::Color{}); CHECK(r.draw_wire_box_calls==1); CHECK(r.last_wire_box_matrix==matrix); CHECK(r.draw_line_calls==0); }
    TEST_CASE("batch7878 spatial line submission preserves endpoints") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; const glm::vec3 a(-1.0f),b(2.0f); spatial->draw_line(a,b,Salix::Color{}); CHECK(r.draw_line_calls==1); CHECK(r.last_line_start==a); CHECK(r.last_line_end==b); CHECK(r.draw_wire_box_calls==0); }
    TEST_CASE("batch7878 spatial matrix submission preserves transformed matrix") { MockSpatialRenderer r; MockITexture t; Salix::IRenderer3D* spatial=&r; const glm::mat4 model(2.0f); spatial->draw_sprite(&t,model,Salix::Color{}); CHECK(r.matrix_sprite_calls==1); CHECK(r.last_model_matrix==model); CHECK(r.last_texture==&t); }
}


TEST_SUITE("Salix::rendering::IRendererBatch8578") {
    TEST_CASE("batch8578 concrete SDL renderer getter matches native renderer handle") {
        Batch7678NativeSDLRenderer run;
        REQUIRE(run.initialized);
        auto* concrete = dynamic_cast<Salix::SDLRenderer*>(run.renderer());
        REQUIRE(concrete != nullptr);
        auto* access = dynamic_cast<Salix::ISDLRendererAccess*>(run.renderer());
        REQUIRE(access != nullptr);
        auto* native_renderer = access->get_sdl_renderer();
        REQUIRE(native_renderer != nullptr);
        CHECK(concrete->get_sdl_renderer() == native_renderer);
    }
}

TEST_SUITE("Salix::rendering::IRendererBatch8678") {
    TEST_CASE("batch8678 forced SDL renderer creation failure clears owned window state") {
        Batch7678RendererNativeGuard driver;
        REQUIRE(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
        Salix::SDLRenderer::set_force_renderer_creation_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::SDLRenderer::set_force_renderer_creation_failure_for_testing(false); }
        } reset;
        Salix::SDLRenderer renderer;
        Salix::WindowConfig config;
        config.title = "Batch8678 SDL failure";
        config.width = 96;
        config.height = 64;
        CHECK_FALSE(renderer.initialize(config));
        CHECK(renderer.get_native_handle() == nullptr);
        CHECK(renderer.get_window() == nullptr);
        CHECK(renderer.get_sdl_window() == nullptr);
    }
}

// CRI072a: actual backbuffer output, before SDL_RenderPresent.
// Reuse the existing Windows-native SDL fixture and isolated BMP helper.
TEST_SUITE("CRI072a") {
    TEST_CASE("SDL texture drawing rejects invalid inputs before backend use") {
        Salix::SDLRenderer renderer;
        MockITexture foreign;
        Salix::IRenderer* common = &renderer;
        CHECK_NOTHROW(common->draw_texture(nullptr, Salix::Rect{0,0,16,16}));
        CHECK_NOTHROW(common->draw_texture(&foreign, Salix::Rect{0,0,16,16}));
    }

    TEST_CASE("SDL draws real texture pixels after rejecting a foreign texture") {
        Batch7678NativeSDLRenderer run;
        REQUIRE(run.initialized);
        auto* access = dynamic_cast<Salix::ISDLRendererAccess*>(run.renderer());
        REQUIRE(access != nullptr);
        SDL_Renderer* native = access->get_sdl_renderer();
        REQUIRE(native != nullptr);
        // Isolate the destination-rectangle contract from DPI/logical scaling.
        REQUIRE(SDL_RenderSetLogicalSize(native, 0, 0) == 0);
        REQUIRE(SDL_RenderSetViewport(native, nullptr) == 0);
        REQUIRE(SDL_RenderSetScale(native, 1.0f, 1.0f) == 0);
        int width = 0, height = 0;
        REQUIRE(SDL_GetRendererOutputSize(native, &width, &height) == 0);
        REQUIRE(width >= 32);
        REQUIRE(height >= 32);

        auto read_pixel = [&](int x, int y, Uint8 (&pixel)[4]) {
            SDL_Rect sample{x, y, 1, 1};
            REQUIRE(SDL_RenderReadPixels(native, &sample, SDL_PIXELFORMAT_RGBA32, pixel, 4) == 0);
        };
        Batch7778TempFile file{batch7778_make_sdl_bmp(4,4)};
        REQUIRE(!file.path.empty());
        std::unique_ptr<Salix::ITexture> texture(run.renderer()->load_texture(file.path.string().c_str()));
        REQUIRE(texture != nullptr);

        run.renderer()->clear();
        MockITexture foreign;
        run.renderer()->draw_texture(&foreign, Salix::Rect{0,0,16,16});
        Uint8 rejected[4]{};
        read_pixel(8,8,rejected);
        CHECK(rejected[0] == 0);
        CHECK(rejected[1] == 0);
        CHECK(rejected[2] == 0);

        run.renderer()->draw_texture(texture.get(), Salix::Rect{0,0,16,16});
        Uint8 inside[4]{}, outside[4]{};
        read_pixel(8,8,inside);
        read_pixel(24,24,outside);
        CHECK(inside[0] == 40);
        CHECK(inside[1] == 80);
        CHECK(inside[2] == 120);
        CHECK(outside[0] == 0);
        CHECK(outside[1] == 0);
        CHECK(outside[2] == 0);
    }
}

namespace {
    std::filesystem::path cri072b_quadrant_bmp() {
        auto path = batch7778_make_sdl_bmp(8,8);
        if (path.empty()) return {};
        SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32);
        if (!surface) { std::filesystem::remove(path); return {}; }
        const SDL_Rect rects[4] = {{0,0,4,4},{4,0,4,4},{0,4,4,4},{4,4,4,4}};
        const SDL_Color colors[4] = {{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,255,255}};
        bool ok = true;
        for (int i=0; i<4; ++i)
            ok = SDL_FillRect(surface, &rects[i],
                SDL_MapRGBA(surface->format, colors[i].r, colors[i].g, colors[i].b, 255)) == 0 && ok;
        ok = ok && SDL_SaveBMP(surface,path.string().c_str()) == 0;
        SDL_FreeSurface(surface);
        if (!ok) { std::filesystem::remove(path); return {}; }
        return path;
    }

    struct CRI072bSpriteFixture {
        Batch7678NativeSDLRenderer run;
        Batch7778TempFile file{};
        std::unique_ptr<Salix::ITexture> texture;
        SDL_Renderer* native = nullptr;
        int cx = 0, cy = 0;
        CRI072bSpriteFixture() {
            REQUIRE(run.initialized);
            auto* access = dynamic_cast<Salix::ISDLRendererAccess*>(run.renderer());
            REQUIRE(access);
            native = access->get_sdl_renderer();
            REQUIRE(native);
            REQUIRE(SDL_RenderSetLogicalSize(native,0,0) == 0);
            REQUIRE(SDL_RenderSetViewport(native,nullptr) == 0);
            REQUIRE(SDL_RenderSetScale(native,1.0f,1.0f) == 0);
            int w=0,h=0;
            REQUIRE(SDL_GetRendererOutputSize(native,&w,&h) == 0);
            REQUIRE(w>=64); REQUIRE(h>=48);
            cx=w/2; cy=h/2;
            file.path=cri072b_quadrant_bmp();
            REQUIRE(!file.path.empty());
            texture.reset(run.renderer()->load_texture(file.path.string().c_str()));
            REQUIRE(texture);
            run.renderer()->set_pixels_per_unit(10.0f);
            run.renderer()->clear();
        }
        void pixel(int x,int y,int r,int g,int b,int tolerance=0) {
            Uint8 rgba[4]{};
            SDL_Rect sample{x,y,1,1};
            REQUIRE(SDL_RenderReadPixels(native,&sample,SDL_PIXELFORMAT_RGBA32,rgba,4)==0);
            CHECK(std::abs(static_cast<int>(rgba[0])-r)<=tolerance);
            CHECK(std::abs(static_cast<int>(rgba[1])-g)<=tolerance);
            CHECK(std::abs(static_cast<int>(rgba[2])-b)<=tolerance);
        }
        void draw(const Salix::Transform& tr, Salix::SpriteFlip flip=Salix::SpriteFlip::None,
                  const Salix::Color& tint=Salix::Color{}) {
            run.renderer()->draw_sprite(texture.get(),&tr,tint,flip);
        }
    };
}

TEST_SUITE("CRI072b") {
    TEST_CASE("SDL sprite pixel density defaults to 100 and rejects invalid values") {
        Salix::SDLRenderer renderer;
        CHECK(renderer.get_pixels_per_unit()==doctest::Approx(100.0f));
        renderer.set_pixels_per_unit(10.0f);
        CHECK(renderer.get_pixels_per_unit()==doctest::Approx(10.0f));
        for (float value : {0.0f,-1.0f,std::numeric_limits<float>::infinity(),
                             std::numeric_limits<float>::quiet_NaN()}) {
            renderer.set_pixels_per_unit(value);
            CHECK(renderer.get_pixels_per_unit()==doctest::Approx(10.0f));
        }
    }

    TEST_CASE("SDL planar sprite draws scaled and translated pixels with correct orientation") {
        CRI072bSpriteFixture f;
        Salix::Transform tr;
        tr.set_position(1.0f,1.0f,0.0f);
        tr.set_scale(2.0f,2.0f,1.0f);
        const int x=f.cx+10, y=f.cy-10;
        SUBCASE("normal") {
            f.draw(tr);
            f.pixel(x-4,y-4,255,0,0); f.pixel(x+4,y-4,0,255,0);
            f.pixel(x-4,y+4,0,0,255); f.pixel(x+4,y+4,255,255,255);
        }
        SUBCASE("horizontal flip") {
            f.draw(tr,Salix::SpriteFlip::Horizontal);
            f.pixel(x-4,y-4,0,255,0); f.pixel(x+4,y-4,255,0,0);
        }
        SUBCASE("vertical flip") {
            f.draw(tr,Salix::SpriteFlip::Vertical);
            f.pixel(x-4,y-4,0,0,255); f.pixel(x+4,y-4,255,255,255);
        }
        SUBCASE("both flips") {
            f.draw(tr,Salix::SpriteFlip::Both);
            f.pixel(x-4,y-4,255,255,255); f.pixel(x+4,y+4,255,0,0);
        }
        SUBCASE("positive Z rotation is counterclockwise") {
            tr.set_rotation(0.0f,0.0f,90.0f);
            f.draw(tr);
            f.pixel(x-4,y+4,255,0,0); f.pixel(x-4,y-4,0,255,0);
        }
        SUBCASE("vertex tint and alpha blend") {
            f.draw(tr,Salix::SpriteFlip::None,Salix::Color{1.0f,0.0f,1.0f,0.5f});
            f.pixel(x+4,y+4,128,0,128,2);
        }
        f.pixel(x-10,y,0,0,0);
    }

    TEST_CASE("SDL sprite applies a planar parent transform and rejects invalid input") {
        CRI072bSpriteFixture f;
        Salix::Transform parent, child;
        child.set_parent(&parent);
        child.set_position(0.0f,0.0f,0.0f);
        child.set_scale(2.0f,2.0f,1.0f);
        parent.set_position(-1.0f,0.0f,0.0f);
        MockITexture foreign;
        f.run.renderer()->draw_sprite(&foreign,&child,Salix::Color{},Salix::SpriteFlip::None);
        f.run.renderer()->draw_sprite(f.texture.get(),nullptr,Salix::Color{},Salix::SpriteFlip::None);
        f.pixel(f.cx-14,f.cy-4,0,0,0);
        f.draw(child);
        f.pixel(f.cx-14,f.cy-4,255,0,0);
        f.pixel(f.cx-6,f.cy-4,0,255,0);
        f.run.renderer()->clear();
        child.set_rotation(90.0f,0.0f,0.0f);
        f.draw(child);
        f.pixel(f.cx-14,f.cy-4,0,0,0);
        f.pixel(f.cx-6,f.cy+4,0,0,0);
    }
}
