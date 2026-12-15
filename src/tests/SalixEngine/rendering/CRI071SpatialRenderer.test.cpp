// QA-006: CRI071 tests interface capability separation, not shader rendering. Compile-time traits reject spatial methods on common IRenderer and SDLRenderer; OpenGLRenderer supplies IRenderer3D through one unambiguous base.
// Concrete renderers are NOT initialized here. MockICamera is borrowed while in scope; setting or clearing the active-camera pointer must not transfer ownership.
#include <doctest.h>
#include <Salix/rendering/IRenderer3D.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <type_traits>
#include <utility>

static_assert(std::is_base_of<Salix::IRenderer, Salix::IRenderer3D>::value,
              "Spatial renderers must support the common contract");
static_assert(std::is_convertible<Salix::OpenGLRenderer*, Salix::IRenderer*>::value,
              "OpenGL has a single unambiguous common renderer base");
static_assert(!std::is_base_of<Salix::IRenderer3D, Salix::SDLRenderer>::value,
              "SDL does not advertise spatial rendering");
static_assert(std::is_abstract<Salix::IRenderer3D>::value,
              "Spatial contract is not a concrete backend");

TEST_SUITE("CRI071") {
    // QA-006 teaching: From a common IRenderer pointer, OpenGL exposes IRenderer3D and roundtrips exactly the borrowed MockICamera*; no native window/context or pixels are required.
    TEST_CASE("OpenGL exposes spatial interface through the common renderer") {
        Salix::OpenGLRenderer renderer;
        Salix::IRenderer* common = &renderer;
        auto* spatial = dynamic_cast<Salix::IRenderer3D*>(common);
        REQUIRE(spatial != nullptr);
        CHECK(static_cast<Salix::IRenderer*>(spatial) == common);
        CHECK(spatial->get_active_camera() == nullptr);
        MockICamera camera;
        spatial->set_active_camera(&camera);
        CHECK(spatial->get_active_camera() == &camera);
        CHECK(renderer.get_active_camera() == &camera);
        spatial->set_active_camera(nullptr);
        CHECK(renderer.get_active_camera() == nullptr);
    }

    // QA-006 teaching: An uninitialized SDL common renderer has neither the spatial IRenderer3D interface nor a live window; caller must not infer 3D features from the common API.
    TEST_CASE("SDL common renderer does not expose spatial interface") {
        Salix::SDLRenderer renderer;
        Salix::IRenderer* common = &renderer;
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
        CHECK(common->get_window() == nullptr);
    }
}

namespace {
    template<class T, class = void> struct HasDepthClear : std::false_type {};
    template<class T> struct HasDepthClear<T, std::void_t<decltype(
        std::declval<T&>().clear_depth_buffer())>> : std::true_type {};
    template<class T, class = void> struct HasCameraSet : std::false_type {};
    template<class T> struct HasCameraSet<T, std::void_t<decltype(
        std::declval<T&>().set_active_camera(nullptr))>> : std::true_type {};
    template<class T, class = void> struct HasCameraGet : std::false_type {};
    template<class T> struct HasCameraGet<T, std::void_t<decltype(
        std::declval<T&>().get_active_camera())>> : std::true_type {};
    template<class T, class = void> struct HasMatrixSprite : std::false_type {};
    template<class T> struct HasMatrixSprite<T, std::void_t<decltype(
        std::declval<T&>().draw_sprite(nullptr, std::declval<const glm::mat4&>(),
                                      std::declval<const Salix::Color&>()))>> : std::true_type {};
    static_assert(!HasDepthClear<Salix::IRenderer>::value && HasDepthClear<Salix::IRenderer3D>::value);
    static_assert(!HasCameraSet<Salix::IRenderer>::value && HasCameraSet<Salix::IRenderer3D>::value);
    static_assert(!HasCameraGet<Salix::IRenderer>::value && HasCameraGet<Salix::IRenderer3D>::value);
    static_assert(!HasMatrixSprite<Salix::IRenderer>::value && HasMatrixSprite<Salix::IRenderer3D>::value);
    static_assert(!HasDepthClear<Salix::SDLRenderer>::value && !HasCameraSet<Salix::SDLRenderer>::value &&
                  !HasCameraGet<Salix::SDLRenderer>::value && !HasMatrixSprite<Salix::SDLRenderer>::value);
}

namespace {
    template<class T, class = void> struct HasSpatialLine : std::false_type {};
    template<class T> struct HasSpatialLine<T, std::void_t<decltype(
        std::declval<T&>().draw_line(glm::vec3{}, glm::vec3{}, Salix::Color{}))>> : std::true_type {};
    template<class T, class = void> struct HasWireBox : std::false_type {};
    template<class T> struct HasWireBox<T, std::void_t<decltype(
        std::declval<T&>().draw_wire_box(glm::mat4{}, Salix::Color{}))>> : std::true_type {};
    template<class T, class = void> struct HasSphere : std::false_type {};
    template<class T> struct HasSphere<T, std::void_t<decltype(
        std::declval<T&>().draw_sphere(glm::vec3{}, 1.0f, Salix::Color{}))>> : std::true_type {};
    template<class T, class = void> struct HasLineWidthGet : std::false_type {};
    template<class T> struct HasLineWidthGet<T, std::void_t<decltype(
        std::declval<const T&>().get_line_width())>> : std::true_type {};
    template<class T, class = void> struct HasLineWidthSet : std::false_type {};
    template<class T> struct HasLineWidthSet<T, std::void_t<decltype(
        std::declval<T&>().set_line_width(1.0f))>> : std::true_type {};
    static_assert(!HasSpatialLine<Salix::IRenderer>::value && HasSpatialLine<Salix::IRenderer3D>::value);
    static_assert(!HasWireBox<Salix::IRenderer>::value && HasWireBox<Salix::IRenderer3D>::value);
    static_assert(!HasSphere<Salix::IRenderer>::value && HasSphere<Salix::IRenderer3D>::value);
    static_assert(!HasLineWidthGet<Salix::IRenderer>::value && HasLineWidthGet<Salix::IRenderer3D>::value);
    static_assert(!HasLineWidthSet<Salix::IRenderer>::value && HasLineWidthSet<Salix::IRenderer3D>::value);
    static_assert(!HasSpatialLine<Salix::SDLRenderer>::value && !HasWireBox<Salix::SDLRenderer>::value &&
                  !HasSphere<Salix::SDLRenderer>::value && !HasLineWidthGet<Salix::SDLRenderer>::value &&
                  !HasLineWidthSet<Salix::SDLRenderer>::value);
}
