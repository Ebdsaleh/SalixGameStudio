// QA-006: Pure logical Fit and initial planar world transforms form an inverse input/render mapping, with world +Y up and logical +Y down.
// Continuous Fit may produce fractional bar origins; it must not be mistaken for the integer native-drawable variant or a real renderer viewport.
#include <doctest.h>
#include <Salix/math/PlanarPresentation.h>
#include <limits>

namespace {
    void check_xy(const glm::dvec2& actual, double x, double y) {
        CHECK(actual.x == doctest::Approx(x).epsilon(1.0e-9));
        CHECK(actual.y == doctest::Approx(y).epsilon(1.0e-9));
    }
}

TEST_SUITE("CRI073b") {
    // QA-006 teaching: Fit centres a 4:3 logical canvas in a wide drawable and maps origin/endpoints with one uniform scale.
    TEST_CASE("Fit centers a 640 by 480 canvas in a 1920 by 1080 drawable") {
        const auto fit = Salix::make_fit_viewport(640,480,1920,1080);
        REQUIRE(fit.has_value());
        check_xy(fit->origin,240,0);
        check_xy(fit->extent,1440,1080);
        CHECK(fit->scale == doctest::Approx(2.25));
        check_xy(Salix::logical_to_drawable(*fit,glm::dvec2(0,0)),240,0);
        check_xy(Salix::logical_to_drawable(*fit,glm::dvec2(640,480)),1680,1080);
    }

    // QA-006 teaching: Matching aspect fills the drawable, while portrait output adds top/bottom bars excluded by the inverse mapping.
    TEST_CASE("Fit supports matching aspect and top bottom bars") {
        const auto match = Salix::make_fit_viewport(1280,720,1920,1080);
        REQUIRE(match.has_value());
        check_xy(match->origin,0,0);
        check_xy(match->extent,1920,1080);
        CHECK(match->scale == doctest::Approx(1.5));

        const auto tall = Salix::make_fit_viewport(1280,720,720,1280);
        REQUIRE(tall.has_value());
        check_xy(tall->origin,0,437.5);
        check_xy(tall->extent,720,405);
        CHECK(tall->scale == doctest::Approx(0.5625));
        CHECK_FALSE(Salix::drawable_to_logical(*tall,glm::dvec2(360,437)).has_value());
        const auto center = Salix::drawable_to_logical(*tall,glm::dvec2(360,640));
        REQUIRE(center.has_value());
        check_xy(*center,640,360);
    }

    // QA-006 teaching: Continuous Fit preserves aspect even when drawable sizes are odd, unlike integer rounded native Fit.
    TEST_CASE("Fit preserves continuous aspect at odd sizes and downscaling") {
        const auto fit = Salix::make_fit_viewport(640,480,641,481);
        REQUIRE(fit.has_value());
        CHECK(fit->extent.x / fit->extent.y == doctest::Approx(4.0/3.0));
        check_xy(fit->origin,0,0.125);
        check_xy(fit->extent,641,480.75);
        const auto small = Salix::make_fit_viewport(1280,720,320,180);
        REQUIRE(small.has_value());
        CHECK(small->scale == doctest::Approx(0.25));
        check_xy(small->extent,320,180);
    }

    // QA-006 teaching: Nonpositive logical or drawable extents, including minimized windows, cannot produce a valid Fit mapping.
    TEST_CASE("Fit rejects invalid and minimized dimensions") {
        CHECK_FALSE(Salix::make_fit_viewport(0,480,1920,1080).has_value());
        CHECK_FALSE(Salix::make_fit_viewport(640,-1,1920,1080).has_value());
        CHECK_FALSE(Salix::make_fit_viewport(640,480,0,1080).has_value());
        CHECK_FALSE(Salix::make_fit_viewport(640,480,1920,0).has_value());
        CHECK_FALSE(Salix::make_fit_viewport(640,480,1920,-1).has_value());
    }

    // QA-006 teaching: Inverse drawable input must roundtrip interior points and reject bars, excluded far edges and nonfinite values.
    TEST_CASE("Fit inverse maps drawable input and rejects bars and excluded edges") {
        const auto fit = Salix::make_fit_viewport(640,480,1920,1080);
        REQUIRE(fit.has_value());
        const auto origin = Salix::drawable_to_logical(*fit,glm::dvec2(240,0));
        REQUIRE(origin.has_value());
        check_xy(*origin,0,0);
        for (const auto& point : {glm::dvec2(0,0),glm::dvec2(51.25,79.5),
                                  glm::dvec2(320,240),glm::dvec2(639.5,479.5)}) {
            const auto result = Salix::drawable_to_logical(
                *fit,Salix::logical_to_drawable(*fit,point));
            REQUIRE(result.has_value());
            check_xy(*result,point.x,point.y);
        }
        CHECK_FALSE(Salix::drawable_to_logical(*fit,glm::dvec2(239.9,100)).has_value());
        CHECK_FALSE(Salix::drawable_to_logical(*fit,glm::dvec2(1680,100)).has_value());
        CHECK_FALSE(Salix::drawable_to_logical(*fit,glm::dvec2(240,1080)).has_value());
        CHECK_FALSE(Salix::drawable_to_logical(*fit,glm::dvec2(240,-1)).has_value());
        CHECK_FALSE(Salix::drawable_to_logical(*fit,glm::dvec2(
            std::numeric_limits<double>::quiet_NaN(),100)).has_value());
        CHECK_FALSE(Salix::drawable_to_logical(*fit,glm::dvec2(
            240,std::numeric_limits<double>::infinity())).has_value());
    }

    // QA-006 teaching: Initial view uses world +Y up and logical Y down, framing lower-left origin with measured PPU and invertible centre.
    TEST_CASE("Initial Y up world view frames origin at bottom left") {
        const auto view = Salix::make_initial_planar_view(glm::dvec2(0,0),1280,720,100);
        REQUIRE(view.has_value());
        check_xy(view->center,6.4,3.6);
        check_xy(view->world_extent,12.8,7.2);
        check_xy(Salix::world_to_logical(*view,glm::dvec2(0,0)),0,720);
        check_xy(Salix::world_to_logical(*view,glm::dvec2(12.8,0)),1280,720);
        check_xy(Salix::world_to_logical(*view,glm::dvec2(0,7.2)),0,0);
        check_xy(Salix::world_to_logical(*view,glm::dvec2(12.8,7.2)),1280,0);
        check_xy(Salix::logical_to_world(*view,glm::dvec2(640,360)),6.4,3.6);
    }

    // QA-006 teaching: Changing view centre or world extent changes screen coordinates without changing the original world point.
    TEST_CASE("Moving and zooming a planar view does not relocate the world") {
        auto view = Salix::make_initial_planar_view(glm::dvec2(-10,-5),1000,500,100);
        REQUIRE(view.has_value());
        check_xy(view->center,-5,-2.5);
        const glm::dvec2 point(-5,-2.5);
        check_xy(Salix::world_to_logical(*view,point),500,250);
        view->center += glm::dvec2(1,1);
        check_xy(Salix::world_to_logical(*view,point),400,350);
        view->world_extent *= 0.5;
        check_xy(Salix::world_to_logical(*view,point),300,450);
        check_xy(Salix::logical_to_world(*view,glm::dvec2(300,450)),-5,-2.5);
        check_xy(point,-5,-2.5);
    }

    // QA-006 teaching: Composable world/logical/Fit mappings must yield the same world location after a drawable resize.
    TEST_CASE("Planar view and Fit compose without changing world positions on resize") {
        const auto view = Salix::make_initial_planar_view(glm::dvec2(0,0),640,480,100);
        REQUIRE(view.has_value());
        const glm::dvec2 world(1.6,3.6);
        const auto logical = Salix::world_to_logical(*view,world);
        check_xy(logical,160,120);
        for (const auto& size : {glm::ivec2(1920,1080),glm::ivec2(800,1200)}) {
            const auto fit = Salix::make_fit_viewport(640,480,size.x,size.y);
            REQUIRE(fit.has_value());
            const auto input = Salix::drawable_to_logical(*fit,
                Salix::logical_to_drawable(*fit,logical));
            REQUIRE(input.has_value());
            check_xy(Salix::logical_to_world(*view,*input),world.x,world.y);
        }
        check_xy(view->center,3.2,2.4);
    }

    // QA-006 teaching: Invalid logical dimensions, zero/negative/nonfinite/subnormal density and nonfinite world origin reject initial view.
    TEST_CASE("Initial view rejects invalid dimensions density and origin") {
        const glm::dvec2 origin(0,0);
        CHECK_FALSE(Salix::make_initial_planar_view(origin,0,720,100).has_value());
        CHECK_FALSE(Salix::make_initial_planar_view(origin,1280,-1,100).has_value());
        for (double ppu : {0.0,-1.0,std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::min()}) {
            CHECK_FALSE(Salix::make_initial_planar_view(origin,1280,720,ppu).has_value());
        }
        CHECK_FALSE(Salix::make_initial_planar_view(glm::dvec2(
            std::numeric_limits<double>::infinity(),0),1280,720,100).has_value());
    }
}
