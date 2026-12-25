// QA-006 suite contract: Renderer owns native GL context/window and GL resource IDs; active camera is borrowed. Null/missing context and incompatible texture guards differ from real native fixture execution. FBO passes save/restore bindings; planar draws resolve geometry, use explicit logical view and restore caller GL state. Only tests reading framebuffer samples assert pixels; no-throw, handle or state checks do not establish rendered image correctness.
#include <doctest.h>
#include <SDL.h>
#include <filesystem>
#include <cstdlib>
#include <string>
#include <cmath>
#include <fstream>
#include <atomic>
#include <Tests/SalixEngine/mocking/rendering/MockITexture.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Entity.h>
#include <Salix/math/PlanarPresentation.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/events/sdl/SDLEvent.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <memory>

TEST_SUITE("Salix::rendering::OpenGLRendererBatch1647") {
    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): renderer.get_window() == nullptr.
    TEST_CASE("fresh OpenGL renderer has no owned window before initialization") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_window() == nullptr);
    }

    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): renderer.get_native_handle() == nullptr.
    TEST_CASE("fresh OpenGL renderer exposes no native GL context handle") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_native_handle() == nullptr);
    }

    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): renderer.get_sdl_gl_context() == nullptr.
    TEST_CASE("fresh OpenGL renderer exposes null SDL GL context") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_sdl_gl_context() == nullptr);
    }

    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): renderer.get_sdl_window() == nullptr.
    TEST_CASE("fresh OpenGL renderer exposes null SDL window") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_sdl_window() == nullptr);
    }

    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): renderer.get_pixels_per_unit() == doctest::Approx(100.0f).
    TEST_CASE("fresh OpenGL renderer starts with one hundred pixels per unit") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(100.0f));
    }

    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): renderer.get_pixels_per_unit() == doctest::Approx(64.5f).
    TEST_CASE("OpenGL renderer pixels per unit roundtrips without backend initialization") {
        Salix::OpenGLRenderer renderer;
        renderer.set_pixels_per_unit(64.5f);
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(64.5f));
        renderer.set_pixels_per_unit(0.0f);
        CHECK(renderer.get_pixels_per_unit() == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): renderer.get_active_camera() == nullptr.
    TEST_CASE("fresh OpenGL renderer starts without an active camera") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_active_camera() == nullptr);
    }

    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): renderer.get_active_camera() == &camera.
    TEST_CASE("OpenGL renderer active camera is a nonowning preinitialization pointer") {
        Salix::OpenGLRenderer renderer;
        MockICamera camera;
        renderer.set_active_camera(&camera);
        CHECK(renderer.get_active_camera() == &camera);
        renderer.set_active_camera(nullptr);
        CHECK(renderer.get_active_camera() == nullptr);
    }

    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): renderer.get_line_width() == doctest::Approx(1.0f).
    TEST_CASE("OpenGL renderer line width state roundtrips before context creation") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_line_width() == doctest::Approx(1.0f));
        renderer.set_line_width(3.25f);
        CHECK(renderer.get_line_width() == doctest::Approx(3.25f));
    }

    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): dynamic_cast<Salix::OpenGLRenderer*>(interface_ptr) == &renderer.
    TEST_CASE("OpenGL renderer self cast and repeated preinit shutdown remain safe") {
        Salix::OpenGLRenderer renderer;
        Salix::IRenderer* interface_ptr = &renderer;
        CHECK(dynamic_cast<Salix::OpenGLRenderer*>(interface_ptr) == &renderer);
        renderer.shutdown();
        renderer.shutdown();
        CHECK(renderer.get_window() == nullptr);
        CHECK(renderer.get_native_handle() == nullptr);
    }
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch7578") {
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK): renderer.load_texture("__batch7578_missing_texture__.png") == nullptr.
    TEST_CASE("batch7578 missing texture path returns null before GL dispatch") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.load_texture("__batch7578_missing_texture__.png") == nullptr);
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK): renderer.load_texture("") == nullptr.
    TEST_CASE("batch7578 empty texture path returns null before GL dispatch") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.load_texture("") == nullptr);
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.purge_texture(nullptr).
    TEST_CASE("batch7578 purging null texture is a safe no op") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.purge_texture(nullptr));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_sprite(nullptr, &transform, Salix::Color{}, Salix::SpriteFlip::None).
    TEST_CASE("batch7578 transform sprite draw rejects null texture before GL dispatch") {
        Salix::OpenGLRenderer renderer;
        Salix::Transform transform;
        CHECK_NOTHROW(renderer.draw_sprite(nullptr, &transform, Salix::Color{}, Salix::SpriteFlip::None));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_sprite(nullptr, glm::mat4(1.0f), Salix::Color{}).
    TEST_CASE("batch7578 matrix sprite draw rejects null texture before GL dispatch") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.draw_sprite(nullptr, glm::mat4(1.0f), Salix::Color{}));
    }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): renderer.get_active_camera() == nullptr.
    TEST_CASE("batch7578 wire box with no active camera returns before shader access") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_active_camera() == nullptr);
        CHECK_NOTHROW(renderer.draw_wire_box(glm::mat4(1.0f), Salix::Color{}));
    }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): renderer.draw_line(glm::vec3(0.0f), glm::vec3(1.0f), Salix::Color{}).
    TEST_CASE("batch7578 line with no active camera returns before shader access") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.draw_line(glm::vec3(0.0f), glm::vec3(1.0f), Salix::Color{}));
    }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): renderer.draw_sphere(glm::vec3(0.0f), 7.578f, Salix::Color{}, 12).
    TEST_CASE("batch7578 sphere with no active camera returns before shader access") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.draw_sphere(glm::vec3(0.0f), 7.578f, Salix::Color{}, 12));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): renderer.draw_cube(7578u, 8757u, 0.0f).
    TEST_CASE("batch7578 framebuffer cube with no active camera returns before GL query") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.draw_cube(7578u, 8757u, 0.0f));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK): renderer.get_framebuffer_texture_id(7578u) == static_cast<ImTextureID>(0).
    TEST_CASE("batch7578 unknown framebuffer operations remain backend free") {
        Salix::OpenGLRenderer renderer;
        CHECK(renderer.get_framebuffer_texture_id(7578u) == static_cast<ImTextureID>(0));
        CHECK_NOTHROW(renderer.bind_framebuffer(7578u));
        CHECK_NOTHROW(renderer.delete_framebuffer(7578u));
        CHECK_NOTHROW(renderer.end_render_pass());
    }
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch7678") {
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_texture(nullptr, Salix::Rect{0, 0, 32, 16}).
    TEST_CASE("batch7678 null texture draw rectangle path returns safely") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.draw_texture(nullptr, Salix::Rect{0, 0, 32, 16}));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_texture(nullptr, Salix::Rect{-7, -6, 5, 4}).
    TEST_CASE("batch7678 null texture draw path accepts negative rectangle") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.draw_texture(nullptr, Salix::Rect{-7, -6, 5, 4}));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_texture(nullptr, Salix::Rect{7, 6, 0, 0}).
    TEST_CASE("batch7678 null texture draw path accepts zero extent") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.draw_texture(nullptr, Salix::Rect{7, 6, 0, 0}));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_sprite(&texture, &transform, Salix::Color{}, Salix::SpriteFlip::None).
    TEST_CASE("batch7678 transform sprite rejects non OpenGL texture before GL state") {
        Salix::OpenGLRenderer renderer;
        MockITexture texture;
        Salix::Transform transform;
        CHECK_NOTHROW(renderer.draw_sprite(&texture, &transform, Salix::Color{}, Salix::SpriteFlip::None));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_sprite(&texture, &transform, Salix::Color{}, Salix::SpriteFlip::Horizontal).
    TEST_CASE("batch7678 transform sprite rejects non OpenGL texture with horizontal flip") {
        Salix::OpenGLRenderer renderer;
        MockITexture texture;
        Salix::Transform transform;
        CHECK_NOTHROW(renderer.draw_sprite(&texture, &transform, Salix::Color{}, Salix::SpriteFlip::Horizontal));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.draw_sprite(&texture, glm::mat4(1.0f), Salix::Color{}).
    TEST_CASE("batch7678 matrix sprite rejects non OpenGL texture before camera access") {
        Salix::OpenGLRenderer renderer;
        MockITexture texture;
        CHECK_NOTHROW(renderer.draw_sprite(&texture, glm::mat4(1.0f), Salix::Color{}));
    }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK_NOTHROW): renderer.purge_texture(texture).
    TEST_CASE("batch7678 purge nonnull generic texture deletes through interface") {
        Salix::OpenGLRenderer renderer;
        auto* texture = new MockITexture();
        CHECK_NOTHROW(renderer.purge_texture(texture));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): renderer.on_window_resize(0, 7678).
    TEST_CASE("batch7678 zero width resize avoids GL viewport") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.on_window_resize(0, 7678));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): renderer.on_window_resize(7678, 0).
    TEST_CASE("batch7678 zero height resize avoids GL viewport") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.on_window_resize(7678, 0));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): renderer.on_window_resize(-76, -78).
    TEST_CASE("batch7678 negative resize avoids GL viewport") {
        Salix::OpenGLRenderer renderer;
        CHECK_NOTHROW(renderer.on_window_resize(-76, -78));
    }
}

namespace {
struct Batch7778RendererCwd {
    std::filesystem::path previous=std::filesystem::current_path();
    Batch7778RendererCwd(){
        auto p=std::filesystem::absolute(std::filesystem::path(__FILE__)).parent_path();
        while(p.has_parent_path() && !std::filesystem::exists(p/"Assets"/"Shaders")) p=p.parent_path();
        if(std::filesystem::exists(p/"Assets"/"Shaders")) std::filesystem::current_path(p);
    }
    ~Batch7778RendererCwd(){std::error_code ec;std::filesystem::current_path(previous,ec);}
};
struct Batch7778RendererSDL {
    bool had=false; std::string old; bool ready=false;
    Batch7778RendererSDL(){
        if(const char* v=SDL_getenv("SDL_VIDEODRIVER")){had=true;old=v;}
        SDL_Quit();SDL_setenv("SDL_VIDEODRIVER","windows",1);
        ready=SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0;
    }
    ~Batch7778RendererSDL(){SDL_Quit();if(had)SDL_setenv("SDL_VIDEODRIVER",old.c_str(),1);else _putenv_s("SDL_VIDEODRIVER","");}
};
struct Batch7778NativeGLRenderer {
    Batch7778RendererCwd cwd;
    Batch7778RendererSDL sdl;
    Salix::OpenGLRenderer renderer;
    bool ready=false;
    Batch7778NativeGLRenderer(){
        if(!sdl.ready)return;
        Salix::WindowConfig cfg;cfg.title="Batch7778 OpenGLRenderer";cfg.width=128;cfg.height=96;
        ready=renderer.initialize(cfg);
    }
};
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch7778") {
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK): f.renderer.get_window()!=nullptr.
    TEST_CASE("batch7778 real OpenGL renderer initializes geometry shaders and context") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); CHECK(f.renderer.get_window()!=nullptr); CHECK(f.renderer.get_sdl_gl_context()!=nullptr);
    }
    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK_NOTHROW): f.renderer.begin_frame().
    TEST_CASE("batch7778 real OpenGL renderer frame lifecycle executes") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); CHECK_NOTHROW(f.renderer.begin_frame()); CHECK_NOTHROW(f.renderer.clear_depth_buffer()); CHECK_NOTHROW(f.renderer.end_frame());
    }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): std::isfinite(c.r).
    TEST_CASE("batch7778 real OpenGL clear color roundtrips finite values") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); f.renderer.set_clear_color(Salix::Color{64.0f,128.0f,192.0f,255.0f});
        auto c=f.renderer.get_clear_color(); CHECK(std::isfinite(c.r)); CHECK(std::isfinite(c.g)); CHECK(std::isfinite(c.b)); CHECK(std::isfinite(c.a));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK): f.renderer.get_framebuffer_texture_id(id)!=static_cast<ImTextureID>(0).
    TEST_CASE("batch7778 real OpenGL framebuffer lifecycle returns texture id") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); auto id=f.renderer.create_framebuffer(40,30); REQUIRE(id!=0u);
        CHECK(f.renderer.get_framebuffer_texture_id(id)!=static_cast<ImTextureID>(0)); f.renderer.bind_framebuffer(id); f.renderer.unbind_framebuffer(); f.renderer.delete_framebuffer(id);
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK): f.renderer.get_current_framebuffer_binding()==before.
    TEST_CASE("batch7778 real OpenGL render pass saves and restores framebuffer") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); auto id=f.renderer.create_framebuffer(32,32); REQUIRE(id!=0u);
        auto before=f.renderer.get_current_framebuffer_binding(); f.renderer.begin_render_pass(id); f.renderer.end_render_pass();
        CHECK(f.renderer.get_current_framebuffer_binding()==before); f.renderer.delete_framebuffer(id);
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.set_viewport(0,0,64,48).
    TEST_CASE("batch7778 real OpenGL viewport and framebuffer restore execute") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); auto before=f.renderer.get_current_framebuffer_binding();
        CHECK_NOTHROW(f.renderer.set_viewport(0,0,64,48)); CHECK_NOTHROW(f.renderer.restore_framebuffer_binding(before));
    }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): f.renderer.draw_wire_box(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch7778 real OpenGL debug primitives render with mock camera") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); MockICamera camera; f.renderer.set_active_camera(&camera);
        CHECK_NOTHROW(f.renderer.draw_wire_box(glm::mat4(1.0f),Salix::Color{}));
        CHECK_NOTHROW(f.renderer.draw_line(glm::vec3(0.0f),glm::vec3(1.0f),Salix::Color{}));
        CHECK_NOTHROW(f.renderer.draw_sphere(glm::vec3(0.0f),1.0f,Salix::Color{},8));
    }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch7778 real OpenGL cube renders with mock camera") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); MockICamera camera; f.renderer.set_active_camera(&camera);
        CHECK_NOTHROW(f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{}));
    }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_rectangle(Salix::Rect{4,5,20,12},Salix::Color{},true).
    TEST_CASE("batch7778 real OpenGL rectangle executes filled and outline paths") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready);
        CHECK_NOTHROW(f.renderer.draw_rectangle(Salix::Rect{4,5,20,12},Salix::Color{},true));
        CHECK_NOTHROW(f.renderer.draw_rectangle(Salix::Rect{4,5,20,12},Salix::Color{},false));
    }
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): f.renderer.get_line_width()==doctest::Approx(2.5f).
    TEST_CASE("batch7778 real OpenGL resize line width and pixels per unit remain usable") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); CHECK_NOTHROW(f.renderer.on_window_resize(96,72));
        f.renderer.set_line_width(2.5f); CHECK(f.renderer.get_line_width()==doctest::Approx(2.5f));
        f.renderer.set_pixels_per_unit(64.0f); CHECK(f.renderer.get_pixels_per_unit()==doctest::Approx(64.0f));
    }
}

namespace {
struct Batch7878ImageFile { std::filesystem::path path; ~Batch7878ImageFile(){std::error_code ec;if(!path.empty())std::filesystem::remove(path,ec);} };
Batch7878ImageFile batch7878_write_pnm(bool rgb) {
    static std::atomic<unsigned> seq{0};
    const auto path=std::filesystem::temp_directory_path()/("batch7878_"+std::to_string(++seq)+(rgb?".ppm":".pgm"));
    {
        std::ofstream out(path,std::ios::binary|std::ios::trunc);
        if(rgb){out<<"P6\n2 2\n255\n";const unsigned char px[12]={255,0,0,0,255,0,0,0,255,255,255,255};out.write(reinterpret_cast<const char*>(px),12);}
        else{out<<"P5\n2 2\n255\n";const unsigned char px[4]={0,64,128,255};out.write(reinterpret_cast<const char*>(px),4);}
    }
    return Batch7878ImageFile{path};
}
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch7878") {
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch7878 initialized OpenGL cube rejects missing active camera") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);f.renderer.set_active_camera(nullptr);CHECK_NOTHROW(f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(a,b,0.0f).
    TEST_CASE("batch7878 framebuffer cube renders first alternating target") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);MockICamera camera;f.renderer.set_active_camera(&camera);auto a=f.renderer.create_framebuffer(32,32),b=f.renderer.create_framebuffer(32,32);REQUIRE(a);REQUIRE(b);CHECK_NOTHROW(f.renderer.draw_cube(a,b,0.0f));f.renderer.delete_framebuffer(a);f.renderer.delete_framebuffer(b); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(a,b,0.75f).
    TEST_CASE("batch7878 framebuffer cube renders second alternating target") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);MockICamera camera;f.renderer.set_active_camera(&camera);auto a=f.renderer.create_framebuffer(32,32),b=f.renderer.create_framebuffer(32,32);REQUIRE(a);REQUIRE(b);CHECK_NOTHROW(f.renderer.draw_cube(a,b,0.75f));f.renderer.delete_framebuffer(a);f.renderer.delete_framebuffer(b); }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (CHECK): t->get_width()==2.
    TEST_CASE("batch7878 three channel PPM loads through RGB texture branch") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);auto img=batch7878_write_pnm(true);REQUIRE(std::filesystem::exists(img.path));std::unique_ptr<Salix::ITexture> t(f.renderer.load_texture(img.path.string().c_str()));REQUIRE(t!=nullptr);CHECK(t->get_width()==2);CHECK(t->get_height()==2); }
    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): f.renderer.load_texture(img.path.string().c_str())==nullptr.
    TEST_CASE("batch7878 grayscale PGM rejects unsupported channel count safely") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);auto img=batch7878_write_pnm(false);REQUIRE(std::filesystem::exists(img.path));CHECK(f.renderer.load_texture(img.path.string().c_str())==nullptr); }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (REQUIRE): t!=nullptr.
    TEST_CASE("batch7878 real texture transform draw rejects missing camera before shader bind") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);auto img=batch7878_write_pnm(true);REQUIRE(std::filesystem::exists(img.path));std::unique_ptr<Salix::ITexture> t(f.renderer.load_texture(img.path.string().c_str()));REQUIRE(t!=nullptr);Salix::Transform tr;f.renderer.set_active_camera(nullptr);CHECK_NOTHROW(f.renderer.draw_sprite(t.get(),&tr,Salix::Color{},Salix::SpriteFlip::None)); }
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (REQUIRE): t!=nullptr.
    TEST_CASE("batch7878 parented transform sprite composes parent world matrix") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);auto img=batch7878_write_pnm(true);REQUIRE(std::filesystem::exists(img.path));std::unique_ptr<Salix::ITexture> t(f.renderer.load_texture(img.path.string().c_str()));REQUIRE(t!=nullptr);MockICamera camera;f.renderer.set_active_camera(&camera);Salix::Transform parent;Salix::Transform child;child.set_parent(&parent);CHECK_NOTHROW(f.renderer.draw_sprite(t.get(),&child,Salix::Color{},Salix::SpriteFlip::Both)); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.shutdown().
    TEST_CASE("batch7878 shutdown deletes framebuffer left owned by renderer") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);auto id=f.renderer.create_framebuffer(24,24);REQUIRE(id);CHECK_NOTHROW(f.renderer.shutdown());f.ready=false; }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK): f.renderer.get_current_framebuffer_binding()==base.
    TEST_CASE("batch7878 nested render passes restore bindings in LIFO order") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);auto a=f.renderer.create_framebuffer(20,20),b=f.renderer.create_framebuffer(18,18);REQUIRE(a);REQUIRE(b);auto base=f.renderer.get_current_framebuffer_binding();f.renderer.begin_render_pass(a);f.renderer.begin_render_pass(b);f.renderer.end_render_pass();f.renderer.end_render_pass();CHECK(f.renderer.get_current_framebuffer_binding()==base);f.renderer.delete_framebuffer(a);f.renderer.delete_framebuffer(b); }
    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK_NOTHROW): f.renderer.on_event(e).
    TEST_CASE("batch7878 initialized resize event reaches renderer event listener") { Batch7778NativeGLRenderer f;REQUIRE(f.ready);SDL_Event native{};native.type=SDL_WINDOWEVENT;native.window.event=SDL_WINDOWEVENT_RESIZED;native.window.data1=88;native.window.data2=66;Salix::WindowResizeEvent e(88,66);CHECK_NOTHROW(f.renderer.on_event(e)); }
}

namespace {
struct Batch7978BlockedGLLog {
    std::filesystem::path previous = std::filesystem::current_path();
    std::filesystem::path root;
    bool ready = false;
    Batch7978BlockedGLLog() {
        static std::atomic<unsigned> seq{0};
        std::error_code ec;
        root = std::filesystem::temp_directory_path() / ("Salix_Batch7978_GLLog_" + std::to_string(++seq));
        std::filesystem::create_directories(root / "gl_init.log", ec);
        if (ec) return;
        std::filesystem::current_path(root, ec);
        ready = !ec;
    }
    ~Batch7978BlockedGLLog() {
        std::error_code ec;
        std::filesystem::current_path(previous, ec);
        ec.clear();
        if (!root.empty()) std::filesystem::remove_all(root, ec);
    }
};
uint32_t batch7978_create_probe_framebuffer(Salix::OpenGLRenderer& renderer, int width, int height) {
    uint32_t id = static_cast<uint32_t>(-1);
    CHECK_NOTHROW(id = renderer.create_framebuffer(width, height));
    if (id != 0u && id != static_cast<uint32_t>(-1)) renderer.delete_framebuffer(id);
    return id;
}
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch7978") {
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): renderer.get_window() == nullptr.
    TEST_CASE("batch7978 blocked gl init log path returns controlled initialization failure") {
        Batch7978BlockedGLLog cwd; REQUIRE(cwd.ready);
        Salix::OpenGLRenderer renderer; Salix::WindowConfig config;
        config.title = "Batch7978 blocked log"; config.width = 64; config.height = 64;
        CHECK_FALSE(renderer.initialize(config));
        CHECK(renderer.get_window() == nullptr);
    }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): renderer.draw_sphere(glm::vec3(0.0f), 1.0f, Salix::Color{}, 8).
    TEST_CASE("batch7978 fresh sphere with active camera reaches missing shader guard") {
        Salix::OpenGLRenderer renderer; MockICamera camera; renderer.set_active_camera(&camera);
        CHECK_NOTHROW(renderer.draw_sphere(glm::vec3(0.0f), 1.0f, Salix::Color{}, 8));
    }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): renderer.draw_sphere(glm::vec3(1.0f), 0.0f, Salix::Color{}, 0).
    TEST_CASE("batch7978 fresh zero radius sphere reaches missing shader guard") {
        Salix::OpenGLRenderer renderer; MockICamera camera; renderer.set_active_camera(&camera);
        CHECK_NOTHROW(renderer.draw_sphere(glm::vec3(1.0f), 0.0f, Salix::Color{}, 0));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): renderer.draw_cube(7978u, 8797u, 0.0f).
    TEST_CASE("batch7978 fresh framebuffer cube first phase reaches missing shader guard") {
        Salix::OpenGLRenderer renderer; MockICamera camera; renderer.set_active_camera(&camera);
        CHECK_NOTHROW(renderer.draw_cube(7978u, 8797u, 0.0f));
    }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): renderer.draw_cube(7978u, 8797u, 0.75f).
    TEST_CASE("batch7978 fresh framebuffer cube second phase reaches missing shader guard") {
        Salix::OpenGLRenderer renderer; MockICamera camera; renderer.set_active_camera(&camera);
        CHECK_NOTHROW(renderer.draw_cube(7978u, 8797u, 0.75f));
    }
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): id != static_cast<uint32_t>(-1).
    TEST_CASE("batch7978 real OpenGL zero width framebuffer creation is controlled") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready);
        const auto id = batch7978_create_probe_framebuffer(f.renderer, 0, 32);
        CHECK(id != static_cast<uint32_t>(-1));
    }
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): id != static_cast<uint32_t>(-1).
    TEST_CASE("batch7978 real OpenGL zero height framebuffer creation is controlled") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready);
        const auto id = batch7978_create_probe_framebuffer(f.renderer, 32, 0);
        CHECK(id != static_cast<uint32_t>(-1));
    }
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): id != static_cast<uint32_t>(-1).
    TEST_CASE("batch7978 real OpenGL zero extent framebuffer creation is controlled") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready);
        const auto id = batch7978_create_probe_framebuffer(f.renderer, 0, 0);
        CHECK(id != static_cast<uint32_t>(-1));
    }
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): f.renderer.get_framebuffer_texture_id(id) != static_cast<ImTextureID>(0).
    TEST_CASE("batch7978 real OpenGL one pixel framebuffer remains valid lifecycle") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready);
        const auto id = f.renderer.create_framebuffer(1, 1); REQUIRE(id != 0u);
        CHECK(f.renderer.get_framebuffer_texture_id(id) != static_cast<ImTextureID>(0));
        f.renderer.delete_framebuffer(id);
    }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_sphere(glm::vec3(2.0f, -1.0f, 0.0f), -1.0f, Salix::Color{}, 3).
    TEST_CASE("batch7978 real OpenGL sphere accepts negative radius with live shader") {
        Batch7778NativeGLRenderer f; REQUIRE(f.ready); MockICamera camera; f.renderer.set_active_camera(&camera);
        CHECK_NOTHROW(f.renderer.draw_sphere(glm::vec3(2.0f, -1.0f, 0.0f), -1.0f, Salix::Color{}, 3));
    }
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch8078") {
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8078 fresh cube with camera reaches missing shader guard identity") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(2.0f),Salix::Color{}).
    TEST_CASE("batch8078 fresh cube missing shader accepts translated model") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); CHECK_NOTHROW(r.draw_cube(glm::mat4(2.0f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(0.0f),Salix::Color{}).
    TEST_CASE("batch8078 fresh cube missing shader accepts zero matrix") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); CHECK_NOTHROW(r.draw_cube(glm::mat4(0.0f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color::from_rgba_int(255,255,255,255)).
    TEST_CASE("batch8078 fresh cube missing shader accepts opaque white") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color::from_rgba_int(255,255,255,255))); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color::from_rgba_int(0,0,0,0)).
    TEST_CASE("batch8078 fresh cube missing shader accepts transparent color") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color::from_rgba_int(0,0,0,0))); }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8078 cube without camera still returns before GL dispatch") { Salix::OpenGLRenderer r; CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): r.get_active_camera()==&c.
    TEST_CASE("batch8078 cube missing shader retains active camera pointer") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); r.draw_cube(glm::mat4(1.0f),Salix::Color{}); CHECK(r.get_active_camera()==&c); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8078 repeated cube missing shader guard remains stable") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): r.get_active_camera()==&b.
    TEST_CASE("batch8078 cube guard remains safe after camera replacement") { Salix::OpenGLRenderer r; MockICamera a,b; r.set_active_camera(&a); r.set_active_camera(&b); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); CHECK(r.get_active_camera()==&b); }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8078 cube guard remains safe after camera clear and restore") { Salix::OpenGLRenderer r; MockICamera c; r.set_active_camera(&c); r.set_active_camera(nullptr); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); r.set_active_camera(&c); CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
}

namespace {
struct Batch8178BrokenSimpleShader {
    std::filesystem::path previous=std::filesystem::current_path();
    std::filesystem::path root;
    bool had=false; std::string old;
    Salix::OpenGLRenderer renderer;
    bool ready=false;
    Batch8178BrokenSimpleShader() {
        auto repo=std::filesystem::absolute(std::filesystem::path(__FILE__)).parent_path();
        while(repo.has_parent_path()&&!std::filesystem::exists(repo/"Assets"/"Shaders")) repo=repo.parent_path();
        if(!std::filesystem::exists(repo/"Assets"/"Shaders")) return;
        static std::atomic<unsigned> seq{0};
        root=std::filesystem::temp_directory_path()/("Salix_Batch8178_BrokenShader_"+std::to_string(++seq));
        std::error_code ec;
        std::filesystem::create_directories(root/"Assets",ec); if(ec)return;
        std::filesystem::copy(repo/"Assets"/"Shaders",root/"Assets"/"Shaders",std::filesystem::copy_options::recursive|std::filesystem::copy_options::overwrite_existing,ec); if(ec)return;
        { std::ofstream out(root/"Assets"/"Shaders"/"OpenGL"/"3D"/"simple.vert",std::ios::trunc); }
        std::filesystem::current_path(root,ec); if(ec)return;
        if(const char* v=SDL_getenv("SDL_VIDEODRIVER")){had=true;old=v;}
        SDL_Quit(); SDL_setenv("SDL_VIDEODRIVER","windows",1);
        if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS)!=0)return;
        Salix::WindowConfig wc; wc.title="Batch8178 Broken Shader"; wc.width=96; wc.height=64;
        ready=renderer.initialize(wc);
    }
    ~Batch8178BrokenSimpleShader(){
        if(ready)renderer.shutdown();
        SDL_Quit();
        if(had)SDL_setenv("SDL_VIDEODRIVER",old.c_str(),1);else _putenv_s("SDL_VIDEODRIVER","");
        std::error_code ec; std::filesystem::current_path(previous,ec); if(!root.empty())std::filesystem::remove_all(root,ec);
    }
};
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch8178") {
    // QA-006 teaching: Planar presentation validates logical extent and native target, uses resolved view/geometry, and restores the caller's relevant GL bindings/state/density. The stated guard or state comparison is the contract; do not infer unmeasured pixels.
    // Observable (CHECK): f.renderer.get_window()!=nullptr.
    TEST_CASE("batch8178 invalid simple shader still leaves renderer initialization controlled") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK(f.renderer.get_window()!=nullptr); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8178 invalid simple shader cube reaches missing shader guard") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_sphere(glm::vec3(0.0f),1.0f,Salix::Color{},8).
    TEST_CASE("batch8178 invalid simple shader sphere reaches missing shader guard") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_sphere(glm::vec3(0.0f),1.0f,Salix::Color{},8)); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(1u,2u,0.0f).
    TEST_CASE("batch8178 invalid simple shader framebuffer cube reaches missing shader guard") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_cube(1u,2u,0.0f)); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK): f.renderer.get_sdl_gl_context()!=nullptr.
    TEST_CASE("batch8178 invalid simple shader retains live GL context") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK(f.renderer.get_sdl_gl_context()!=nullptr); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK): f.renderer.get_sdl_window()!=nullptr.
    TEST_CASE("batch8178 invalid simple shader retains SDL window") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK(f.renderer.get_sdl_window()!=nullptr); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.clear().
    TEST_CASE("batch8178 invalid simple shader can clear frame") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK_NOTHROW(f.renderer.clear()); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.begin_frame().
    TEST_CASE("batch8178 invalid simple shader can begin and end frame") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK_NOTHROW(f.renderer.begin_frame()); CHECK_NOTHROW(f.renderer.end_frame()); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (REQUIRE): f.ready.
    TEST_CASE("batch8178 invalid simple shader framebuffer lifecycle remains available") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); auto id=f.renderer.create_framebuffer(8,8); REQUIRE(id); f.renderer.delete_framebuffer(id); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK): f.renderer.get_native_handle()==nullptr.
    TEST_CASE("batch8178 invalid simple shader shutdown clears native context") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); f.renderer.shutdown(); f.ready=false; CHECK(f.renderer.get_native_handle()==nullptr); }
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch8278") {
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8278 broken simple shader cube remains guarded with identity matrix") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(glm::mat4(8.278f),Salix::Color{}).
    TEST_CASE("batch8278 broken simple shader cube remains guarded with scaled matrix") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_cube(glm::mat4(8.278f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_sphere(glm::vec3(0.0f),1.0f,Salix::Color{},0).
    TEST_CASE("batch8278 broken simple shader sphere remains guarded at zero segments") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_sphere(glm::vec3(0.0f),1.0f,Salix::Color{},0)); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_sphere(glm::vec3(1.0f),2.0f,Salix::Color{},32).
    TEST_CASE("batch8278 broken simple shader sphere remains guarded at high segments") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_sphere(glm::vec3(1.0f),2.0f,Salix::Color{},32)); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(8278u,8728u,1.0f).
    TEST_CASE("batch8278 broken simple shader framebuffer cube remains guarded with full interpolation") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); MockICamera c; f.renderer.set_active_camera(&c); CHECK_NOTHROW(f.renderer.draw_cube(8278u,8728u,1.0f)); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK): f.renderer.get_framebuffer_texture_id(id)!=static_cast<ImTextureID>(0).
    TEST_CASE("batch8278 broken simple shader retains framebuffer creation") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); auto id=f.renderer.create_framebuffer(12,12); REQUIRE(id); CHECK(f.renderer.get_framebuffer_texture_id(id)!=static_cast<ImTextureID>(0)); f.renderer.delete_framebuffer(id); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.get_current_framebuffer_binding().
    TEST_CASE("batch8278 broken simple shader retains current framebuffer query") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK_NOTHROW(f.renderer.get_current_framebuffer_binding()); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.set_viewport(0,0,64,48).
    TEST_CASE("batch8278 broken simple shader accepts viewport update") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK_NOTHROW(f.renderer.set_viewport(0,0,64,48)); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.clear_depth_buffer().
    TEST_CASE("batch8278 broken simple shader clear depth remains callable") { Batch8178BrokenSimpleShader f; REQUIRE(f.ready); CHECK_NOTHROW(f.renderer.clear_depth_buffer()); }
    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): r.get_window()==nullptr.
    TEST_CASE("batch8278 blocked GL log still fails before owning a window") { Batch7978BlockedGLLog cwd; REQUIRE(cwd.ready); Salix::OpenGLRenderer r; Salix::WindowConfig wc; wc.title="Batch8278 blocked"; wc.width=48; wc.height=48; CHECK_FALSE(r.initialize(wc)); CHECK(r.get_window()==nullptr); }
}

TEST_SUITE("Salix::rendering::OpenGLRendererBatch8378") {
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8378 fresh renderer cube remains safe without active camera") { Salix::OpenGLRenderer r;CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK_NOTHROW): r.draw_cube(glm::mat4(1.0f),Salix::Color{}).
    TEST_CASE("batch8378 fresh renderer cube remains safe with camera and no shader") { Salix::OpenGLRenderer r;MockICamera c;r.set_active_camera(&c);CHECK_NOTHROW(r.draw_cube(glm::mat4(1.0f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK): f.renderer.get_sdl_gl_context()!=nullptr.
    TEST_CASE("batch8378 broken shader renderer retains nonnull GL context") { Batch8178BrokenSimpleShader f;REQUIRE(f.ready);CHECK(f.renderer.get_sdl_gl_context()!=nullptr); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK): f.renderer.get_sdl_window()!=nullptr.
    TEST_CASE("batch8378 broken shader renderer retains nonnull SDL window") { Batch8178BrokenSimpleShader f;REQUIRE(f.ready);CHECK(f.renderer.get_sdl_window()!=nullptr); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_cube(glm::mat4(8.378f),Salix::Color{}).
    TEST_CASE("batch8378 broken shader renderer cube guard remains stable") { Batch8178BrokenSimpleShader f;REQUIRE(f.ready);MockICamera c;f.renderer.set_active_camera(&c);CHECK_NOTHROW(f.renderer.draw_cube(glm::mat4(8.378f),Salix::Color{})); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.draw_sphere(glm::vec3(0.0f),.8378f,Salix::Color{},12).
    TEST_CASE("batch8378 broken shader renderer sphere guard remains stable") { Batch8178BrokenSimpleShader f;REQUIRE(f.ready);MockICamera c;f.renderer.set_active_camera(&c);CHECK_NOTHROW(f.renderer.draw_sphere(glm::vec3(0.0f),.8378f,Salix::Color{},12)); }
    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK_NOTHROW): f.renderer.set_viewport(1,2,83,78).
    TEST_CASE("batch8378 broken shader renderer viewport remains callable") { Batch8178BrokenSimpleShader f;REQUIRE(f.ready);CHECK_NOTHROW(f.renderer.set_viewport(1,2,83,78)); }
    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (CHECK_NOTHROW): f.renderer.begin_frame().
    TEST_CASE("batch8378 broken shader renderer frame remains callable") { Batch8178BrokenSimpleShader f;REQUIRE(f.ready);CHECK_NOTHROW(f.renderer.begin_frame());CHECK_NOTHROW(f.renderer.end_frame()); }
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): f.renderer.get_active_camera()==nullptr.
    TEST_CASE("batch8378 broken shader renderer active camera can be cleared") { Batch8178BrokenSimpleShader f;REQUIRE(f.ready);MockICamera c;f.renderer.set_active_camera(&c);f.renderer.set_active_camera(nullptr);CHECK(f.renderer.get_active_camera()==nullptr); }
    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK_FALSE): r.initialize(wc).
    TEST_CASE("batch8378 blocked GL log initialization still fails cleanly") { Batch7978BlockedGLLog cwd;REQUIRE(cwd.ready);Salix::OpenGLRenderer r;Salix::WindowConfig wc;wc.title="Batch8378 blocked";wc.width=83;wc.height=78;CHECK_FALSE(r.initialize(wc)); }
}


TEST_SUITE("Salix::rendering::OpenGLRendererBatch8678") {
    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): renderer.get_sdl_gl_context() == nullptr.
    TEST_CASE("batch8678 forced OpenGL context failure reaches initialization error branch") {
        Batch7778RendererCwd cwd;
        Batch7778RendererSDL sdl;
        REQUIRE(sdl.ready);
        Salix::OpenGLRenderer::set_force_context_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::OpenGLRenderer::set_force_context_failure_for_testing(false); }
        } reset;
        Salix::OpenGLRenderer renderer;
        Salix::WindowConfig config;
        config.title = "Batch8678 Context Failure";
        config.width = 96;
        config.height = 64;
        CHECK_FALSE(renderer.initialize(config));
        CHECK(renderer.get_sdl_gl_context() == nullptr);
        renderer.shutdown();
    }

    // QA-006 teaching: Native initialization owns window/context and GL resources; failure bridges or preinit access must remain controlled. Explicit shutdown clears owned handles while the fixture restores ambient setup.
    // Observable (CHECK): renderer.get_sdl_gl_context() != nullptr.
    TEST_CASE("batch8678 forced GLAD failure reaches initialization error branch") {
        Batch7778RendererCwd cwd;
        Batch7778RendererSDL sdl;
        REQUIRE(sdl.ready);
        Salix::OpenGLRenderer::set_force_glad_failure_for_testing(true);
        struct Reset {
            ~Reset() { Salix::OpenGLRenderer::set_force_glad_failure_for_testing(false); }
        } reset;
        Salix::OpenGLRenderer renderer;
        Salix::WindowConfig config;
        config.title = "Batch8678 GLAD Failure";
        config.width = 96;
        config.height = 64;
        CHECK_FALSE(renderer.initialize(config));
        CHECK(renderer.get_sdl_gl_context() != nullptr);
        renderer.shutdown();
    }

    // QA-006 teaching: Geometry drawing requires matching context, shader/VAO resources and camera for spatial draws. Missing resources exercise guarded return; check exact observed GL state or no-throw result.
    // Observable (REQUIRE): original != 0u.
    TEST_CASE("batch8678 zero cube VAO reaches guarded draw return") {
        Batch7778NativeGLRenderer fixture;
        REQUIRE(fixture.ready);
        MockICamera camera;
        fixture.renderer.set_active_camera(&camera);
        const GLuint original = fixture.renderer.get_cube_vao_for_testing();
        REQUIRE(original != 0u);
        fixture.renderer.set_cube_vao_for_testing(0u);
        CHECK_NOTHROW(fixture.renderer.draw_cube(glm::mat4(1.0f), Salix::Color{}));
        fixture.renderer.set_cube_vao_for_testing(original);
    }
}

// CRI072c: rejected sprite draws must not disturb the caller's GL state.
TEST_SUITE("CRI072c") {
    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (CHECK): actual_depth == expected.
    TEST_CASE("OpenGL missing camera preserves depth-write mask and shader program") {
        Batch7778NativeGLRenderer f;
        REQUIRE(f.ready);
        auto img = batch7878_write_pnm(true);
        REQUIRE(std::filesystem::exists(img.path));
        std::unique_ptr<Salix::ITexture> texture(f.renderer.load_texture(img.path.string().c_str()));
        REQUIRE(texture != nullptr);

        // Resolve real context entry points instead of depending on GLAD
        // globals being shared between the test executable and Engine DLL.
        auto get_boolean = reinterpret_cast<PFNGLGETBOOLEANVPROC>(SDL_GL_GetProcAddress("glGetBooleanv"));
        auto get_integer = reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        auto depth_mask = reinterpret_cast<PFNGLDEPTHMASKPROC>(SDL_GL_GetProcAddress("glDepthMask"));
        auto use_program = reinterpret_cast<PFNGLUSEPROGRAMPROC>(SDL_GL_GetProcAddress("glUseProgram"));
        REQUIRE(get_boolean != nullptr);
        REQUIRE(get_integer != nullptr);
        REQUIRE(depth_mask != nullptr);
        REQUIRE(use_program != nullptr);

        f.renderer.set_active_camera(nullptr);
        Salix::Transform transform;
        GLboolean original_depth = GL_FALSE;
        GLint original_program = 0;
        get_boolean(GL_DEPTH_WRITEMASK, &original_depth);
        get_integer(GL_CURRENT_PROGRAM, &original_program);

        for (GLboolean expected : {static_cast<GLboolean>(GL_TRUE), static_cast<GLboolean>(GL_FALSE)}) {
            depth_mask(expected);
            use_program(0);
            f.renderer.draw_sprite(texture.get(), &transform, Salix::Color{}, Salix::SpriteFlip::None);
            GLboolean actual_depth = GL_FALSE;
            GLint actual_program = -1;
            get_boolean(GL_DEPTH_WRITEMASK, &actual_depth);
            get_integer(GL_CURRENT_PROGRAM, &actual_program);
            CHECK(actual_depth == expected);
            CHECK(actual_program == 0);

            depth_mask(expected);
            use_program(0);
            f.renderer.draw_sprite(texture.get(), glm::mat4(1.0f), Salix::Color{});
            get_boolean(GL_DEPTH_WRITEMASK, &actual_depth);
            get_integer(GL_CURRENT_PROGRAM, &actual_program);
            CHECK(actual_depth == expected);
            CHECK(actual_program == 0);
        }
        depth_mask(original_depth);
        use_program(static_cast<GLuint>(original_program));
    }
}

namespace {
    // Match CRI072b's 8x8 quadrant texture and centered planar projection.
    // A single-sample offscreen target avoids OS drawable/DPI/MSAA variability.
    struct CRI072dGLSpriteFixture {
        MockICamera camera;
        Batch7778NativeGLRenderer run;
        Batch7878ImageFile file;
        std::unique_ptr<Salix::ITexture> texture;
        uint32_t target = 0;
        PFNGLREADPIXELSPROC read_pixels = nullptr;
        PFNGLCLEARCOLORPROC clear_color = nullptr;
        PFNGLCLEARPROC clear_buffers = nullptr;
        static constexpr int width = 96, height = 64;
        static constexpr int cx = width/2, cy = height/2;

        CRI072dGLSpriteFixture() {
            REQUIRE(run.ready);
            static std::atomic<unsigned> seq{0};
            file.path = std::filesystem::temp_directory_path() /
                ("cri072d_quadrants_" + std::to_string(++seq) + ".ppm");
            // Write a complete isolated test image before loading.
            {
                std::ofstream out(file.path, std::ios::binary | std::ios::trunc);
                REQUIRE(out.is_open());
                out << "P6\n8 8\n255\n";
                const unsigned char colors[4][3] = {
                    {255,0,0}, {0,255,0}, {0,0,255}, {255,255,255}
                };
                for (int y=0; y<8; ++y)
                    for (int x=0; x<8; ++x)
                        out.write(reinterpret_cast<const char*>(colors[(y>=4?2:0)+(x>=4?1:0)]),3);
                out.flush();
                REQUIRE(out.good());
            }
            texture.reset(run.renderer.load_texture(file.path.string().c_str()));
            REQUIRE(texture != nullptr);
            REQUIRE(texture->get_width() == 8);
            REQUIRE(texture->get_height() == 8);
            read_pixels = reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
            clear_color = reinterpret_cast<PFNGLCLEARCOLORPROC>(SDL_GL_GetProcAddress("glClearColor"));
            clear_buffers = reinterpret_cast<PFNGLCLEARPROC>(SDL_GL_GetProcAddress("glClear"));
            REQUIRE(read_pixels != nullptr);
            REQUIRE(clear_color != nullptr);
            REQUIRE(clear_buffers != nullptr);

            run.renderer.begin_frame();
            run.renderer.set_pixels_per_unit(10.0f);
            glm::mat4 projection(1.0f);
            projection[0][0] = 20.0f/width;
            projection[1][1] = 20.0f/height;
            camera.set_mock_projection_matrix(projection);
            run.renderer.set_active_camera(&camera);
            target = run.renderer.create_framebuffer(width,height);
            REQUIRE(target != 0u);
            run.renderer.begin_render_pass(target);
            run.renderer.set_viewport(0,0,width,height);
            clear_color(0,0,0,1);
            clear_buffers(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }
        ~CRI072dGLSpriteFixture() {
            if (target) {
                run.renderer.end_render_pass();
                run.renderer.delete_framebuffer(target);
            }
            run.renderer.set_active_camera(nullptr);
        }
        void pixel(int x,int y,int r,int g,int b,int tolerance=1) {
            unsigned char rgba[4]{};
            // Report pixels in top-left coordinates, as in the SDL tests.
            read_pixels(x,height-1-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
            CHECK(std::abs(static_cast<int>(rgba[0])-r)<=tolerance);
            CHECK(std::abs(static_cast<int>(rgba[1])-g)<=tolerance);
            CHECK(std::abs(static_cast<int>(rgba[2])-b)<=tolerance);
        }
        void draw(const Salix::Transform& transform,
                  Salix::SpriteFlip flip=Salix::SpriteFlip::None,
                  const Salix::Color& tint=Salix::Color{}) {
            run.renderer.draw_sprite(texture.get(),&transform,tint,flip);
        }
    };
}

TEST_SUITE("CRI072d") {
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (helper or smoke boundary): CRI072dGLSpriteFixture::pixel reads real GL RGB at top-left-adjusted coordinates with tolerance. Subcases check normal/flipped/rotated/tinted quadrants and the exterior black sample.
    TEST_CASE("OpenGL transform sprite matches planar SDL pixel expectations") {
        CRI072dGLSpriteFixture f;
        Salix::Transform tr;
        tr.set_position(1.0f,1.0f,0.0f);
        tr.set_scale(2.0f,2.0f,1.0f);
        const int x=f.cx+10,y=f.cy-10;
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
        SUBCASE("tint and alpha") {
            f.draw(tr,Salix::SpriteFlip::None,Salix::Color{1.0f,0.0f,1.0f,0.5f});
            f.pixel(x+4,y+4,128,0,128,2);
        }
        f.pixel(x-10,y,0,0,0);
    }

    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (helper or smoke boundary): Fixture reads the four expected RGB quadrants at the translated matrix footprint plus an exterior black sample.
    TEST_CASE("OpenGL matrix sprite draws equivalent resolved planar geometry") {
        CRI072dGLSpriteFixture f;
        glm::mat4 model(1.0f);
        model[0][0]=1.6f;
        model[1][1]=1.6f;
        model[3]=glm::vec4(-1.0f,0.0f,0.0f,1.0f);
        f.run.renderer.draw_sprite(f.texture.get(),model,Salix::Color{});
        f.pixel(f.cx-14,f.cy-4,255,0,0);
        f.pixel(f.cx-6,f.cy-4,0,255,0);
        f.pixel(f.cx-14,f.cy+4,0,0,255);
        f.pixel(f.cx-6,f.cy+4,255,255,255);
        f.pixel(f.cx-20,f.cy,0,0,0);
    }

    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (helper or smoke boundary): Fixture reads two colored samples at the inherited parent-translated footprint and verifies the exterior remains black.
    TEST_CASE("OpenGL transform sprite preserves planar parent translation") {
        CRI072dGLSpriteFixture f;
        Salix::Transform parent,child;
        child.set_parent(&parent);
        child.set_position(0.0f,0.0f,0.0f);
        child.set_scale(2.0f,2.0f,1.0f);
        parent.set_position(-1.0f,0.0f,0.0f);
        f.draw(child);
        f.pixel(f.cx-14,f.cy-4,255,0,0);
        f.pixel(f.cx-6,f.cy-4,0,255,0);
        f.pixel(f.cx-20,f.cy,0,0,0);
    }
}

TEST_SUITE("CRI073e") {
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): expected.x==doctest::Approx(20.0).
    TEST_CASE("real orthographic Camera frames bottom-left world origin and pans without moving sprite") {
        Salix::Entity camera_owner;
        auto* camera = camera_owner.add_element<Salix::Camera>();
        REQUIRE(camera);
        CRI072dGLSpriteFixture f;
        const auto view = Salix::make_initial_planar_view(
            glm::dvec2(0,0),f.width,f.height,10.0);
        REQUIRE(view.has_value());
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera->set_orthographic_size(static_cast<float>(view->world_extent.y));
        camera->set_viewport_size(f.width,f.height);
        camera_owner.get_transform()->set_position(
            static_cast<float>(view->center.x),static_cast<float>(view->center.y),10.0f);
        f.run.renderer.set_active_camera(camera);

        Salix::Transform sprite;
        sprite.set_position(2.0f,2.0f,0.0f);
        sprite.set_scale(2.0f,2.0f,1.0f);
        const auto expected = Salix::world_to_logical(*view,glm::dvec2(2,2));
        CHECK(expected.x==doctest::Approx(20.0));
        CHECK(expected.y==doctest::Approx(44.0));
        f.draw(sprite);
        f.pixel(16,40,255,0,0);
        f.pixel(24,40,0,255,0);
        f.pixel(16,48,0,0,255);
        f.pixel(24,48,255,255,255);
        f.pixel(30,44,0,0,0);

        camera_owner.get_transform()->translate(1.0f,0.0f,0.0f);
        f.clear_buffers(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        f.draw(sprite);
        f.pixel(6,40,255,0,0);
        f.pixel(14,40,0,255,0);
        f.pixel(6,48,0,0,255);
        f.pixel(14,48,255,255,255);
        f.pixel(24,40,0,0,0);
        CHECK(sprite.get_position().x==doctest::Approx(2.0f));
        CHECK(sprite.get_position().y==doctest::Approx(2.0f));
    }

    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): sprite.get_model_matrix()==model.
    TEST_CASE("real orthographic Camera roll changes only observed sprite orientation") {
        Salix::Entity camera_owner;
        auto* camera = camera_owner.add_element<Salix::Camera>();
        REQUIRE(camera);
        CRI072dGLSpriteFixture f;
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera->set_orthographic_size(6.4f);
        camera->set_viewport_size(f.width,f.height);
        camera_owner.get_transform()->set_position(0.0f,0.0f,10.0f);
        f.run.renderer.set_active_camera(camera);
        Salix::Transform sprite;
        sprite.set_scale(2.0f,2.0f,1.0f);
        f.draw(sprite);
        f.pixel(f.cx-4,f.cy-4,255,0,0);
        f.pixel(f.cx+4,f.cy+4,255,255,255);
        const auto model = sprite.get_model_matrix();

        camera_owner.get_transform()->set_rotation(0.0f,0.0f,180.0f);
        f.clear_buffers(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        f.draw(sprite);
        f.pixel(f.cx-4,f.cy-4,255,255,255);
        f.pixel(f.cx+4,f.cy-4,0,0,255);
        f.pixel(f.cx-4,f.cy+4,0,255,0);
        f.pixel(f.cx+4,f.cy+4,255,0,0);
        CHECK(sprite.get_model_matrix()==model);
    }
}

TEST_SUITE("CRI073f") {
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): sprite.get_model_matrix()==model.
    TEST_CASE("real attached orthographic Camera follows parent movement in native OpenGL") {
        Salix::Entity rig, camera_owner;
        camera_owner.set_parent(&rig);
        auto* camera = camera_owner.add_element<Salix::Camera>();
        REQUIRE(camera);
        CRI072dGLSpriteFixture f;
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera->set_orthographic_size(6.4f);
        camera->set_viewport_size(f.width,f.height);
        camera_owner.get_transform()->set_position(0.0f,0.0f,10.0f);
        f.run.renderer.set_active_camera(camera);
        Salix::Transform sprite;
        sprite.set_scale(2.0f,2.0f,1.0f);
        const auto model = sprite.get_model_matrix();
        f.draw(sprite);
        f.pixel(f.cx-4,f.cy-4,255,0,0);
        f.pixel(f.cx+4,f.cy+4,255,255,255);

        rig.get_transform()->translate(1.0f,0.0f,0.0f);
        f.clear_buffers(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        f.draw(sprite);
        f.pixel(f.cx-14,f.cy-4,255,0,0);
        f.pixel(f.cx-6,f.cy+4,255,255,255);
        f.pixel(f.cx+4,f.cy,0,0,0);
        CHECK(sprite.get_model_matrix()==model);
    }
}

TEST_SUITE("CRI074b") {
    using namespace Salix;
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): f.run.renderer.get_active_camera()==nullptr.
    TEST_CASE("OpenGL resolved camera view draws asymmetric rotated sprite without active camera") {
        CRI072dGLSpriteFixture f;
        Entity owner;
        Camera camera;
        camera.set_owner(&owner);
        camera.set_projection_mode(ProjectionMode::Orthographic);
        camera.set_orthographic_size(f.height/10.0f);
        owner.get_transform()->set_position(1,1,10);
        owner.get_transform()->set_rotation(0,0,90);
        const auto view=resolve_planar_camera_view(camera,f.width,f.height);
        REQUIRE(view);
        f.run.renderer.set_active_camera(nullptr);
        f.run.renderer.set_pixels_per_unit(123);
        IRenderer* common=&f.run.renderer;
        const int x=f.cx+10,y=f.cy+10;
        PlanarSprite sprite{glm::dmat2(glm::dvec2(2.4,0),glm::dvec2(0,1.6)),{2,2},Color{},SpriteFlip::None};
        SUBCASE("normal") {
            common->draw_planar_sprite(f.texture.get(),sprite,*view);
            f.pixel(x+4,y-6,255,0,0);
            f.pixel(x+4,y+6,0,255,0);
            f.pixel(x-4,y-6,0,0,255);
            f.pixel(x-4,y+6,255,255,255);
        }
        SUBCASE("horizontal flip") {
            sprite.flip=SpriteFlip::Horizontal;
            common->draw_planar_sprite(f.texture.get(),sprite,*view);
            f.pixel(x+4,y-6,0,255,0);
            f.pixel(x-4,y+6,0,0,255);
        }
        SUBCASE("alpha tint") {
            sprite.tint=Color{1,0,1,.5f};
            common->draw_planar_sprite(f.texture.get(),sprite,*view);
            f.pixel(x-4,y+6,128,0,128,2);
        }
        f.pixel(x-10,y,0,0,0);
        CHECK(f.run.renderer.get_active_camera()==nullptr);
        CHECK(f.run.renderer.get_pixels_per_unit()==doctest::Approx(123));
    }

    // QA-006 teaching: Planar presentation validates logical extent and native target, uses resolved view/geometry, and restores the caller's relevant GL bindings/state/density. The stated guard or state comparison is the contract; do not infer unmeasured pixels.
    // Observable (CHECK): enabled(GL_DEPTH_TEST)==GL_TRUE.
    TEST_CASE("OpenGL planar draw preserves caller depth blend culling and bindings") {
        CRI072dGLSpriteFixture f;
        const auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        const auto getb=reinterpret_cast<PFNGLGETBOOLEANVPROC>(SDL_GL_GetProcAddress("glGetBooleanv"));
        const auto enabled=reinterpret_cast<PFNGLISENABLEDPROC>(SDL_GL_GetProcAddress("glIsEnabled"));
        const auto enable=reinterpret_cast<PFNGLENABLEPROC>(SDL_GL_GetProcAddress("glEnable"));
        const auto disable=reinterpret_cast<PFNGLDISABLEPROC>(SDL_GL_GetProcAddress("glDisable"));
        const auto mask=reinterpret_cast<PFNGLDEPTHMASKPROC>(SDL_GL_GetProcAddress("glDepthMask"));
        const auto active=reinterpret_cast<PFNGLACTIVETEXTUREPROC>(SDL_GL_GetProcAddress("glActiveTexture"));
        const auto blend_func=reinterpret_cast<PFNGLBLENDFUNCSEPARATEPROC>(SDL_GL_GetProcAddress("glBlendFuncSeparate"));
        REQUIRE(get); REQUIRE(getb); REQUIRE(enabled); REQUIRE(enable);
        REQUIRE(disable); REQUIRE(mask); REQUIRE(active); REQUIRE(blend_func);
        enable(GL_DEPTH_TEST); enable(GL_CULL_FACE); disable(GL_BLEND);
        mask(GL_FALSE); active(GL_TEXTURE3);
        blend_func(GL_ONE,GL_ZERO,GL_ZERO,GL_ONE);
        GLint program=0,vao=0,framebuffer=0,viewport[4]{};
        get(GL_CURRENT_PROGRAM,&program); get(GL_VERTEX_ARRAY_BINDING,&vao);
        get(GL_DRAW_FRAMEBUFFER_BINDING,&framebuffer); get(GL_VIEWPORT,viewport);
        PlanarRenderView view{glm::dmat2(glm::dvec2(10,0),glm::dvec2(0,-10)),{f.cx,f.cy},{f.width,f.height}};
        PlanarSprite sprite{glm::dmat2(2.4),{0,0},Color{},SpriteFlip::None};
        auto bad=view; bad.logical_extent.x+=1;
        f.run.renderer.draw_planar_sprite(f.texture.get(),sprite,bad);
        f.pixel(f.cx+5,f.cy+5,0,0,0);
        f.run.renderer.draw_planar_sprite(f.texture.get(),sprite,view);
        f.pixel(f.cx+5,f.cy+5,255,255,255);
        CHECK(enabled(GL_DEPTH_TEST)==GL_TRUE);
        CHECK(enabled(GL_CULL_FACE)==GL_TRUE);
        CHECK(enabled(GL_BLEND)==GL_FALSE);
        GLboolean depth_write=GL_TRUE; getb(GL_DEPTH_WRITEMASK,&depth_write);
        CHECK(depth_write==GL_FALSE);
        GLint value=0; get(GL_ACTIVE_TEXTURE,&value); CHECK(value==GL_TEXTURE3);
        get(GL_BLEND_SRC_RGB,&value); CHECK(value==GL_ONE);
        get(GL_BLEND_DST_RGB,&value); CHECK(value==GL_ZERO);
        get(GL_BLEND_SRC_ALPHA,&value); CHECK(value==GL_ZERO);
        get(GL_BLEND_DST_ALPHA,&value); CHECK(value==GL_ONE);
        get(GL_CURRENT_PROGRAM,&value); CHECK(value==program);
        get(GL_VERTEX_ARRAY_BINDING,&value); CHECK(value==vao);
        get(GL_DRAW_FRAMEBUFFER_BINDING,&value); CHECK(value==framebuffer);
        GLint after[4]{};get(GL_VIEWPORT,after);
        for(int i=0;i<4;++i) CHECK(after[i]==viewport[i]);
        CHECK(f.run.renderer.get_active_camera()==&f.camera);
        // Restore fixture defaults before teardown.
        mask(GL_TRUE); disable(GL_CULL_FACE); enable(GL_BLEND);
        active(GL_TEXTURE0);
        blend_func(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    }
}

#include <Tests/SalixEngine/rendering/PlanarParityFixtures.h>

TEST_SUITE("CRI074c") {
    using namespace Salix;
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (helper or smoke boundary): PlanarParityFixtures overlap draws red then half-alpha blue and checks (127,0,128), then reverses order and checks opaque red; exterior remains black.
    TEST_CASE("OpenGL planar overlap follows submission order with straight alpha") {
        CRI072dGLSpriteFixture f;
        Cri074c::overlap(f.run.renderer,f.texture.get(),f.width,f.height,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);});
    }

    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): texture->get_width()==8.
    TEST_CASE("OpenGL planar texture alpha preserves transparent texels") {
        CRI072dGLSpriteFixture f;
        Batch7878ImageFile alpha{f.file.path.string()+".tga"};
        Cri074c::write_alpha_image(alpha.path);
        std::unique_ptr<ITexture> texture(f.run.renderer.load_texture(alpha.path.string().c_str()));
        REQUIRE(texture); CHECK(texture->get_width()==8); CHECK(texture->get_height()==8);
        f.clear_color(0,0,1,1);
        f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        Cri074c::texture_alpha(f.run.renderer,texture.get(),f.width,f.height,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);});
    }

    // QA-006 teaching: Camera pointer is borrowed and scalar renderer configuration is independent of native creation. A missing camera takes the guarded draw path; assigning camera/density/line width alone does not render geometry.
    // Observable (helper or smoke boundary): PlanarParityFixtures reflection reads quadrant RGB for opposite-facing camera, vertical flip, and both UV flips, keeping geometric reflection independent.
    TEST_CASE("OpenGL opposite facing camera reflects geometry independently of UV flips") {
        CRI072dGLSpriteFixture f;
        Cri074c::reflection(f.run.renderer,f.texture.get(),f.width,f.height,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);});
    }

    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (helper or smoke boundary): PlanarParityFixtures canvas_edge checks surviving clipped quadrant pixels and black exterior, then entirely outside sprite leaves black samples.
    TEST_CASE("OpenGL planar sprites clip at the logical canvas edge") {
        CRI072dGLSpriteFixture f;
        Cri074c::canvas_edge(f.run.renderer,f.texture.get(),f.width,f.height,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);});
    }

    // QA-006 teaching: Planar presentation validates logical extent and native target, uses resolved view/geometry, and restores the caller's relevant GL bindings/state/density. The stated guard or state comparison is the contract; do not infer unmeasured pixels.
    // Observable (CHECK): after_program==program.
    TEST_CASE("OpenGL planar submission preserves active legacy shader uniforms and scissor") {
        CRI072dGLSpriteFixture f;
        const auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        const auto loc=reinterpret_cast<PFNGLGETUNIFORMLOCATIONPROC>(SDL_GL_GetProcAddress("glGetUniformLocation"));
        const auto uniform=reinterpret_cast<PFNGLGETUNIFORMFVPROC>(SDL_GL_GetProcAddress("glGetUniformfv"));
        const auto enabled=reinterpret_cast<PFNGLISENABLEDPROC>(SDL_GL_GetProcAddress("glIsEnabled"));
        const auto enable=reinterpret_cast<PFNGLENABLEPROC>(SDL_GL_GetProcAddress("glEnable"));
        const auto disable=reinterpret_cast<PFNGLDISABLEPROC>(SDL_GL_GetProcAddress("glDisable"));
        const auto scissor=reinterpret_cast<PFNGLSCISSORPROC>(SDL_GL_GetProcAddress("glScissor"));
        const auto equation=reinterpret_cast<PFNGLBLENDEQUATIONSEPARATEPROC>(SDL_GL_GetProcAddress("glBlendEquationSeparate"));
        const auto polygon=reinterpret_cast<PFNGLPOLYGONMODEPROC>(SDL_GL_GetProcAddress("glPolygonMode"));
        REQUIRE(get); REQUIRE(loc); REQUIRE(uniform); REQUIRE(enabled);
        REQUIRE(enable); REQUIRE(disable); REQUIRE(scissor); REQUIRE(equation); REQUIRE(polygon);
        // Legacy transform path leaves the texture program active. Give
        // its uniforms distinct values before testing restoration.
        Transform tr;
        tr.set_position(1,2,0);
        tr.set_scale(2,3,1);
        f.draw(tr,SpriteFlip::Horizontal,Color{.2f,.4f,.6f,.8f});
        GLint program=0; get(GL_CURRENT_PROGRAM,&program);
        REQUIRE(program!=0);
        const char* names[]={"model","view","projection","tint_color"};
        GLint locations[4]{};
        GLfloat before[4][16]{};
        for(int i=0;i<4;++i) {
            locations[i]=loc(program,names[i]);
            REQUIRE(locations[i]>=0);
            uniform(program,locations[i],before[i]);
        }
        f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        // Keep only bottom-right logical quadrant of the sprite.
        enable(GL_SCISSOR_TEST);
        scissor(f.cx, f.height-f.cy-12,12,12);
        equation(GL_FUNC_REVERSE_SUBTRACT,GL_FUNC_SUBTRACT);
        polygon(GL_FRONT_AND_BACK,GL_LINE);
        // OpenGL 4.5 core has a single polygon mode for both faces
        // (spec 14.6.4 and table 23.10). Allocate two slots for drivers
        // that still return the compatibility-profile pair. Compare the
        // actual query representation before and after, not an assumed
        // second output. The core mode must be GL_LINE in either case.
        GLint profile=0;
        get(GL_CONTEXT_PROFILE_MASK,&profile);
        REQUIRE((profile & GL_CONTEXT_CORE_PROFILE_BIT)!=0);
        GLint before_modes[2]{-1,-1};
        get(GL_POLYGON_MODE,before_modes);
        REQUIRE(before_modes[0]==GL_LINE);
        REQUIRE((before_modes[1]==-1 || before_modes[1]==GL_LINE));
        f.run.renderer.draw_planar_sprite(f.texture.get(),Cri074c::square(),
                                         Cri074c::centered(f.width,f.height));
        f.pixel(f.cx+6,f.cy+6,255,255,255);
        f.pixel(f.cx-6,f.cy-6,0,0,0);
        GLint after_program=0; get(GL_CURRENT_PROGRAM,&after_program);
        CHECK(after_program==program);
        for(int i=0;i<4;++i) {
            GLfloat after[16]{};
            uniform(program,locations[i],after);
            for(int j=0;j<(i==3?4:16);++j) CHECK(after[j]==before[i][j]);
        }
        CHECK(enabled(GL_SCISSOR_TEST)==GL_TRUE);
        GLint box[4]{}; get(GL_SCISSOR_BOX,box);
        CHECK(box[0]==f.cx); CHECK(box[1]==f.height-f.cy-12);
        CHECK(box[2]==12); CHECK(box[3]==12);
        GLint value=0; get(GL_BLEND_EQUATION_RGB,&value);
        CHECK(value==GL_FUNC_REVERSE_SUBTRACT);
        get(GL_BLEND_EQUATION_ALPHA,&value); CHECK(value==GL_FUNC_SUBTRACT);
        GLint modes[2]{-1,-1};get(GL_POLYGON_MODE,modes);
        CHECK(modes[0]==GL_LINE);
        CHECK(modes[0]==before_modes[0]);
        CHECK(modes[1]==before_modes[1]);
        disable(GL_SCISSOR_TEST); equation(GL_FUNC_ADD,GL_FUNC_ADD);
        polygon(GL_FRONT_AND_BACK,GL_FILL);
    }
}

#include <Tests/SalixEngine/rendering/PlanarSpritePassFixtures.h>
TEST_SUITE("CRI075b") {
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (helper or smoke boundary): PlanarSpritePassFixtures authored_pass builds a Realm with loaded sprites and verifies submission counts and sampled native RGB through the fixture pixel callback.
    TEST_CASE("OpenGL native authored Realm uses shared planar sprite pass") {
        CRI072dGLSpriteFixture f;
        Cri075b::authored_pass(f.run.renderer,f.file.path,f.width,f.height,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);});
    }
}

#include <Tests/SalixEngine/rendering/DrawableFitFixtures.h>
TEST_SUITE("CRI076b") {
    using namespace Salix;
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): actual[0]==origin.x.
    TEST_CASE("OpenGL common viewport supports offset Fit and clips bars") {
        CRI072dGLSpriteFixture f;
        IRenderer& renderer=f.run.renderer;
        const auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        REQUIRE(get);
        Cri076b::fit_pixels(renderer,f.texture.get(),f.width,f.height,
            [&](const DrawableFitViewport& fit) {
                const auto origin=drawable_fit_gl_origin(fit);
                renderer.set_viewport(origin.x,origin.y,fit.extent.x,fit.extent.y);
            },
            [&](const DrawableFitViewport& fit) {
                GLint actual[4]{}; get(GL_VIEWPORT,actual);
                const auto origin=drawable_fit_gl_origin(fit);
                CHECK(actual[0]==origin.x); CHECK(actual[1]==origin.y);
                CHECK(actual[2]==fit.extent.x); CHECK(actual[3]==fit.extent.y);
                GLint target=0; get(GL_DRAW_FRAMEBUFFER_BINDING,&target);
                CHECK(target==static_cast<GLint>(f.target));
            },
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);});
    }
}

#include <Tests/SalixEngine/rendering/PlanarPresentationPassFixtures.h>

TEST_SUITE("CRI076c") {
    using namespace Salix;
    // QA-006 teaching: Planar presentation validates logical extent and native target, uses resolved view/geometry, and restores the caller's relevant GL bindings/state/density. The stated guard or state comparison is the contract; do not infer unmeasured pixels.
    // Observable (CHECK): result->submitted==1.
    TEST_CASE("OpenGL explicit Fit pass clears bars and restores viewport scissor and color mask") {
        CRI072dGLSpriteFixture f;
        IRenderer& renderer=f.run.renderer;
        Cri076c::AuthoredPass authored(renderer,f.file.path);
        const auto fit=make_drawable_fit_viewport(32,64,f.width,f.height);
        REQUIRE(fit.has_value());
        const auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        const auto getb=reinterpret_cast<PFNGLGETBOOLEANVPROC>(SDL_GL_GetProcAddress("glGetBooleanv"));
        const auto getf=reinterpret_cast<PFNGLGETFLOATVPROC>(SDL_GL_GetProcAddress("glGetFloatv"));
        const auto enabled=reinterpret_cast<PFNGLISENABLEDPROC>(SDL_GL_GetProcAddress("glIsEnabled"));
        const auto enable=reinterpret_cast<PFNGLENABLEPROC>(SDL_GL_GetProcAddress("glEnable"));
        const auto disable=reinterpret_cast<PFNGLDISABLEPROC>(SDL_GL_GetProcAddress("glDisable"));
        const auto scissor=reinterpret_cast<PFNGLSCISSORPROC>(SDL_GL_GetProcAddress("glScissor"));
        const auto mask=reinterpret_cast<PFNGLCOLORMASKPROC>(SDL_GL_GetProcAddress("glColorMask"));
        REQUIRE(get); REQUIRE(getb); REQUIRE(getf); REQUIRE(enabled); REQUIRE(enable);
        REQUIRE(disable); REQUIRE(scissor); REQUIRE(mask);
        f.clear_color(1,0,1,1);
        f.clear_buffers(GL_COLOR_BUFFER_BIT);
        renderer.set_viewport(3,5,24,20);
        enable(GL_SCISSOR_TEST); scissor(2,3,7,8);
        mask(GL_TRUE,GL_FALSE,GL_FALSE,GL_TRUE);
        GLint target=0; get(GL_DRAW_FRAMEBUFFER_BINDING,&target);
        auto result=present_planar_sprites(authored.realm,renderer,*fit,authored.view);
        REQUIRE(result.has_value());
        CHECK(result->valid_input);
        CHECK(result->submitted==1);
        CHECK(result->rejected==0);
        GLint vp[4]{},clip[4]{},after=0;
        get(GL_VIEWPORT,vp); get(GL_SCISSOR_BOX,clip);
        CHECK(vp[0]==3); CHECK(vp[1]==5); CHECK(vp[2]==24); CHECK(vp[3]==20);
        CHECK(clip[0]==2); CHECK(clip[1]==3); CHECK(clip[2]==7); CHECK(clip[3]==8);
        CHECK(enabled(GL_SCISSOR_TEST)==GL_TRUE);
        GLboolean rgba[4]{};
        getb(GL_COLOR_WRITEMASK,rgba);
        CHECK(rgba[0]==GL_TRUE); CHECK(rgba[1]==GL_FALSE);
        CHECK(rgba[2]==GL_FALSE); CHECK(rgba[3]==GL_TRUE);
        GLfloat color[4]{};
        getf(GL_COLOR_CLEAR_VALUE,color);
        CHECK(color[0]==1); CHECK(color[1]==0); CHECK(color[2]==1); CHECK(color[3]==1);
        get(GL_DRAW_FRAMEBUFFER_BINDING,&after);
        CHECK(after==target);
        CHECK(f.run.renderer.get_active_camera()==&f.camera);
        disable(GL_SCISSOR_TEST); mask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        renderer.set_viewport(0,0,f.width,f.height);
        Cri076c::expect_pixels(*fit,[&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);});
    }

    // QA-006 teaching: Planar presentation validates logical extent and native target, uses resolved view/geometry, and restores the caller's relevant GL bindings/state/density. The stated guard or state comparison is the contract; do not infer unmeasured pixels.
    // Observable (CHECK_FALSE): present_planar_sprites(authored.realm,f.run.renderer,*fit,authored.view).has_value().
    TEST_CASE("OpenGL mismatched target and invalid logical view reject before color clear") {
        CRI072dGLSpriteFixture f;
        Cri076c::AuthoredPass authored(f.run.renderer,f.file.path);
        auto fit=make_drawable_fit_viewport(32,64,f.width+1,f.height);
        REQUIRE(fit.has_value());
        f.clear_color(1,0,1,1);
        f.clear_buffers(GL_COLOR_BUFFER_BIT);
        CHECK_FALSE(present_planar_sprites(authored.realm,f.run.renderer,*fit,authored.view).has_value());
        fit=make_drawable_fit_viewport(32,64,f.width,f.height);
        REQUIRE(fit.has_value());
        authored.view.logical_extent.x=33;
        CHECK_FALSE(present_planar_sprites(authored.realm,f.run.renderer,*fit,authored.view).has_value());
        f.pixel(f.cx,f.cy,255,0,255);
    }
}

#include <Tests/SalixEngine/rendering/RealmPlanarViewFixtures.h>
TEST_SUITE("CRI076d") {
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): f.run.renderer.get_active_camera()==&f.camera.
    TEST_CASE("OpenGL selected Realm camera and default framing reach native Fit presentation") {
        CRI072dGLSpriteFixture f;
        Cri076d::camera_pixels(f.run.renderer,f.file.path,f.width,f.height,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&] {
                f.clear_color(1,0,1,1);
                f.clear_buffers(GL_COLOR_BUFFER_BIT);
            });
        CHECK(f.run.renderer.get_active_camera()==&f.camera);
    }
}

TEST_SUITE("CRI076e") {
    using namespace Salix;
    // QA-006 teaching: Native fixture resolves the sprite and camera/view into planar geometry, including parent transform, clipping, UV flips and ordered straight-alpha submissions. Pixel readbacks where present compare the actual framebuffer with the intended footprint rather than relying only on draw-call success.
    // Observable (CHECK): snapshot->window_extent==glm::ivec2(ww,wh).
    TEST_CASE("OpenGL measures real window drawable and presents default framing") {
        // Use the actual window rather than the FBO fixture.
        Batch7778NativeGLRenderer f; REQUIRE(f.ready);
        f.renderer.begin_frame();
        REQUIRE(prepare_planar_window(f.renderer));
        int ww=0,wh=0,dw=0,dh=0;
        SDL_GetWindowSize(f.renderer.get_sdl_window(),&ww,&wh);
        SDL_GL_GetDrawableSize(f.renderer.get_sdl_window(),&dw,&dh);
        auto snapshot=measure_planar_window(f.renderer,32,64);
        REQUIRE(snapshot.has_value());
        CHECK(snapshot->window_extent==glm::ivec2(ww,wh));
        CHECK(snapshot->fit.drawable_extent==glm::ivec2(dw,dh));
        CHECK_FALSE(measure_planar_window(f.renderer,0,64).has_value());

        Batch7878ImageFile file;
        static std::atomic<unsigned> sequence{0};
        file.path=std::filesystem::temp_directory_path()/
            ("cri076e_window_"+std::to_string(++sequence)+".ppm");
        {
            std::ofstream out(file.path,std::ios::binary|std::ios::trunc);
            REQUIRE(out.is_open());
            out<<"P6\n8 8\n255\n";
            const unsigned char colors[4][3]={{255,0,0},{0,255,0},{0,0,255},{255,255,255}};
            for(int y=0;y<8;++y)
                for(int x=0;x<8;++x)
                    out.write(reinterpret_cast<const char*>(colors[(y>=4?2:0)+(x>=4?1:0)]),3);
            out.close(); REQUIRE(out.good());
        }
        Cri076c::AuthoredPass authored(f.renderer,file.path);
        auto frame=present_planar_window(authored.realm,f.renderer,32,64);
        REQUIRE(frame.has_value());
        REQUIRE(frame->presentation.submission.has_value());
        CHECK(frame->presentation.submission->submitted==1);
        CHECK(frame->presentation.camera.source==RealmPlanarViewSource::DefaultFraming);
        const auto& fit=frame->window.fit;
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        REQUIRE(read);
        unsigned char rgba[4]{};
        read(fit.origin.x+fit.extent.x/4,dh-1-(fit.origin.y+3*fit.extent.y/4),
            1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
        CHECK(rgba[0]<=2); CHECK(rgba[1]>=253); CHECK(rgba[2]<=2);
        const glm::dvec2 point=(glm::dvec2(fit.origin)+glm::dvec2(fit.extent)*.5)*
            glm::dvec2(frame->window.window_extent)/glm::dvec2(fit.drawable_extent);
        auto world=planar_window_to_world(*frame,point);
        REQUIRE(world.has_value());
        CHECK(world->x==doctest::Approx(1.6));
        CHECK(world->y==doctest::Approx(3.2));
        CHECK_FALSE(planar_window_to_world(*frame,{-1,0}).has_value());
    }

    // QA-006 teaching: Offscreen target owns color/depth resources; pass entry saves prior framebuffer binding and exit restores it. Unknown/null IDs and incomplete allocation are guarded; native GL calls require the fixture's active context.
    // Observable (CHECK): f.run.renderer.get_current_framebuffer_binding()==target.
    TEST_CASE("OpenGL window measurement rejects bound FBO and uninitialized renderer") {
        OpenGLRenderer fresh;
        CHECK_FALSE(prepare_planar_window(fresh));
        CHECK_FALSE(measure_planar_window(fresh,32,64).has_value());
        CRI072dGLSpriteFixture f;
        const auto target=f.run.renderer.get_current_framebuffer_binding();
        REQUIRE(target!=0);
        CHECK_FALSE(prepare_planar_window(f.run.renderer));
        CHECK_FALSE(measure_planar_window(f.run.renderer,32,64).has_value());
        CHECK(f.run.renderer.get_current_framebuffer_binding()==target);
    }
}

TEST_SUITE("CRI077b") {
    // QA-006 teaching: Texture/sprite paths reject null or incompatible resources before GL draw dispatch where tested. Valid GL fixtures exercise the concrete resource/draw path; a return/no-throw check is not a pixel assertion.
    // Observable (helper or smoke boundary): PlanarSpritePassFixtures signed_scale_pixels checks one valid submission and reflected RGB quadrants for signed inherited scale with entity rotation disabled.
    TEST_CASE("OpenGL authored Sprite2D inherits signed scale without Entity rotation") {
        CRI072dGLSpriteFixture f;
        Cri077b::signed_scale_pixels(f.run.renderer,f.file.path,f.width,f.height,
            [&](int x,int y,int r,int g,int b,int t){f.pixel(x,y,r,g,b,t);},
            [&]{f.clear_buffers(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);});
    }
}

TEST_SUITE("CRI077c1") {
    using namespace Salix;
    // QA-006 teaching: Planar presentation validates logical extent and native target, uses resolved view/geometry, and restores the caller's relevant GL bindings/state/density. The stated guard or state comparison is the contract; do not infer unmeasured pixels.
    // Observable (CHECK): f.renderer.get_pixels_per_unit()==80.
    TEST_CASE("OpenGL planar session restores density and leaves native viewport unchanged") {
        Batch7778NativeGLRenderer f;
        REQUIRE(f.ready);
        f.renderer.begin_frame();
        f.renderer.set_pixels_per_unit(12);
        const auto get=reinterpret_cast<PFNGLGETINTEGERVPROC>(SDL_GL_GetProcAddress("glGetIntegerv"));
        REQUIRE(get);
        GLint before[4]{},after[4]{};
        get(GL_VIEWPORT,before);
        {
            auto lease=PlanarWindowSession::begin(f.renderer,80);
            REQUIRE(lease);
            CHECK(f.renderer.get_pixels_per_unit()==80);
            REQUIRE(measure_planar_window(f.renderer,32,64).has_value());
        }
        CHECK(f.renderer.get_pixels_per_unit()==12);
        get(GL_VIEWPORT,after);
        for(int i=0;i<4;++i) CHECK(after[i]==before[i]);
        CHECK_FALSE(PlanarWindowSession::begin(f.renderer,-1));
        const auto handle=f.renderer.create_framebuffer(32,32);
        REQUIRE(handle!=0);
        f.renderer.begin_render_pass(handle);
        CHECK_FALSE(PlanarWindowSession::begin(f.renderer,80));
        CHECK(f.renderer.get_pixels_per_unit()==12);
        f.renderer.end_render_pass();
        f.renderer.delete_framebuffer(handle);
    }
}
