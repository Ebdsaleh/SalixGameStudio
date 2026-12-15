// QA-006: IRenderer.test.cpp is a deliberately mixed contract/integration suite. Early MockIRenderer/MockSpatialRenderer cases record virtual dispatch only; later SDLRenderer/Engine cases create a REAL Windows SDL video backend.
// Batch7578 forces dummy-video failure; Batch7678 and CRI072b native fixtures own Engine, SDL_Renderer, generated bitmap files and texture lifetimes. CRI072b calls SDL_RenderReadPixels to assert actual on-target pixel colors, unlike the mock-only cases.
// 3D interface probes, planar session/viewport fixtures and direct SDLRenderer APIs are cross-owner contract candidates under SGS-TEST-001 D1-D5; fixture proximity is not preapproval. Native tests below were NOT rerun for this documentation-only edit.
// Borrowed renderer/camera/texture pointers must not outlive their Engine/AssetManager fixture, and any planar session lease must release before native renderer teardown or next state.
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
    // QA-006 teaching: IRenderer::initialize transports exact requested WindowConfig title and dimensions to the fake; no SDL window is created here.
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

    // QA-006 teaching: Controlled initialization false return is exposed through virtual interface while the fake counts the attempted call.
    TEST_CASE("renderer interface initialization failure remains observable without backend") {
        MockIRenderer renderer;
        renderer.initialize_result = false;
        Salix::IRenderer* interface_ptr = &renderer;
        CHECK_FALSE(interface_ptr->initialize(Salix::WindowConfig{}));
        CHECK(renderer.initialize_calls == 1);
    }

    // QA-006 teaching: Separate frame, depth and spatial lifecycle counters make it possible to detect unintended combined operations in a mock.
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

    // QA-006 teaching: Pixels-per-unit setting is interface state; fake transport does not imply native sprite scaling.
    TEST_CASE("renderer pixels per unit roundtrips through interface") {
        MockIRenderer renderer;
        Salix::IRenderer* interface_ptr = &renderer;
        interface_ptr->set_pixels_per_unit(64.0f);
        CHECK(interface_ptr->get_pixels_per_unit() == doctest::Approx(64.0f));
    }

    // QA-006 teaching: Optional render target creation/binding is simulated by the fake and must keep its own target identity stable.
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

    // QA-006 teaching: Viewport and resize calls have separate arguments so they cannot silently overwrite each other.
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

    // QA-006 teaching: An active spatial camera is borrowed via the renderer interface, not owned or deleted by it.
    TEST_CASE("spatial renderer active camera is a nonowning interface reference") {
        MockSpatialRenderer renderer;
        MockICamera camera;
        Salix::IRenderer3D* interface_ptr = &renderer;
        interface_ptr->set_active_camera(&camera);
        CHECK(interface_ptr->get_active_camera() == &camera);
        interface_ptr->set_active_camera(nullptr);
        CHECK(interface_ptr->get_active_camera() == nullptr);
    }

    // QA-006 teaching: Texture load path is recorded through the mock and injection can return failure without touching files.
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

    // QA-006 teaching: Sprite draw captures borrowed texture/transform and the requested flip state without drawing pixels.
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

    // QA-006 teaching: Debug line/sphere state is supplied by MockSpatialRenderer, not asserted as a real 3D backend effect.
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
    // QA-006 teaching: New mock starts with deterministic PPU and debug line-width defaults for repeatable API contracts.
    TEST_CASE("batch6647 fresh mock renderer exposes canonical pixels per unit and line width") {
        MockSpatialRenderer renderer;
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(100.0f));
        CHECK(renderer.get_line_width() == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Negative PPU is representable in the mock but native rendering may validate/reject it separately.
    TEST_CASE("batch6647 negative pixels per unit roundtrips without normalization") {
        MockIRenderer renderer;
        renderer.set_pixels_per_unit(-66.47f);
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(-66.47f));
    }

    // QA-006 teaching: Zero line width can be set independently from pixel-density state in the fake.
    TEST_CASE("batch6647 zero line width roundtrips without changing pixels per unit") {
        MockSpatialRenderer renderer;
        renderer.set_line_width(0.0f);
        CHECK(renderer.get_line_width() == doctest::Approx(0.0f));
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(100.0f));
    }

    // QA-006 teaching: Mock framebuffer IDs increment for each created target rather than aliasing previous targets.
    TEST_CASE("batch6647 framebuffer identifiers increment monotonically") {
        MockTargetRenderer renderer;
        const auto first = renderer.create_framebuffer(64, 47);
        const auto second = renderer.create_framebuffer(66, 46);
        CHECK(first == 1u);
        CHECK(second == 2u);
    }

    // QA-006 teaching: Framebuffer texture ID derives deterministically from the fake target ID; it is not an allocated GPU attachment.
    TEST_CASE("batch6647 framebuffer texture identifier is deterministic from framebuffer id") {
        MockTargetRenderer renderer;
        CHECK(renderer.get_framebuffer_texture_id(0u) == static_cast<ImTextureID>(1000u));
        CHECK(renderer.get_framebuffer_texture_id(47u) == static_cast<ImTextureID>(1047u));
    }

    // QA-006 teaching: Beginning a mock render pass records the requested target binding without a real GPU framebuffer.
    TEST_CASE("batch6647 begin render pass binds requested framebuffer and records call") {
        MockTargetRenderer renderer;
        renderer.begin_render_pass(66u);
        CHECK(renderer.begin_render_pass_calls == 1);
        CHECK(renderer.get_current_framebuffer_binding() == 66);
    }

    // QA-006 teaching: End-render-pass call is counted separately and must not fabricate another begin call.
    TEST_CASE("batch6647 end render pass is independently observable") {
        MockTargetRenderer renderer;
        renderer.end_render_pass();
        renderer.end_render_pass();
        CHECK(renderer.end_render_pass_calls == 2);
    }

    // QA-006 teaching: Signed viewport offsets and zero extent are transported literally by the fake for boundary testing.
    TEST_CASE("batch6647 viewport accepts signed coordinates and zero extent") {
        MockIRenderer renderer;
        renderer.set_viewport(-66, 47, 0, 0);
        CHECK(renderer.viewport_x == -66);
        CHECK(renderer.viewport_y == 47);
        CHECK(renderer.viewport_width == 0);
        CHECK(renderer.viewport_height == 0);
    }

    // QA-006 teaching: Typed SDL renderer access returns the exact borrowed pointer stored in the fake, not a handle it owns.
    TEST_CASE("batch6647 typed SDL access transports exact borrowed pointer") {
        MockSDLRenderer renderer;
        auto* native = reinterpret_cast<SDL_Renderer*>(static_cast<std::uintptr_t>(6647));
        renderer.native_renderer = native;
        Salix::ISDLRendererAccess* access = &renderer;
        CHECK(access->get_sdl_renderer() == native);
    }

    // QA-006 teaching: draw_texture forwards the borrowed texture pointer and destination Rect exactly to the fake.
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
    // QA-006 teaching: With SDL dummy driver forced to fail initialization, returned common renderer cannot advertise depth/camera 3D interface.
    TEST_CASE("batch7578 failed SDL initialization does not expose spatial depth or camera capability") {
        Batch7578SDLRendererProbe run; REQUIRE_FALSE(run.initialized); REQUIRE(run.renderer() != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer()) == nullptr);
    }
    // QA-006 teaching: A common SDL renderer wrapper must not expose spatial camera methods through an accidental dynamic cast.
    TEST_CASE("batch7578 SDL common renderer does not expose spatial camera operations") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer()) == nullptr);
        CHECK(dynamic_cast<Salix::OpenGLRenderer*>(run.renderer()) == nullptr);
    }
    // QA-006 teaching: Failed SDL initialization cannot pretend an offscreen target capability has been created.
    TEST_CASE("batch7578 failed SDL renderer does not expose render targets") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer()) == nullptr);
    }
    // QA-006 teaching: Uninitialized SDL wrapper's viewport operation is safe even without a live backend handle.
    TEST_CASE("batch7578 SDL uninitialized viewport call remains safe") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        CHECK_NOTHROW(run.renderer()->set_viewport(-75, 78, 757, 578));
    }
    // QA-006 teaching: Optional target binding's restoration is observable at interface/failure-state boundary.
    TEST_CASE("batch7578 optional target binding restoration is observable") {
        MockTargetRenderer r; Salix::IRenderTargetProvider* targets = &r;
        targets->restore_framebuffer_binding(7578); CHECK(targets->get_current_framebuffer_binding() == 7578);
    }
    // QA-006 teaching: Beginning an optional offscreen pass records the selected binding without asserting pixels.
    TEST_CASE("batch7578 optional target pass begins at selected binding") {
        MockTargetRenderer r; Salix::IRenderTargetProvider* targets = &r;
        targets->begin_render_pass(7578u); CHECK(r.begin_render_pass_calls == 1); CHECK(targets->get_current_framebuffer_binding() == 7578);
    }
    // QA-006 teaching: Ending an optional offscreen pass is an independent lifecycle command.
    TEST_CASE("batch7578 optional target pass completion is observable") {
        MockTargetRenderer r; Salix::IRenderTargetProvider* targets = &r;
        targets->end_render_pass(); CHECK(r.end_render_pass_calls == 1);
    }
    // QA-006 teaching: PPU configuration can be applied before backend initialization; it is state, not a successful draw.
    TEST_CASE("batch7578 SDL pixels per unit is configurable before backend initialization") {
        Batch7578SDLRendererProbe run; REQUIRE(run.renderer() != nullptr);
        run.renderer()->set_pixels_per_unit(75.78f); CHECK(run.renderer()->get_pixels_per_unit() == doctest::Approx(75.78f));
    }
    // QA-006 teaching: Offscreen render-target capability and spatial 3D interface are orthogonal features.
    TEST_CASE("batch7578 offscreen capability does not require spatial renderer") {
        MockTargetRenderer r; Salix::IRenderer* common = &r;
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(common) != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
    }
    // QA-006 teaching: Common SDL renderer does not claim optional spatial wireframe/debug methods.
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
    // QA-006 teaching: Successful Windows SDL Engine setup yields real borrowed SDL_Renderer and SDL_Window handles from one owner.
    TEST_CASE("batch7678 native SDL renderer exposes renderer and owned SDL window handles") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized); REQUIRE(run.renderer() != nullptr);
        auto* native = dynamic_cast<Salix::SDLRenderer*>(run.renderer()); REQUIRE(native != nullptr);
        CHECK(native->get_sdl_renderer() != nullptr);
        REQUIRE(run.renderer()->get_window() != nullptr);
        auto* native_window = static_cast<SDL_Window*>(run.renderer()->get_window()->get_native_handle());
        REQUIRE(native_window != nullptr);
        CHECK(native->get_sdl_window() == native_window);
    }
    // QA-006 teaching: SDLRenderer clear executes on an initialized native backend, unlike the mock clear counter.
    TEST_CASE("batch7678 native SDL renderer clear executes against live backend") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->clear());
    }
    // QA-006 teaching: SDLRenderer begin/end-frame calls must remain safe against the real context.
    TEST_CASE("batch7678 native SDL renderer begin and end frame execute") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->begin_frame());
        CHECK_NOTHROW(run.renderer()->end_frame());
    }
    // QA-006 teaching: Native SDL load_texture rejects a missing file instead of returning a fake texture.
    TEST_CASE("batch7678 native SDL renderer missing texture returns null") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK(run.renderer()->load_texture("__batch7678_missing_texture__.png") == nullptr);
    }
    // QA-006 teaching: Null texture passed through the native draw_texture path must not crash.
    TEST_CASE("batch7678 native SDL renderer null draw texture remains safe") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->draw_texture(nullptr, Salix::Rect{0,0,32,32}));
    }
    // QA-006 teaching: Null sprite components are ignored safely in native renderer dispatch.
    TEST_CASE("batch7678 native SDL renderer null sprite remains safe") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        Salix::Transform transform;
        CHECK_NOTHROW(run.renderer()->draw_sprite(nullptr, &transform, Salix::Color{}, Salix::SpriteFlip::Both));
    }
    // QA-006 teaching: Positive resize updates renderer's live logical size without invalidating ownership.
    TEST_CASE("batch7678 native SDL renderer positive resize updates logical backend") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK_NOTHROW(run.renderer()->on_window_resize(80, 48));
    }
    // QA-006 teaching: SDL native backend does not expose unsupported offscreen render target interface.
    TEST_CASE("batch7678 native SDL renderer lacks offscreen capability") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer()) == nullptr);
    }
    // QA-006 teaching: Initialized SDL remains common renderer and must not advertise spatial 3D operations.
    TEST_CASE("batch7678 initialized SDL remains common-only") {
        Batch7678NativeSDLRenderer run; REQUIRE(run.initialized);
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer()) == nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer()) == nullptr);
    }
    // QA-006 teaching: Native SDL PPU can be changed and read back without loading textures.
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
    // QA-006 teaching: Generated temporary BMP loads as a real native SDL texture with its pixel dimensions.
    TEST_CASE("batch7778 native SDL renderer loads real BMP texture") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(3,2)};REQUIRE(!f.path.empty());std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK(t->get_width()==3);CHECK(t->get_height()==2); }
    // QA-006 teaching: Native SDL texture's nonzero ImGui ID is an opaque handle, not proof that ImGui owns it.
    TEST_CASE("batch7778 native SDL renderer loaded texture exposes ImGui id") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(2,2)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK(t->get_imgui_texture_id()!=static_cast<ImTextureID>(0)); }
    // QA-006 teaching: Native renderer accepts loaded temporary BMP through draw_texture without exceptions.
    TEST_CASE("batch7778 native SDL renderer draws loaded texture") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(4,3)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,16,12})); }
    // QA-006 teaching: Repeated draws with one loaded texture do not transfer ownership or invalidate it.
    TEST_CASE("batch7778 native SDL renderer draws same texture twice") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(5,4)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->draw_texture(t.get(),Salix::Rect{1,2,20,16});CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{3,4,10,8})); }
    // QA-006 teaching: Native clear followed by texture draw must be safe within the renderer lifecycle.
    TEST_CASE("batch7778 native SDL renderer clear then texture draw remains safe") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(2,3)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->clear();CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,8,12})); }
    // QA-006 teaching: Texture draw after begin_frame must not require a second texture allocation.
    TEST_CASE("batch7778 native SDL renderer begin frame then texture draw remains safe") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(3,3)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->begin_frame();run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,9,9});CHECK_NOTHROW(run.renderer()->end_frame()); }
    // QA-006 teaching: Resizing logical renderer does not change the loaded texture's source pixel width/height.
    TEST_CASE("batch7778 native SDL renderer preserves loaded texture dimensions after resize") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(6,2)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);run.renderer()->on_window_resize(80,60);CHECK(t->get_width()==6);CHECK(t->get_height()==2); }
    // QA-006 teaching: Two real BMP loads produce independently live ITexture objects under one renderer.
    TEST_CASE("batch7778 native SDL renderer loads two independent textures") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile a{batch7778_make_sdl_bmp(2,4)},b{batch7778_make_sdl_bmp(4,2)};std::unique_ptr<Salix::ITexture> ta(run.renderer()->load_texture(a.path.string().c_str())),tb(run.renderer()->load_texture(b.path.string().c_str()));REQUIRE(ta!=nullptr);REQUIRE(tb!=nullptr);CHECK(ta->get_imgui_texture_id()!=tb->get_imgui_texture_id()); }
    // QA-006 teaching: Direct SDL draw_texture does not imply offscreen-target capability support.
    TEST_CASE("batch7778 native SDL renderer texture draws without offscreen capability") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(2,2)};std::unique_ptr<Salix::ITexture> t(run.renderer()->load_texture(f.path.string().c_str()));REQUIRE(t!=nullptr);CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(run.renderer())==nullptr);CHECK_NOTHROW(run.renderer()->draw_texture(t.get(),Salix::Rect{0,0,2,2})); }
    // QA-006 teaching: Texture must be destroyed before Engine/SDL renderer teardown, not held as a dangling native handle.
    TEST_CASE("batch7778 native SDL renderer texture deletion occurs before engine teardown") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);Batch7778TempFile f{batch7778_make_sdl_bmp(1,1)};auto* t=run.renderer()->load_texture(f.path.string().c_str());REQUIRE(t!=nullptr);CHECK_NOTHROW(delete t); }
}

TEST_SUITE("Salix::rendering::IRendererBatch7878") {
    // QA-006 teaching: An SDL renderer must not cast as OpenGLRenderer merely because both implement IRenderer.
    TEST_CASE("batch7878 DLL SDL renderer base OpenGL cast default is null") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);CHECK(dynamic_cast<Salix::OpenGLRenderer*>(run.renderer())==nullptr); }
    // QA-006 teaching: Initialized SDL backend still does not support spatial matrix rendering through IRenderer3D.
    TEST_CASE("batch7878 initialized SDL renderer does not expose spatial matrix submission") { Batch7678NativeSDLRenderer run;REQUIRE(run.initialized);CHECK(dynamic_cast<Salix::IRenderer3D*>(run.renderer())==nullptr); }
    // QA-006 teaching: MockSpatialRenderer's matrix-sprite dispatch retains texture and model matrix without using legacy sprite call.
    TEST_CASE("batch7878 spatial matrix submission preserves texture and identity matrix") { MockSpatialRenderer r; MockITexture t; Salix::IRenderer3D* spatial=&r; const glm::mat4 model(1.0f); spatial->draw_sprite(&t,model,Salix::Color{}); CHECK(r.matrix_sprite_calls==1); CHECK(r.last_texture==&t); CHECK(r.last_model_matrix==model); CHECK(r.draw_sprite_call_count==0); }
    // QA-006 teaching: Spatial line-width default belongs to 3D debug interface and is not native pixel-density state.
    TEST_CASE("batch7878 spatial line width default is one") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; CHECK(spatial->get_line_width()==doctest::Approx(1.0f)); }
    // QA-006 teaching: Default sphere subdivision count and radius must reach the mock debug drawing hook.
    TEST_CASE("batch7878 spatial sphere submission preserves default segments") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; spatial->draw_sphere(glm::vec3(0.0f),1.0f,Salix::Color{}); CHECK(r.draw_sphere_calls==1); CHECK(r.last_sphere_segments==16); CHECK(r.last_sphere_radius==doctest::Approx(1.0f)); }
    // QA-006 teaching: Explicit sphere center, radius and segment count are forwarded without normalization.
    TEST_CASE("batch7878 spatial sphere submission preserves center and explicit segments") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; spatial->draw_sphere(glm::vec3(1.0f),2.0f,Salix::Color{},7); CHECK(r.draw_sphere_calls==1); CHECK(r.last_sphere_center==glm::vec3(1.0f)); CHECK(r.last_sphere_radius==doctest::Approx(2.0f)); CHECK(r.last_sphere_segments==7); }
    // QA-006 teaching: Spatial line width changes cannot rewrite shared PPU scaling state.
    TEST_CASE("batch7878 spatial line style is isolated from common pixel density") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; spatial->set_line_width(7.878f); CHECK(spatial->get_line_width()==doctest::Approx(7.878f)); CHECK(spatial->get_pixels_per_unit()==doctest::Approx(100.0f)); }
    // QA-006 teaching: Wire-box draw forwards the actual model matrix to spatial fake without GPU allocation.
    TEST_CASE("batch7878 spatial wire box submission preserves matrix") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; const glm::mat4 matrix(2.0f); spatial->draw_wire_box(matrix,Salix::Color{}); CHECK(r.draw_wire_box_calls==1); CHECK(r.last_wire_box_matrix==matrix); CHECK(r.draw_line_calls==0); }
    // QA-006 teaching: Spatial line draw preserves both endpoints through IRenderer3D virtual dispatch.
    TEST_CASE("batch7878 spatial line submission preserves endpoints") { MockSpatialRenderer r; Salix::IRenderer3D* spatial=&r; const glm::vec3 a(-1.0f),b(2.0f); spatial->draw_line(a,b,Salix::Color{}); CHECK(r.draw_line_calls==1); CHECK(r.last_line_start==a); CHECK(r.last_line_end==b); CHECK(r.draw_wire_box_calls==0); }
    // QA-006 teaching: Nonidentity spatial matrix is passed through unchanged, not replaced by an identity placeholder.
    TEST_CASE("batch7878 spatial matrix submission preserves transformed matrix") { MockSpatialRenderer r; MockITexture t; Salix::IRenderer3D* spatial=&r; const glm::mat4 model(2.0f); spatial->draw_sprite(&t,model,Salix::Color{}); CHECK(r.matrix_sprite_calls==1); CHECK(r.last_model_matrix==model); CHECK(r.last_texture==&t); }
}


TEST_SUITE("Salix::rendering::IRendererBatch8578") {
    // QA-006 teaching: Concrete SDLRenderer getter is the same live SDL_Renderer* available through its native typed-access path.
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
    // QA-006 teaching: Forced SDL backend creation failure must release partial native window state, avoiding a stale owned window handle.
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
    // QA-006 teaching: Native draw_texture must reject invalid inputs before dereferencing or submitting to SDL.
    TEST_CASE("SDL texture drawing rejects invalid inputs before backend use") {
        Salix::SDLRenderer renderer;
        MockITexture foreign;
        Salix::IRenderer* common = &renderer;
        CHECK_NOTHROW(common->draw_texture(nullptr, Salix::Rect{0,0,16,16}));
        CHECK_NOTHROW(common->draw_texture(&foreign, Salix::Rect{0,0,16,16}));
    }

    // QA-006 teaching: Actual SDL_RenderReadPixels confirms real texture pixels are produced after rejecting a foreign texture.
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
    // QA-006 teaching: SDL sprite PPU defaults to 100 and rejects zero, negative and nonfinite values rather than adopting them.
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

    // QA-006 teaching: Generated quadrant BMP and SDL_RenderReadPixels verify world translation, scale, Y direction, flips, rotation and alpha tint in the native output.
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

    // QA-006 teaching: Parent Transform affects real SDL sprite coordinates while malformed planar inputs are rejected without corrupting output.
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

#include <Salix/ecs/Entity.h>

TEST_SUITE("CRI074b") {
    using namespace Salix;
    // QA-006 teaching: Mock common renderer records resolved planar value and texture identity separately from legacy sprite API calls.
    TEST_CASE("common renderer dispatch preserves resolved values separately from legacy calls") {
        MockIRenderer renderer; MockITexture texture;
        PlanarSprite sprite{glm::dmat2(2.0),{3,4},Color{1,.5f,0,1},SpriteFlip::Vertical};
        PlanarRenderView view{glm::dmat2(10.0),{48,32},{96,64}};
        IRenderer* common=&renderer;
        common->draw_planar_sprite(&texture,sprite,view);
        CHECK(renderer.planar_sprite_calls==1);
        CHECK(renderer.draw_sprite_call_count==0);
        CHECK(renderer.last_texture==&texture);
        CHECK(renderer.last_planar_sprite.world_center==sprite.world_center);
        CHECK(renderer.last_planar_sprite.flip==SpriteFlip::Vertical);
        CHECK(renderer.last_planar_sprite.tint==sprite.tint);
        CHECK(renderer.last_planar_view.logical_offset==view.logical_offset);
    }

    // QA-006 teaching: Actual SDL pixel samples confirm rotated asymmetric sprite view mapping without incorrectly reapplying legacy PPU.
    TEST_CASE("SDL resolved camera view draws asymmetric rotated sprite without legacy PPU") {
        CRI072bSpriteFixture f;
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        camera.set_projection_mode(ProjectionMode::Orthographic);
        SDL_Rect region{};
        SDL_RenderGetViewport(f.native,&region);
        camera.set_orthographic_size(region.h/10.0f);
        owner.get_transform()->set_position(1,1,10);
        owner.get_transform()->set_rotation(0,0,90);
        const auto view=resolve_planar_camera_view(camera,region.w,region.h);
        REQUIRE(view);
        const int x=f.cx+10,y=f.cy+10;
        PlanarSprite sprite{glm::dmat2(glm::dvec2(2.4,0),glm::dvec2(0,1.6)),{2,2},Color{},SpriteFlip::None};
        f.run.renderer()->set_pixels_per_unit(123.0f);
        SUBCASE("normal") {
            f.run.renderer()->draw_planar_sprite(f.texture.get(),sprite,*view);
            f.pixel(x+4,y-6,255,0,0);
            f.pixel(x+4,y+6,0,255,0);
            f.pixel(x-4,y-6,0,0,255);
            f.pixel(x-4,y+6,255,255,255);
        }
        SUBCASE("horizontal flip") {
            sprite.flip=SpriteFlip::Horizontal;
            f.run.renderer()->draw_planar_sprite(f.texture.get(),sprite,*view);
            f.pixel(x+4,y-6,0,255,0);
            f.pixel(x-4,y+6,0,0,255);
        }
        SUBCASE("alpha tint") {
            sprite.tint=Color{1,0,1,.5f};
            f.run.renderer()->draw_planar_sprite(f.texture.get(),sprite,*view);
            f.pixel(x-4,y+6,128,0,128,2);
        }
        f.pixel(x-10,y,0,0,0);
        SDL_Rect after{};
        SDL_RenderGetViewport(f.native,&after);
        CHECK(after.x==region.x); CHECK(after.y==region.y);
        CHECK(after.w==region.w); CHECK(after.h==region.h);
        CHECK(f.run.renderer()->get_pixels_per_unit()==doctest::Approx(123));
    }

    // QA-006 teaching: Invalid planar submission must preserve SDL clip/blend state and not send malformed geometry.
    TEST_CASE("SDL planar submission rejects invalid data and preserves texture blend and clip") {
        CRI072bSpriteFixture f;
        SDL_Rect region{};
        SDL_RenderGetViewport(f.native,&region);
        PlanarRenderView view{glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),{f.cx,f.cy},{region.w,region.h}};
        PlanarSprite sprite{glm::dmat2(2.4),{0,0},Color{},SpriteFlip::None};
        auto* raw=reinterpret_cast<SDL_Texture*>(f.texture->get_imgui_texture_id());
        REQUIRE(raw);
        REQUIRE(SDL_SetTextureBlendMode(raw,SDL_BLENDMODE_NONE)==0);
        SDL_Rect clip{f.cx,f.cy,12,12};
        REQUIRE(SDL_RenderSetClipRect(f.native,&clip)==0);
        MockITexture foreign;
        f.run.renderer()->draw_planar_sprite(&foreign,sprite,view);
        auto bad=view; bad.logical_extent.x+=1;
        f.run.renderer()->draw_planar_sprite(f.texture.get(),sprite,bad);
        sprite.tint.a=std::numeric_limits<float>::quiet_NaN();
        f.run.renderer()->draw_planar_sprite(f.texture.get(),sprite,view);
        f.pixel(f.cx+5,f.cy+5,0,0,0);
        sprite.tint=Color{};
        f.run.renderer()->draw_planar_sprite(f.texture.get(),sprite,view);
        f.pixel(f.cx+5,f.cy+5,255,255,255);
        f.pixel(f.cx-5,f.cy-5,0,0,0);
        SDL_BlendMode blend{};
        REQUIRE(SDL_GetTextureBlendMode(raw,&blend)==0);
        CHECK(blend==SDL_BLENDMODE_NONE);
        SDL_Rect after{};
        SDL_RenderGetClipRect(f.native,&after);
        CHECK(after.x==clip.x); CHECK(after.y==clip.y);
        CHECK(after.w==clip.w); CHECK(after.h==clip.h);
    }
}

TEST_SUITE("CRI074b") {
    using namespace Salix;
    // QA-006 teaching: Shared planar geometry preparation rejects invalid matrices and treats UV flips apart from geometric transformation.
    TEST_CASE("shared preparation rejects malformed geometry and separates image flips") {
        PlanarRenderView view{glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),
                              {48,32},{96,64}};
        PlanarSprite sprite{glm::dmat2(2.0),{1,2},Color{2,-1,.5f,1},SpriteFlip::Both};
        auto prepared=planar_detail::prepare(sprite,view);
        REQUIRE(prepared.has_value());
        CHECK(prepared->center==glm::dvec2(58,12));
        CHECK(prepared->corners[0]==glm::dvec2(48,2));
        CHECK(prepared->corners[2]==glm::dvec2(68,22));
        CHECK(prepared->flip_x); CHECK(prepared->flip_y);
        CHECK(prepared->tint==Color(1,0,.5f,1));
        sprite.flip=SpriteFlip::None;
        auto unflipped=planar_detail::prepare(sprite,view);
        REQUIRE(unflipped.has_value());
        CHECK(unflipped->corners==prepared->corners);
        sprite.flip=static_cast<SpriteFlip>(99);
        CHECK_FALSE(planar_detail::prepare(sprite,view).has_value());
        sprite.flip=SpriteFlip::None;
        sprite.unit_to_world=glm::dmat2(0.0);
        CHECK_FALSE(planar_detail::prepare(sprite,view).has_value());
        sprite.unit_to_world=glm::dmat2(1.0);
        sprite.world_center.x=std::numeric_limits<double>::infinity();
        CHECK_FALSE(planar_detail::prepare(sprite,view).has_value());
        sprite.world_center.x=std::numeric_limits<float>::max();
        CHECK_FALSE(planar_detail::prepare(sprite,view).has_value());
        sprite.world_center={0,0};
        view.world_to_logical_linear=glm::dmat2(0.0);
        CHECK_FALSE(planar_detail::prepare(sprite,view).has_value());
    }
}

#include <Tests/SalixEngine/rendering/PlanarParityFixtures.h>

TEST_SUITE("CRI074c") {
    using namespace Salix;
    // QA-006 teaching: Multiple SDL planar sprite draws composite in submission order with ordinary straight-alpha blending.
    TEST_CASE("SDL planar overlap follows submission order with straight alpha") {
        CRI072bSpriteFixture f;
        SDL_Rect region{}; SDL_RenderGetViewport(f.native,&region);
        Cri074c::overlap(*f.run.renderer(),f.texture.get(),region.w,region.h,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.run.renderer()->clear();});
    }

    // QA-006 teaching: Texture alpha controls real transparent source texels rather than treating each quad as opaque.
    TEST_CASE("SDL planar texture alpha preserves transparent texels") {
        CRI072bSpriteFixture f;
        Batch7778TempFile alpha{f.file.path.string()+".tga"};
        Cri074c::write_alpha_image(alpha.path);
        std::unique_ptr<ITexture> texture(f.run.renderer()->load_texture(alpha.path.string().c_str()));
        REQUIRE(texture); CHECK(texture->get_width()==8); CHECK(texture->get_height()==8);
        REQUIRE(SDL_SetRenderDrawColor(f.native,0,0,255,255)==0);
        REQUIRE(SDL_RenderClear(f.native)==0);
        SDL_Rect region{}; SDL_RenderGetViewport(f.native,&region);
        Cri074c::texture_alpha(*f.run.renderer(),texture.get(),region.w,region.h,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);});
    }

    // QA-006 teaching: Opposite-facing planar camera reflects the world geometry independently of texture UV flip flags.
    TEST_CASE("SDL opposite facing camera reflects geometry independently of UV flips") {
        CRI072bSpriteFixture f;
        SDL_Rect region{}; SDL_RenderGetViewport(f.native,&region);
        Cri074c::reflection(*f.run.renderer(),f.texture.get(),region.w,region.h,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.run.renderer()->clear();});
    }

    // QA-006 teaching: SDL planar sprite clipping keeps native pixels outside the logical canvas unchanged.
    TEST_CASE("SDL planar sprites clip at the logical canvas edge") {
        CRI072bSpriteFixture f;
        SDL_Rect region{}; SDL_RenderGetViewport(f.native,&region);
        Cri074c::canvas_edge(*f.run.renderer(),f.texture.get(),region.w,region.h,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.run.renderer()->clear();});
    }

    // QA-006 teaching: Invalid native scale/viewport regions must fail before altering SDL scale or texture modulation.
    TEST_CASE("SDL rejects scaled regions without altering native scale or texture modulation") {
        CRI072bSpriteFixture f;
        SDL_Rect region{}; SDL_RenderGetViewport(f.native,&region);
        const auto view=Cri074c::centered(region.w,region.h);
        auto* raw=reinterpret_cast<SDL_Texture*>(f.texture->get_imgui_texture_id());
        REQUIRE(raw);
        REQUIRE(SDL_SetTextureColorMod(raw,31,63,127)==0);
        REQUIRE(SDL_SetTextureAlphaMod(raw,91)==0);
        REQUIRE(SDL_SetTextureBlendMode(raw,SDL_BLENDMODE_ADD)==0);
        const auto check_texture_state=[&] {
            Uint8 r=0,g=0,b=0,a=0;
            SDL_BlendMode blend{};
            REQUIRE(SDL_GetTextureColorMod(raw,&r,&g,&b)==0);
            REQUIRE(SDL_GetTextureAlphaMod(raw,&a)==0);
            REQUIRE(SDL_GetTextureBlendMode(raw,&blend)==0);
            CHECK(r==31); CHECK(g==63); CHECK(b==127); CHECK(a==91);
            CHECK(blend==SDL_BLENDMODE_ADD);
        };
        check_texture_state();
        REQUIRE(SDL_RenderSetScale(f.native,2,2)==0);
        f.run.renderer()->draw_planar_sprite(f.texture.get(),Cri074c::square(),view);
        float sx=0,sy=0; SDL_RenderGetScale(f.native,&sx,&sy);
        CHECK(sx==2); CHECK(sy==2);
        check_texture_state();
        REQUIRE(SDL_RenderSetScale(f.native,1,1)==0);
        REQUIRE(SDL_RenderSetViewport(f.native,nullptr)==0);
        f.pixel(f.cx+6,f.cy+6,0,0,0);
        f.run.renderer()->draw_planar_sprite(f.texture.get(),Cri074c::square(),view);
        check_texture_state();
        f.pixel(f.cx+6,f.cy+6,255,255,255);
        check_texture_state();

        // A subsequent legacy/native copy must still see the original
        // modulation, not the planar tint. Disable blending just for this
        // probe so RGB modulation is independently observable.
        REQUIRE(SDL_SetTextureBlendMode(raw,SDL_BLENDMODE_NONE)==0);
        f.run.renderer()->clear();
        SDL_Rect dest{f.cx-12,f.cy-12,24,24};
        REQUIRE(SDL_RenderCopy(f.native,raw,nullptr,&dest)==0);
        f.pixel(f.cx+6,f.cy+6,31,63,127,1);
        REQUIRE(SDL_SetTextureBlendMode(raw,SDL_BLENDMODE_ADD)==0);
        check_texture_state();
    }
}

#include <Tests/SalixEngine/rendering/PlanarSpritePassFixtures.h>
TEST_SUITE("CRI075b") {
    // QA-006 teaching: Real authored Realm feeds the shared planar sprite pass without manually invoking legacy Element render callbacks.
    TEST_CASE("SDL native authored Realm uses shared planar sprite pass") {
        CRI072bSpriteFixture f;
        SDL_Rect region{}; SDL_RenderGetViewport(f.native,&region);
        Cri075b::authored_pass(*f.run.renderer(),f.file.path,region.w,region.h,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.run.renderer()->clear();});
    }
}

#include <Tests/SalixEngine/rendering/DrawableFitFixtures.h>
TEST_SUITE("CRI076b") {
    using namespace Salix;
    // QA-006 teaching: SDL common viewport applies fitted offset regions and clips outside letterbox bars.
    TEST_CASE("SDL common viewport supports offset Fit and clips bars") {
        CRI072bSpriteFixture f;
        int dw=0,dh=0;
        REQUIRE(SDL_GetRendererOutputSize(f.native,&dw,&dh)==0);
        IRenderer& renderer=*f.run.renderer();
        Cri076b::fit_pixels(renderer,f.texture.get(),dw,dh,
            [&](const DrawableFitViewport& fit) {
                renderer.set_viewport(fit.origin.x,fit.origin.y,fit.extent.x,fit.extent.y);
            },
            [&](const DrawableFitViewport& fit) {
                SDL_Rect actual{};
                SDL_RenderGetViewport(f.native,&actual);
                CHECK(actual.x==fit.origin.x); CHECK(actual.y==fit.origin.y);
                CHECK(actual.w==fit.extent.x); CHECK(actual.h==fit.extent.y);
                float sx=0,sy=0; SDL_RenderGetScale(f.native,&sx,&sy);
                CHECK(sx==1); CHECK(sy==1);
            },
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{renderer.clear();});
    }

    // QA-006 teaching: SDL viewport rejects invalid rectangles or externally scaled state without modifying existing binding.
    TEST_CASE("SDL viewport rejects invalid and scaled rectangles without state mutation") {
        CRI072bSpriteFixture f;
        IRenderer& renderer=*f.run.renderer();
        int dw=0,dh=0;
        REQUIRE(SDL_GetRendererOutputSize(f.native,&dw,&dh)==0);
        renderer.set_viewport(5,7,24,20);
        const auto check_region=[&](const SDL_Rect& expected) {
            SDL_Rect actual{};
            SDL_RenderGetViewport(f.native,&actual);
            CHECK(actual.x==expected.x); CHECK(actual.y==expected.y);
            CHECK(actual.w==expected.w); CHECK(actual.h==expected.h);
        };
        const SDL_Rect valid{5,7,24,20};
        check_region(valid);
        const SDL_Rect clip{2,3,8,9};
        REQUIRE(SDL_RenderSetClipRect(f.native,&clip)==0);
        for (auto rect : {SDL_Rect{-1,0,24,20},SDL_Rect{0,0,0,20},
                          SDL_Rect{0,0,24,-1},SDL_Rect{dw,dh,1,1},
                          SDL_Rect{1,1,(std::numeric_limits<int>::max)(),20}}) {
            renderer.set_viewport(rect.x,rect.y,rect.w,rect.h);
            check_region(valid);
        }
        REQUIRE(SDL_RenderSetScale(f.native,2,2)==0);
        SDL_Rect scaled{};
        SDL_RenderGetViewport(f.native,&scaled);
        SDL_Rect scaled_clip{};
        SDL_RenderGetClipRect(f.native,&scaled_clip);
        renderer.set_viewport(0,0,12,12);
        check_region(scaled);
        float sx=0,sy=0; SDL_RenderGetScale(f.native,&sx,&sy);
        CHECK(sx==2); CHECK(sy==2);
        SDL_Rect after_clip{};
        SDL_RenderGetClipRect(f.native,&after_clip);
        CHECK(after_clip.x==scaled_clip.x); CHECK(after_clip.y==scaled_clip.y);
        CHECK(after_clip.w==scaled_clip.w); CHECK(after_clip.h==scaled_clip.h);
        CHECK(SDL_RenderIsClipEnabled(f.native)==SDL_TRUE);
        REQUIRE(SDL_RenderSetScale(f.native,1,1)==0);
        REQUIRE(SDL_RenderSetClipRect(f.native,nullptr)==0);
        renderer.set_viewport(0,0,dw,dh);
        check_region(SDL_Rect{0,0,dw,dh});
    }
}

#include <Tests/SalixEngine/rendering/PlanarPresentationPassFixtures.h>

TEST_SUITE("CRI076c") {
    using namespace Salix;
    // QA-006 teaching: Explicit native Fit clears letterbox bars and restores caller viewport/clip/draw-color state afterward.
    TEST_CASE("SDL explicit Fit pass clears bars and restores caller viewport clip and draw color") {
        CRI072bSpriteFixture f;
        IRenderer& renderer=*f.run.renderer();
        Cri076c::AuthoredPass authored(renderer,f.file.path);
        int w=0,h=0;
        REQUIRE(SDL_GetRendererOutputSize(f.native,&w,&h)==0);
        const auto fit=make_drawable_fit_viewport(32,64,w,h);
        REQUIRE(fit.has_value());
        REQUIRE(SDL_SetRenderDrawColor(f.native,255,0,255,255)==0);
        REQUIRE(SDL_RenderClear(f.native)==0);
        renderer.set_viewport(3,5,24,20);
        const SDL_Rect clip{2,3,7,8};
        REQUIRE(SDL_RenderSetClipRect(f.native,&clip)==0);
        REQUIRE(SDL_SetRenderDrawColor(f.native,19,37,61,93)==0);
        auto result=present_planar_sprites(authored.realm,renderer,*fit,authored.view);
        REQUIRE(result.has_value());
        CHECK(result->valid_input);
        CHECK(result->submitted==1);
        CHECK(result->rejected==0);
        SDL_Rect vp{},after{};
        SDL_RenderGetViewport(f.native,&vp);
        SDL_RenderGetClipRect(f.native,&after);
        CHECK(vp.x==3); CHECK(vp.y==5); CHECK(vp.w==24); CHECK(vp.h==20);
        CHECK(after.x==2); CHECK(after.y==3); CHECK(after.w==7); CHECK(after.h==8);
        CHECK(SDL_RenderIsClipEnabled(f.native)==SDL_TRUE);
        Uint8 r=0,g=0,b=0,a=0;
        REQUIRE(SDL_GetRenderDrawColor(f.native,&r,&g,&b,&a)==0);
        CHECK(r==19); CHECK(g==37); CHECK(b==61); CHECK(a==93);
        float sx=0,sy=0; SDL_RenderGetScale(f.native,&sx,&sy);
        CHECK(sx==1); CHECK(sy==1);
        CHECK(SDL_GetRenderTarget(f.native)==nullptr);
        REQUIRE(SDL_RenderSetClipRect(f.native,nullptr)==0);
        renderer.set_viewport(0,0,w,h);
        Cri076c::expect_pixels(*fit,[&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);});
    }

    // QA-006 teaching: Incompatible SDL scale or logical-size state must reject before destructive color clear.
    TEST_CASE("SDL unsupported scale and logical size reject before color clear") {
        CRI072bSpriteFixture f;
        IRenderer& renderer=*f.run.renderer();
        Cri076c::AuthoredPass authored(renderer,f.file.path);
        int w=0,h=0;
        REQUIRE(SDL_GetRendererOutputSize(f.native,&w,&h)==0);
        const auto fit=make_drawable_fit_viewport(32,64,w,h);
        REQUIRE(fit.has_value());
        REQUIRE(SDL_SetRenderDrawColor(f.native,255,0,255,255)==0);
        REQUIRE(SDL_RenderClear(f.native)==0);
        SUBCASE("scaled") {
            REQUIRE(SDL_RenderSetScale(f.native,2,2)==0);
            CHECK_FALSE(present_planar_sprites(authored.realm,renderer,*fit,authored.view).has_value());
            float sx=0,sy=0; SDL_RenderGetScale(f.native,&sx,&sy);
            CHECK(sx==2); CHECK(sy==2);
        }
        SUBCASE("logical size even at unit scale") {
            REQUIRE(SDL_RenderSetLogicalSize(f.native,w,h)==0);
            CHECK_FALSE(present_planar_sprites(authored.realm,renderer,*fit,authored.view).has_value());
            int lw=0,lh=0; SDL_RenderGetLogicalSize(f.native,&lw,&lh);
            CHECK(lw==w); CHECK(lh==h);
        }
        REQUIRE(SDL_RenderSetLogicalSize(f.native,0,0)==0);
        REQUIRE(SDL_RenderSetScale(f.native,1,1)==0);
        renderer.set_viewport(0,0,w,h);
        f.pixel(f.cx,f.cy,255,0,255);
    }

    // QA-006 teaching: Unknown backend or malformed Fit input cannot cause planar native submission.
    TEST_CASE("presentation rejects unknown renderer and malformed fit before submission") {
        MockIRenderer renderer;
        Realm realm("Unsupported renderer");
        const auto fit=make_drawable_fit_viewport(32,64,96,64);
        REQUIRE(fit.has_value());
        PlanarRenderView view{glm::dmat2(1),{0,0},{32,64}};
        CHECK_FALSE(present_planar_sprites(realm,renderer,*fit,view).has_value());
        auto bad=*fit; ++bad.origin.x;
        CHECK_FALSE(present_planar_sprites(realm,renderer,bad,view).has_value());
        CHECK(renderer.planar_sprite_calls==0);
        CHECK(renderer.clear_calls==0);
    }
}

#include <Tests/SalixEngine/rendering/RealmPlanarViewFixtures.h>
TEST_SUITE("CRI076d") {
    // QA-006 teaching: Chosen Realm camera versus default framing must produce correct native fitted presentation, with invalid selection failing closed.
    TEST_CASE("SDL selected Realm camera and default framing reach native Fit presentation") {
        CRI072bSpriteFixture f;
        int w=0,h=0;
        REQUIRE(SDL_GetRendererOutputSize(f.native,&w,&h)==0);
        Cri076d::camera_pixels(*f.run.renderer(),f.file.path,w,h,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&] {
                REQUIRE(SDL_SetRenderDrawColor(f.native,255,0,255,255)==0);
                REQUIRE(SDL_RenderClear(f.native)==0);
            });
    }
}

TEST_SUITE("CRI076e") {
    using namespace Salix;
    // QA-006 teaching: Explicitly prepared native planar window stays in raw drawable mode through resize callbacks until lease cleanup.
    TEST_CASE("SDL explicitly prepared planar window stays raw through resize callbacks") {
        CRI072bSpriteFixture f;
        IRenderer& renderer=*f.run.renderer();
        renderer.on_window_resize(48,32);
        int lw=0,lh=0;
        SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==48); CHECK(lh==32);
        CHECK_FALSE(measure_planar_window(renderer,32,64).has_value());
        REQUIRE(prepare_planar_window(renderer));
        renderer.on_window_resize(48,32);
        SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==0); CHECK(lh==0);
        float sx=0,sy=0; SDL_RenderGetScale(f.native,&sx,&sy);
        CHECK(sx==1); CHECK(sy==1);
        int dw=0,dh=0,ww=0,wh=0;
        REQUIRE(SDL_GetRendererOutputSize(f.native,&dw,&dh)==0);
        auto* window=static_cast<SDL_Window*>(renderer.get_window()->get_native_handle());
        REQUIRE(window);
        SDL_GetWindowSize(window,&ww,&wh);
        auto snapshot=measure_planar_window(renderer,32,64);
        REQUIRE(snapshot.has_value());
        CHECK(snapshot->window_extent==glm::ivec2(ww,wh));
        CHECK(snapshot->fit.drawable_extent==glm::ivec2(dw,dh));
        SDL_Rect vp{}; SDL_RenderGetViewport(f.native,&vp);
        CHECK(vp.x==0); CHECK(vp.y==0); CHECK(vp.w==dw); CHECK(vp.h==dh);
        Cri076c::AuthoredPass authored(renderer,f.file.path);
        auto frame=present_planar_window(authored.realm,renderer,32,64);
        REQUIRE(frame.has_value());
        REQUIRE(frame->presentation.submission.has_value());
        CHECK(frame->presentation.submission->submitted==1);
        // Default framing shows the upper-right quadrant at lower left.
        const auto& fit=frame->window.fit;
        f.pixel(fit.origin.x+fit.extent.x/4,fit.origin.y+3*fit.extent.y/4,0,255,0,2);
        const glm::dvec2 window_point=(glm::dvec2(fit.origin)+glm::dvec2(fit.extent)*.5)*
            glm::dvec2(frame->window.window_extent)/glm::dvec2(fit.drawable_extent);
        auto world=planar_window_to_world(*frame,window_point);
        REQUIRE(world.has_value());
        CHECK(world->x==doctest::Approx(1.6));
        CHECK(world->y==doctest::Approx(3.2));
        frame->presentation.submission.reset();
        CHECK_FALSE(planar_window_to_world(*frame,window_point).has_value());
    }

    // QA-006 teaching: Planar window preparation is opt-in; uninitialized or unsupported renderers cannot silently acquire a native lease.
    TEST_CASE("SDL planar window setup is opt-in and uninitialized renderers reject") {
        SDLRenderer fresh;
        CHECK_FALSE(prepare_planar_window(fresh));
        CHECK_FALSE(measure_planar_window(fresh,32,64).has_value());
        CRI072bSpriteFixture f;
        f.run.renderer()->on_window_resize(48,32);
        int lw=0,lh=0; SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==48); CHECK(lh==32);
        CHECK_FALSE(measure_planar_window(*f.run.renderer(),32,64).has_value());
        MockIRenderer mock;
        CHECK_FALSE(prepare_planar_window(mock));
        CHECK_FALSE(measure_planar_window(mock,32,64).has_value());
    }
}

TEST_SUITE("CRI077b") {
    // QA-006 teaching: Authored Sprite2D signed-scale inheritance with rotation disabled must be reflected in real SDL output.
    TEST_CASE("SDL authored Sprite2D inherits signed scale without Entity rotation") {
        CRI072bSpriteFixture f;
        SDL_Rect region{}; SDL_RenderGetViewport(f.native,&region);
        Cri077b::signed_scale_pixels(*f.run.renderer(),f.file.path,region.w,region.h,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.run.renderer()->clear();});
    }
}

TEST_SUITE("CRI077c1") {
    using namespace Salix;
    // QA-006 teaching: PlanarWindowSession temporarily owns native render policy and PPU, restoring old logical policy on exit and after resizing.
    TEST_CASE("SDL planar session restores native logical policy and project density") {
        CRI072bSpriteFixture f;
        auto& renderer=*f.run.renderer();
        renderer.on_window_resize(48,32);
        float old_x=0,old_y=0;
        SDL_RenderGetScale(f.native,&old_x,&old_y);
        SDL_Rect old_vp{};
        SDL_RenderGetViewport(f.native,&old_vp);
        const float previous=renderer.get_pixels_per_unit();
        auto lease=PlanarWindowSession::begin(renderer,80);
        REQUIRE(lease);
        CHECK(renderer.get_pixels_per_unit()==80);
        REQUIRE(measure_planar_window(renderer,32,64).has_value());
        CHECK_FALSE(PlanarWindowSession::begin(renderer,40));
        CHECK(renderer.get_pixels_per_unit()==80);
        REQUIRE(lease->close());
        REQUIRE(lease->close());
        CHECK(renderer.get_pixels_per_unit()==previous);
        int lw=0,lh=0;
        SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==48); CHECK(lh==32);
        float sx=0,sy=0;
        SDL_RenderGetScale(f.native,&sx,&sy);
        CHECK(sx==old_x); CHECK(sy==old_y);
        SDL_Rect vp{};
        SDL_RenderGetViewport(f.native,&vp);
        CHECK(vp.x==old_vp.x); CHECK(vp.y==old_vp.y);
        CHECK(vp.w==old_vp.w); CHECK(vp.h==old_vp.h);
        lease=PlanarWindowSession::begin(renderer,50);
        REQUIRE(lease);
        renderer.on_window_resize(60,40);
        SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==0); CHECK(lh==0);
        lease.reset();
        SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==60); CHECK(lh==40);
        CHECK(renderer.get_pixels_per_unit()==previous);
        renderer.on_window_resize(32,24);
        SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==32); CHECK(lh==24);
    }

    // QA-006 teaching: An exclusive planar session preserves native viewport and rejects scaled/clipped/incompatible entry without mutating caller state.
    TEST_CASE("SDL planar session preserves raw viewport and rejects incompatible entry without mutation") {
        CRI072bSpriteFixture f;
        auto& renderer=*f.run.renderer();
        const float previous=renderer.get_pixels_per_unit();
        const SDL_Rect custom{2,3,24,20};
        REQUIRE(SDL_RenderSetViewport(f.native,&custom)==0);
        {
            auto lease=PlanarWindowSession::begin(renderer,25);
            REQUIRE(lease);
            CHECK(renderer.get_pixels_per_unit()==25);
        }
        SDL_Rect actual{};
        SDL_RenderGetViewport(f.native,&actual);
        CHECK(actual.x==custom.x); CHECK(actual.y==custom.y);
        CHECK(actual.w==custom.w); CHECK(actual.h==custom.h);
        CHECK(renderer.get_pixels_per_unit()==previous);
        int lw=0,lh=0;
        SDL_RenderGetLogicalSize(f.native,&lw,&lh);
        CHECK(lw==0); CHECK(lh==0);
        CHECK_FALSE(PlanarWindowSession::begin(renderer,0));
        REQUIRE(SDL_RenderSetScale(f.native,2,2)==0);
        CHECK_FALSE(PlanarWindowSession::begin(renderer,25));
        float sx=0,sy=0;
        SDL_RenderGetScale(f.native,&sx,&sy);
        CHECK(sx==2); CHECK(sy==2);
        REQUIRE(SDL_RenderSetScale(f.native,1,1)==0);
        const SDL_Rect clip{1,1,4,4};
        REQUIRE(SDL_RenderSetClipRect(f.native,&clip)==0);
        CHECK_FALSE(PlanarWindowSession::begin(renderer,25));
        CHECK(SDL_RenderIsClipEnabled(f.native)==SDL_TRUE);
        CHECK(renderer.get_pixels_per_unit()==previous);
        MockIRenderer mock;
        CHECK_FALSE(PlanarWindowSession::begin(mock,25));
    }
}
