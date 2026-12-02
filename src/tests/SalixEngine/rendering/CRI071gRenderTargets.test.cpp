#include <doctest.h>
#include <Salix/rendering/IRenderTargetProvider.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <type_traits>
#include <utility>

namespace {
template<class T, class = void> struct HasFramebuffer : std::false_type {};
template<class T> struct HasFramebuffer<T, std::void_t<decltype(
    std::declval<T&>().create_framebuffer(1, 1))>> : std::true_type {};
static_assert(!HasFramebuffer<Salix::IRenderer>::value);
static_assert(!HasFramebuffer<Salix::IRenderer3D>::value);
static_assert(!HasFramebuffer<Salix::SDLRenderer>::value);
static_assert(HasFramebuffer<Salix::IRenderTargetProvider>::value);
static_assert(!std::is_base_of<Salix::IRenderer, Salix::IRenderTargetProvider>::value);
static_assert(std::is_convertible<Salix::OpenGLRenderer*, Salix::IRenderer*>::value);
}

TEST_SUITE("CRI071g") {
    TEST_CASE("OpenGL exposes independent offscreen and spatial capabilities") {
        Salix::OpenGLRenderer gl;
        Salix::IRenderer* common = &gl;
        auto* targets = dynamic_cast<Salix::IRenderTargetProvider*>(common);
        REQUIRE(targets != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer*>(targets) == common);
    }
    TEST_CASE("offscreen capability is independent of spatial rendering") {
        MockTargetRenderer target;
        MockSpatialRenderer spatial;
        Salix::IRenderer* a = &target;
        Salix::IRenderer* b = &spatial;
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(a) != nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(a) == nullptr);
        CHECK(dynamic_cast<Salix::IRenderTargetProvider*>(b) == nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(b) != nullptr);
    }
}
