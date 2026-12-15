// QA-006: Native drawable Fit uses integer pixel viewport extents while logical Fit is continuous; SDL and GL have different Y origins.
// These pure coordinate transforms use measured drawable/window sizes and half-open inclusion, not guessed DPI or actual GPU rendering.
#include <doctest.h>
#include <Salix/math/PlanarDrawablePresentation.h>
#include <Salix/ecs/Entity.h>
#include <limits>

namespace {
    void expect075_fit(const glm::dvec2& p,double x,double y) {
        CHECK(p.x==doctest::Approx(x).epsilon(1e-9));
        CHECK(p.y==doctest::Approx(y).epsilon(1e-9));
    }
}

TEST_SUITE("CRI076a") {
    using namespace Salix;
    // QA-006 teaching: Aspect-preserving Fit of 640x480 into 1920x1080 yields integer left/right bars and a 1440x1080 viewport with equal effective axes.
    TEST_CASE("native Fit rectangle preserves exact common aspect ratios") {
        auto f=make_drawable_fit_viewport(640,480,1920,1080);
        REQUIRE(f.has_value());
        CHECK(f->origin==glm::ivec2(240,0));
        CHECK(f->extent==glm::ivec2(1440,1080));
        CHECK(drawable_fit_gl_origin(*f)==glm::ivec2(240,0));
        expect075_fit(drawable_fit_scale(*f),2.25,2.25);
        expect075_fit(logical_to_drawable(*f,{640,480}),1680,1080);
    }

    // QA-006 teaching: Odd-height bars have deterministic top-left origin, and GL's bottom-left origin differs by one native pixel when bars are asymmetric.
    TEST_CASE("odd letterbox bars have deterministic native origin") {
        auto f=make_drawable_fit_viewport(1280,720,720,1280);
        REQUIRE(f.has_value());
        CHECK(f->origin==glm::ivec2(0,437));
        CHECK(f->extent==glm::ivec2(720,405));
        CHECK(drawable_fit_gl_origin(*f)==glm::ivec2(0,438));
        CHECK(f->origin.y+f->extent.y+drawable_fit_gl_origin(*f).y==1280);
        auto wide=make_drawable_fit_viewport(640,480,1921,1080);
        REQUIRE(wide.has_value());
        CHECK(wide->origin==glm::ivec2(240,0));
        CHECK(wide->extent==glm::ivec2(1440,1080));
        CHECK(wide->drawable_extent.x-wide->origin.x-wide->extent.x==241);
    }

    // QA-006 teaching: Integer rounding can give slightly different effective X and Y scales at fractional sizes; preserve the measured pixel geometry.
    TEST_CASE("fractional Fit rounds nearest with independent effective scales") {
        auto f=make_drawable_fit_viewport(640,480,641,481);
        REQUIRE(f.has_value());
        CHECK(f->origin==glm::ivec2(0,0));
        CHECK(f->extent==glm::ivec2(641,481));
        expect075_fit(drawable_fit_scale(*f),641.0/640,481.0/480);
        auto half=make_drawable_fit_viewport(4,2,5,5);
        REQUIRE(half.has_value());
        CHECK(half->extent==glm::ivec2(5,3));
        auto small=make_drawable_fit_viewport(1280,720,320,180);
        REQUIRE(small.has_value());
        expect075_fit(drawable_fit_scale(*small),.25,.25);
    }

    // QA-006 teaching: Inverse native mapping excludes bars, nonfinite coordinates and right/bottom boundaries, while roundtripping interior logical points.
    TEST_CASE("native inverse rejects bars and half-open boundaries") {
        auto f=make_drawable_fit_viewport(1280,720,720,1280);
        REQUIRE(f.has_value());
        const auto origin=drawable_to_logical(*f,{0,437});
        REQUIRE(origin.has_value());
        expect075_fit(*origin,0,0);
        CHECK_FALSE(drawable_to_logical(*f,{1,436.999}).has_value());
        CHECK_FALSE(drawable_to_logical(*f,{720,500}).has_value());
        CHECK_FALSE(drawable_to_logical(*f,{1,842}).has_value());
        CHECK_FALSE(drawable_to_logical(*f,{-1,500}).has_value());
        CHECK_FALSE(drawable_to_logical(*f,{1,std::numeric_limits<double>::quiet_NaN()}).has_value());
        for(auto p : {glm::dvec2(0,0),glm::dvec2(151.25,233.75),glm::dvec2(1279.5,719.5)}) {
            auto back=drawable_to_logical(*f,logical_to_drawable(*f,p));
            REQUIRE(back.has_value());
            expect075_fit(*back,p.x,p.y);
        }
    }

    // QA-006 teaching: Window input must be scaled using measured drawable/window ratio on each axis, not a platform DPI assumption.
    TEST_CASE("window input uses measured drawable ratios instead of guessed DPI") {
        auto f=make_drawable_fit_viewport(640,480,1920,1080);
        REQUIRE(f.has_value());
        auto p=window_to_logical(*f,960,720,{480,360});
        REQUIRE(p.has_value());
        expect075_fit(*p,320,240);
        CHECK_FALSE(window_to_logical(*f,960,720,{119.9,360}).has_value());
        CHECK_FALSE(window_to_logical(*f,960,720,{840,360}).has_value());
        CHECK_FALSE(window_to_logical(*f,960,720,{480,720}).has_value());
        CHECK_FALSE(window_to_logical(*f,0,720,{0,0}).has_value());
        CHECK_FALSE(window_to_logical(*f,960,720,{0,std::numeric_limits<double>::infinity()}).has_value());
    }

    // QA-006 teaching: Adapting a rotated Camera to the native fitted rectangle applies viewport origin exactly once and does not mutate the logical view.
    TEST_CASE("drawable view adapts rolled camera without double-applying viewport origin") {
        Entity rig;
        Camera camera;
        camera.set_owner(&rig);
        camera.set_projection_mode(ProjectionMode::Orthographic);
        camera.set_orthographic_size(4.8f);
        rig.get_transform()->set_position(1,2,10);
        rig.get_transform()->set_rotation(0,0,37);
        const auto logical=resolve_planar_camera_view(camera,640,480);
        REQUIRE(logical.has_value());
        const glm::dvec2 world(2,3);
        const auto point=world_to_logical(*logical,world);
        for(auto size : {glm::ivec2(1921,1080),glm::ivec2(641,481),glm::ivec2(800,1200)}) {
            auto f=make_drawable_fit_viewport(640,480,size.x,size.y);
            REQUIRE(f.has_value());
            auto view=make_drawable_planar_view(*f,*logical);
            REQUIRE(view.has_value());
            CHECK(view->logical_extent==glm::dvec2(f->extent));
            const auto drawable=logical_to_drawable(*f,point);
            const auto local=world_to_logical(*view,world);
            expect075_fit(local+glm::dvec2(f->origin),drawable.x,drawable.y);
            const auto input=drawable_to_logical(*f,drawable);
            REQUIRE(input.has_value());
            expect075_fit(logical_to_world(*logical,*input),world.x,world.y);
        }
        CHECK(logical->logical_extent==glm::dvec2(640,480));
    }

    // QA-006 teaching: Invalid/minimized dimensions, incompatible logical extents, singular matrices and nonfinite offsets are rejected before pixel use.
    TEST_CASE("invalid dimensions and mismatched view are rejected") {
        CHECK_FALSE(make_drawable_fit_viewport(0,480,1920,1080).has_value());
        CHECK_FALSE(make_drawable_fit_viewport(640,-1,1920,1080).has_value());
        CHECK_FALSE(make_drawable_fit_viewport(640,480,0,1080).has_value());
        CHECK_FALSE(make_drawable_fit_viewport(640,480,1920,0).has_value());
        CHECK_FALSE(make_drawable_fit_viewport(10000,1,1,1).has_value());
        auto f=make_drawable_fit_viewport(640,480,1920,1080);
        REQUIRE(f.has_value());
        PlanarRenderView view{glm::dmat2(1),{0,0},{640,480}};
        REQUIRE(make_drawable_planar_view(*f,view).has_value());
        view.logical_extent.x=800;
        CHECK_FALSE(make_drawable_planar_view(*f,view).has_value());
        view.logical_extent.x=640;
        view.world_to_logical_linear=glm::dmat2(0);
        CHECK_FALSE(make_drawable_planar_view(*f,view).has_value());
        view.world_to_logical_linear=glm::dmat2(1);
        view.logical_offset.x=std::numeric_limits<double>::infinity();
        CHECK_FALSE(make_drawable_planar_view(*f,view).has_value());
    }

    // QA-006 teaching: Large integer dimensions require overflow-safe aspect products and deterministic integer bar rounding.
    TEST_CASE("integer aspect calculations avoid overflow at large dimensions") {
        const int m=(std::numeric_limits<int>::max)();
        auto f=make_drawable_fit_viewport(m,m,m,m-1);
        REQUIRE(f.has_value());
        CHECK(f->extent==glm::ivec2(m-1,m-1));
        CHECK(f->origin==glm::ivec2(0,0));
        auto wide=make_drawable_fit_viewport(m,m-1,m-1,m);
        REQUIRE(wide.has_value());
        CHECK(wide->extent==glm::ivec2(m-1,m-2));
        CHECK(wide->origin==glm::ivec2(0,1));
    }
}
