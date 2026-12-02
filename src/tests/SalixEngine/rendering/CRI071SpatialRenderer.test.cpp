#include <doctest.h>
#include <Salix/rendering/IRenderer3D.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Tests/SalixEngine/mocking/rendering/MockICamera.h>
#include <type_traits>

static_assert(std::is_base_of<Salix::IRenderer, Salix::IRenderer3D>::value,
              "Spatial renderers must support the common contract");
static_assert(std::is_convertible<Salix::OpenGLRenderer*, Salix::IRenderer*>::value,
              "OpenGL has a single unambiguous common renderer base");
static_assert(!std::is_base_of<Salix::IRenderer3D, Salix::SDLRenderer>::value,
              "SDL does not advertise spatial rendering");
static_assert(std::is_abstract<Salix::IRenderer3D>::value,
              "Spatial contract is not a concrete backend");

TEST_SUITE("CRI071") {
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
        CHECK(common->get_active_camera() == &camera);
        spatial->set_active_camera(nullptr);
        CHECK(renderer.get_active_camera() == nullptr);
    }

    TEST_CASE("SDL common renderer does not expose spatial interface") {
        Salix::SDLRenderer renderer;
        Salix::IRenderer* common = &renderer;
        CHECK(dynamic_cast<Salix::IRenderer3D*>(common) == nullptr);
        CHECK(common->get_window() == nullptr);
    }
}
