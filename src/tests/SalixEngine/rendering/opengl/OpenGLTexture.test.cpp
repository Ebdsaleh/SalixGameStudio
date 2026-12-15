// QA-006: This is a NATIVE Windows SDL/OpenGL texture integration fixture, not a mock renderer. Batch7778OpenGLTextureFixture locates checked-in shaders and one sample PNG, temporarily selects SDL_VIDEODRIVER=windows, creates OpenGLRenderer/MockICamera, then restores SDL state and previous working directory.
// Renderer::load_texture constructs OpenGLTexture wrappers over allocated GLuint texture IDs. Call renderer.purge_texture(texture) BEFORE renderer shutdown to release native GL storage in the correct current context; get_imgui_texture_id is a borrowed numeric GL handle, not ownership transfer to ImGui.
// draw_texture/draw_sprite tests check safe command dispatch with real GL context, NOT framebuffer pixels or correct sprite UV orientation. The zero-ID wrapper case covers the destructor's inert invalid-resource branch without a GL context.
#include <doctest.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/rendering/opengl/OpenGLTexture.h>
#include <Salix/rendering/ITexture.h>
#include <Salix/ecs/Transform.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <SDL.h>
#include <filesystem>
#include <cstdlib>
#include <string>
#include <memory>

namespace {
struct Batch7778OpenGLTextureFixture {
    std::filesystem::path previous=std::filesystem::current_path();
    std::filesystem::path root;
    bool had=false;std::string old;bool sdl_ready=false;
    Salix::OpenGLRenderer renderer;MockICamera camera;bool ready=false;
    Batch7778OpenGLTextureFixture(){
        auto p=std::filesystem::absolute(std::filesystem::path(__FILE__)).parent_path();while(p.has_parent_path()&&!std::filesystem::exists(p/"Assets"/"Shaders"))p=p.parent_path();root=p;
        if(std::filesystem::exists(root/"Assets"/"Shaders"))std::filesystem::current_path(root);
        if(const char* v=SDL_getenv("SDL_VIDEODRIVER")){had=true;old=v;}SDL_Quit();SDL_setenv("SDL_VIDEODRIVER","windows",1);sdl_ready=SDL_Init(SDL_INIT_VIDEO)==0;if(!sdl_ready)return;
        Salix::WindowConfig wc;wc.title="Batch7778 OpenGLTexture";wc.width=96;wc.height=64;ready=renderer.initialize(wc);if(ready)renderer.set_active_camera(&camera);
    }
    ~Batch7778OpenGLTextureFixture(){renderer.shutdown();SDL_Quit();if(had)SDL_setenv("SDL_VIDEODRIVER",old.c_str(),1);else _putenv_s("SDL_VIDEODRIVER","");std::error_code ec;std::filesystem::current_path(previous,ec);}
    std::string image() const {return (root/"src"/"Salix"/"resources"/"templates"/"default"/"Assets"/"Images"/"sprites"/"test.png").string();}
};
}

TEST_SUITE("Salix::rendering::OpenGLTextureBatch7778") {
    // QA-006 teaching: With a real initialized OpenGLRenderer and checked-in PNG, load_texture must return a concrete ITexture whose width and height are positive; renderer owns its purge boundary.
    TEST_CASE("batch7778 OpenGL texture loads through exported texture interface") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);CHECK(t->get_width()>0);CHECK(t->get_height()>0);f.renderer.purge_texture(t); }
    // QA-006 teaching: The native GLuint-backed texture exposes a nonzero ImGui identifier, but that opaque ID alone does not prove that ImGui owns or displays its pixels.
    TEST_CASE("batch7778 OpenGL texture exposes nonzero ImGui texture id") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);CHECK(t->get_imgui_texture_id()!=static_cast<ImTextureID>(0));f.renderer.purge_texture(t); }
    // QA-006 teaching: Two independent loads of the same PNG via renderer create distinct allocated GL texture IDs until explicitly purged; this is not AssetManager caching.
    TEST_CASE("batch7778 two OpenGL texture loads produce independent GPU ids") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* a=f.renderer.load_texture(f.image().c_str());Salix::ITexture* b=f.renderer.load_texture(f.image().c_str());REQUIRE(a!=nullptr);REQUIRE(b!=nullptr);CHECK(a->get_imgui_texture_id()!=b->get_imgui_texture_id());f.renderer.purge_texture(a);f.renderer.purge_texture(b); }
    // QA-006 teaching: Rectangle convenience draw_texture must accept a valid native texture and destination Rect without throwing; no glReadPixels check is made here.
    TEST_CASE("batch7778 OpenGL texture draws through rectangle convenience path") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);CHECK_NOTHROW(f.renderer.draw_texture(t,Salix::Rect{0,0,32,32}));f.renderer.purge_texture(t); }
    // QA-006 teaching: Sprite draw with no flip must safely dispatch Transform, tint and loaded native texture through OpenGL renderer.
    TEST_CASE("batch7778 OpenGL texture sprite draws without flip") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);Salix::Transform tr;CHECK_NOTHROW(f.renderer.draw_sprite(t,&tr,Salix::Color{},Salix::SpriteFlip::None));f.renderer.purge_texture(t); }
    // QA-006 teaching: Horizontal flip exercises the corresponding native sprite command path without asserting actual sampled UV orientation.
    TEST_CASE("batch7778 OpenGL texture sprite draws with horizontal flip") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);Salix::Transform tr;CHECK_NOTHROW(f.renderer.draw_sprite(t,&tr,Salix::Color{},Salix::SpriteFlip::Horizontal));f.renderer.purge_texture(t); }
    // QA-006 teaching: Vertical flip is a distinct flag path; test verifies no exception under live GL rather than pixel orientation.
    TEST_CASE("batch7778 OpenGL texture sprite draws with vertical flip") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);Salix::Transform tr;CHECK_NOTHROW(f.renderer.draw_sprite(t,&tr,Salix::Color{},Salix::SpriteFlip::Vertical));f.renderer.purge_texture(t); }
    // QA-006 teaching: Combined horizontal/vertical flip must remain safe in OpenGL sprite submission and not transfer ownership of texture.
    TEST_CASE("batch7778 OpenGL texture sprite draws with both flips") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);Salix::Transform tr;CHECK_NOTHROW(f.renderer.draw_sprite(t,&tr,Salix::Color{},Salix::SpriteFlip::Both));f.renderer.purge_texture(t); }
    // QA-006 teaching: Matrix overload forwards an explicit identity glm::mat4 model instead of a Transform pointer; no framebuffer samples are examined.
    TEST_CASE("batch7778 OpenGL texture matrix sprite overload renders") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);Salix::ITexture* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);CHECK_NOTHROW(f.renderer.draw_sprite(t,glm::mat4(1.0f),Salix::Color{}));f.renderer.purge_texture(t); }
    // QA-006 teaching: renderer.purge_texture must release its owned GL texture in a valid context before renderer destruction, preventing a stale GL resource lifetime.
    TEST_CASE("batch7778 OpenGL texture destruction occurs through renderer purge") { Batch7778OpenGLTextureFixture f;REQUIRE(f.ready);auto* t=f.renderer.load_texture(f.image().c_str());REQUIRE(t!=nullptr);CHECK_NOTHROW(f.renderer.purge_texture(t)); }
}


TEST_SUITE("Salix::rendering::OpenGLTextureBatch8578") {
    // QA-006 teaching: OpenGLTexture(0,w,h) preserves dimensions and returns zero ImGui ID; destruction must skip glDeleteTextures for already-invalid resource ID.
    TEST_CASE("batch8578 zero id OpenGL texture destruction follows invalid resource branch") {
        {
            Salix::OpenGLTexture texture(0, 8, 4);
            CHECK(texture.get_id() == 0);
            CHECK(texture.get_width() == 8);
            CHECK(texture.get_height() == 4);
            CHECK(texture.get_imgui_texture_id() == static_cast<ImTextureID>(0));
        }
        CHECK(true);
    }
}
