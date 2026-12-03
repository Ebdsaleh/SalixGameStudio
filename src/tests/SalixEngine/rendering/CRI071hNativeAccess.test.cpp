#include <doctest.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Salix/gui/imgui/sdl/SDLImGui.h>
#include <Salix/gui/imgui/opengl/OpenGLImGui.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <Tests/SalixEngine/mocking/window/MockIWindow.h>
#include <type_traits>
#include <utility>

namespace {
template<class T, class = void> struct HasNative : std::false_type {};
template<class T> struct HasNative<T, std::void_t<decltype(std::declval<T&>().get_native_handle())>> : std::true_type {};
template<class T, class = void> struct HasSDLWindow : std::false_type {};
template<class T> struct HasSDLWindow<T, std::void_t<decltype(std::declval<T&>().get_sdl_window())>> : std::true_type {};
template<class T, class = void> struct HasGLContext : std::false_type {};
template<class T> struct HasGLContext<T, std::void_t<decltype(std::declval<T&>().get_sdl_gl_context())>> : std::true_type {};
template<class T, class = void> struct HasGLCast : std::false_type {};
template<class T> struct HasGLCast<T, std::void_t<decltype(std::declval<T&>().as_opengl_renderer())>> : std::true_type {};
static_assert(!HasNative<Salix::IRenderer>::value && !HasSDLWindow<Salix::IRenderer>::value);
static_assert(!HasGLContext<Salix::IRenderer>::value && !HasGLCast<Salix::IRenderer>::value);
static_assert(!HasGLContext<Salix::SDLRenderer>::value);
}

TEST_SUITE("CRI071h") {
    TEST_CASE("typed SDL access is independent from spatial rendering") {
        Salix::SDLRenderer sdl;
        Salix::OpenGLRenderer gl;
        Salix::IRenderer* common = &sdl;
        auto* access = dynamic_cast<Salix::ISDLRendererAccess*>(common);
        REQUIRE(access);
        CHECK(access->get_sdl_renderer() == nullptr);
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
        common = &gl;
        CHECK(dynamic_cast<Salix::ISDLRendererAccess*>(common) == nullptr);
        CHECK(gl.get_sdl_gl_context() == nullptr);
    }
    TEST_CASE("SDL GUI rejects OpenGL and ordinary mock before native backend setup") {
        Salix::SDLImGui gui;
        MockIWindow window;
        // The window is non-null but must not be dereferenced by a rejected backend.
        window.native_handle = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x71));
        Salix::OpenGLRenderer gl;
        MockIRenderer common;
        CHECK_FALSE(gui.initialize(&window, &gl, nullptr, nullptr, nullptr));
        CHECK_FALSE(gui.initialize(&window, &common, nullptr, nullptr, nullptr));
        CHECK(gui.get_context() == nullptr);
    }
    TEST_CASE("OpenGL GUI rejects SDL access and uninitialized OpenGL renderer") {
        Salix::OpenGLImGui gui;
        MockIWindow window;
        window.native_handle = reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x71));
        MockSDLRenderer sdl;
        sdl.native_renderer = reinterpret_cast<SDL_Renderer*>(static_cast<std::uintptr_t>(0x72));
        Salix::OpenGLRenderer gl;
        CHECK_FALSE(gui.initialize(&window, &sdl, nullptr, nullptr, nullptr));
        CHECK_FALSE(gui.initialize(&window, &gl, nullptr, nullptr, nullptr));
        CHECK(gui.get_context() == nullptr);
    }
}
