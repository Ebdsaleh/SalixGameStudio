// QA-006 suite contract: Four independent RGBA float values, default opaque white. Integer factory divides by 255; HSV wraps degrees and handles zero saturation. Lerp clamps its fraction including alpha; raw channel arithmetic does not clamp or perform color-space conversion. ImVec4 and Cereal are value transport. YAML stream extractor defaults missing fields to zero. No GPU/pixel validation.
// =================================================================================
// Filename:    src/Tests/SalixEngine/math/Color.test.cpp
// Description: Contains unit tests for the Color functions.
// ================================================================================= 

#include <doctest.h>
#include <Salix/math/Color.h>
#include <cereal/archives/json.hpp>
#include <sstream>
#include <yaml-cpp/yaml.h>

// Helper function to compare two colors with a tolerance
void check_color_approx(const Salix::Color& result, const Salix::Color& expected) {
    CHECK(result.r == doctest::Approx(expected.r));
    CHECK(result.g == doctest::Approx(expected.g));
    CHECK(result.b == doctest::Approx(expected.b));
    CHECK(result.a == doctest::Approx(expected.a));
}

TEST_SUITE("Salix::math::Color") {
    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c1.r == 0.1f.
    TEST_CASE("constructors and predefined colors") {
        // ARRANGE
        Salix::Color c1(0.1f, 0.2f, 0.3f, 0.4f);
        Salix::Color c2 = Salix::Color::from_rgba_int(255, 0, 0);
        Salix::Color c3 = Salix::Color();
        Salix::Color c4 = {0.0f, 0.0f, 0.0f, 1.0f};
        // ASSERT
        CHECK(c1.r == 0.1f);
        CHECK(c1.g == 0.2f);
        CHECK(c1.b == 0.3f);
        CHECK(c1.a == 0.4f);

        CHECK(Salix::White == Salix::Color(1.0f, 1.0f, 1.0f, 1.0f));
        check_color_approx(c2, Salix::Red);
        CHECK(c3 == Salix::White);
        CHECK(c4 == Salix::Black);
        CHECK(Salix::Blue != Salix::Green);
        CHECK(Salix::Magenta != Salix::Cyan);
        CHECK(Salix::Red != Salix::Yellow);

    }
    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (check_color_approx): c1 + c2, Salix::Color(0.6f, 0.7f, 0.8f, 0.9f).
    TEST_CASE("operators behave correctly") {
        // ARRANGE
        Salix::Color c1(0.1f, 0.2f, 0.3f, 0.4f);
        Salix::Color c2(0.5f, 0.5f, 0.5f, 0.5f);

        // ACT & ASSERT
        check_color_approx(c1 + c2, Salix::Color(0.6f, 0.7f, 0.8f, 0.9f));
        check_color_approx(c2 - c1, Salix::Color(0.4f, 0.3f, 0.2f, 0.1f));
        check_color_approx(c1 * 2.0f, Salix::Color(0.2f, 0.4f, 0.6f, 0.8f));
        check_color_approx(2.0f * c1, Salix::Color(0.2f, 0.4f, 0.6f, 0.8f));
    }
    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (check_color_approx): grey, Salix::Color(0.5f, 0.5f, 0.5f, 1.0f).
    TEST_CASE("lerp interpolates between two colors") {
        // ARRANGE
        Salix::Color black(0.0f, 0.0f, 0.0f, 1.0f);
        Salix::Color white(1.0f, 1.0f, 1.0f, 1.0f);

        // ACT
        Salix::Color grey = Salix::Color::lerp(black, white, 0.5f);
        Salix::Color black_again = Salix::Color::lerp(black, white, 0.0f);
        Salix::Color white_again = Salix::Color::lerp(black, white, 1.0f);

        // ASSERT
        check_color_approx(grey, Salix::Color(0.5f, 0.5f, 0.5f, 1.0f));
        check_color_approx(black_again, black);
        check_color_approx(white_again, white);
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): grey_from_hsv, {0.5f, 0.5f, 0.5f}.
    TEST_CASE("from_hsv converts all cases correctly") {
        // This test is expanded to cover all branches inside the from_hsv function
        // ARRANGE
        Salix::Color grey_from_hsv = Salix::Color::from_hsv(100.0f, 0.0f, 0.5f); // Case: s <= 0.0f
        Salix::Color red_from_hsv = Salix::Color::from_hsv(0.0f, 1.0f, 1.0f);    // Case: 0
        Salix::Color yellow_from_hsv = Salix::Color::from_hsv(60.0f, 1.0f, 1.0f); // Case: 1
        Salix::Color green_from_hsv = Salix::Color::from_hsv(120.0f, 1.0f, 1.0f);// Case: 2
        Salix::Color cyan_from_hsv = Salix::Color::from_hsv(180.0f, 1.0f, 1.0f); // Case: 3
        Salix::Color blue_from_hsv = Salix::Color::from_hsv(240.0f, 1.0f, 1.0f); // Case: 4
        Salix::Color magenta_from_hsv = Salix::Color::from_hsv(300.0f, 1.0f, 1.0f); // Case: default

        // ASSERT
        check_color_approx(grey_from_hsv, {0.5f, 0.5f, 0.5f});
        check_color_approx(red_from_hsv, Salix::Red);
        check_color_approx(yellow_from_hsv, Salix::Yellow);
        check_color_approx(green_from_hsv, Salix::Green);
        check_color_approx(cyan_from_hsv, Salix::Cyan);
        check_color_approx(blue_from_hsv, Salix::Blue);
        check_color_approx(magenta_from_hsv, Salix::Magenta);
    }
    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): result.x == doctest::Approx(0.1f).
    TEST_CASE("can convert to ImVec4") {
        // This tests the to_imvec4() method in Color.cpp
        // ARRANGE
        Salix::Color c1(0.1f, 0.2f, 0.3f, 0.4f);

        // ACT
        ImVec4 result = c1.to_imvec4();

        // ASSERT
        CHECK(result.x == doctest::Approx(0.1f));
        CHECK(result.y == doctest::Approx(0.2f));
        CHECK(result.z == doctest::Approx(0.3f));
        CHECK(result.w == doctest::Approx(0.4f));
    }
    // QA-006 teaching: Stream output labels r/g/b/a in fixed order; diagnostic text is not serialization.
    // Observable (CHECK): ss.str() == "{ r: 0.1, g: 0.2, b: 0.3, a: 0.4 }".
    TEST_CASE("can handle '<<' ostream correctly") {
        // ARRANGE
        Salix::Color c1 = {0.1f, 0.2f, 0.3f ,0.4f};
        std::stringstream ss;
        
        // ACT
        ss << c1;
        
        // ASSERT
        CHECK( ss.str() == "{ r: 0.1, g: 0.2, b: 0.3, a: 0.4 }");
    }
    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): c_loaded.r == c_original.r.
    TEST_CASE("can be serialized and deserialized correctly") {
        // ARRANGE
        Salix::Color c_original = {10.0f, 20.0f, 30.0f, 1.0f};
        std::stringstream ss;
        // ACT: serialization
        {
            cereal::JSONOutputArchive output_archive(ss);
            output_archive(c_original);
        }

        
        // ACT: deserialization
        Salix::Color c_loaded;
        {
            cereal::JSONInputArchive input_archive(ss);
            input_archive(c_loaded);
        }
        // ASSERT: loaded_rect will be equal to the original_rect.
        CHECK(c_loaded.r == c_original.r);
        CHECK(c_loaded.g == c_original.g);
        CHECK(c_loaded.b == c_original.b);
        CHECK(c_loaded.a == c_original.a);
    }
    
    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (check_color_approx): loaded_color, original_color.
    TEST_CASE("can be serialized and deserialized with YAML") {
        // This tests the YAML operator<< and operator>> in Color.cpp
        // ARRANGE
        Salix::Color original_color(0.1f, 0.2f, 0.3f, 0.4f);
        
        // ACT (Serialization)
        YAML::Emitter out;
        out << original_color;
        
        // ACT (Deserialization)
        YAML::Node node = YAML::Load(out.c_str());
        Salix::Color loaded_color;
        node >> loaded_color;

        // ASSERT
        check_color_approx(loaded_color, original_color);
    }
}

// Additional cases preserved from the separate regression suite.
// Color channel conversion, hue sectors, alpha and YAML regression coverage.
#include <doctest.h>
#include <Salix/math/Color.h>
#include <yaml-cpp/yaml.h>

TEST_SUITE("Salix::math::ColorRegression") {
    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): color.r == 1.f.
    TEST_CASE("color integer RGBA normalization preserves channel endpoints") {
        const Salix::Color color = Salix::Color::from_rgba_int(255, 0, 128, 255);
        CHECK(color.r == 1.f);
        CHECK(color.g == 0.f);
        CHECK(color.b == doctest::Approx(128.f / 255.f));
        CHECK(color.a == 1.f);
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): opaque.a == 1.f.
    TEST_CASE("color integer RGBA default alpha is opaque and partial alpha scales") {
        const auto opaque = Salix::Color::from_rgba_int(10, 20, 30);
        const auto translucent = Salix::Color::from_rgba_int(10, 20, 30, 64);
        CHECK(opaque.a == 1.f);
        CHECK(translucent.a == doctest::Approx(64.f / 255.f));
        CHECK(translucent.r == opaque.r);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): gray1 == gray2.
    TEST_CASE("color zero saturation creates grayscale independent of hue") {
        const auto gray1 = Salix::Color::from_hsv(10.f, 0.f, 0.35f, 0.4f);
        const auto gray2 = Salix::Color::from_hsv(271.f, 0.f, 0.35f, 0.4f);
        CHECK(gray1 == gray2);
        CHECK(gray1.r == doctest::Approx(0.35f));
        CHECK(gray1.g == doctest::Approx(0.35f));
        CHECK(gray1.b == doctest::Approx(0.35f));
        CHECK(gray1.a == doctest::Approx(0.4f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(0.f, 1.f, 1.f) == Salix::Red.
    TEST_CASE("color HSV primary red green and blue retain channel order") {
        CHECK(Salix::Color::from_hsv(0.f, 1.f, 1.f) == Salix::Red);
        CHECK(Salix::Color::from_hsv(120.f, 1.f, 1.f) == Salix::Green);
        CHECK(Salix::Color::from_hsv(240.f, 1.f, 1.f) == Salix::Blue);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(60.f, 1.f, 1.f) == Salix::Yellow.
    TEST_CASE("color HSV secondary colors cover all hue sectors") {
        CHECK(Salix::Color::from_hsv(60.f, 1.f, 1.f) == Salix::Yellow);
        CHECK(Salix::Color::from_hsv(180.f, 1.f, 1.f) == Salix::Cyan);
        CHECK(Salix::Color::from_hsv(300.f, 1.f, 1.f) == Salix::Magenta);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): wrapped.r == doctest::Approx(1.f).
    TEST_CASE("color negative hue wraps correctly while preserving alpha") {
        const auto wrapped = Salix::Color::from_hsv(-60.f, 1.f, 1.f, 0.25f);
        CHECK(wrapped.r == doctest::Approx(1.f));
        CHECK(wrapped.g == doctest::Approx(0.f));
        CHECK(wrapped.b == doctest::Approx(1.f));
        CHECK(wrapped.a == doctest::Approx(0.25f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): wrapped.r == doctest::Approx(reference.r).
    TEST_CASE("color multi revolution positive hue matches equivalent hue") {
        const auto reference = Salix::Color::from_hsv(30.f, 0.5f, 0.8f);
        const auto wrapped = Salix::Color::from_hsv(750.f, 0.5f, 0.8f);
        CHECK(wrapped.r == doctest::Approx(reference.r));
        CHECK(wrapped.g == doctest::Approx(reference.g));
        CHECK(wrapped.b == doctest::Approx(reference.b));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(a, b, -1.f) == a.
    TEST_CASE("color color interpolation clamps outside both endpoints") {
        const Salix::Color a{0.1f, 0.2f, 0.3f, 0.4f};
        const Salix::Color b{0.5f, 0.6f, 0.7f, 0.8f};
        CHECK(Salix::Color::lerp(a, b, -1.f) == a);
        CHECK(Salix::Color::lerp(a, b, 2.f) == b);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): halfway.r == doctest::Approx(0.5f).
    TEST_CASE("color color interpolation treats opacity as its own fourth channel") {
        const Salix::Color a{1.f, 0.f, 0.f, 0.f};
        const Salix::Color b{0.f, 0.f, 1.f, 1.f};
        const auto halfway = Salix::Color::lerp(a, b, 0.5f);
        CHECK(halfway.r == doctest::Approx(0.5f));
        CHECK(halfway.g == 0.f);
        CHECK(halfway.b == doctest::Approx(0.5f));
        CHECK(halfway.a == doctest::Approx(0.5f));
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): restored.r == doctest::Approx(original.r).
    TEST_CASE("color YAML color representation restores every channel and defaults omissions") {
        const Salix::Color original{0.2f, 0.4f, 0.6f, 0.8f};
        YAML::Emitter out;
        out << original;
        Salix::Color restored;
        YAML::Node node = YAML::Load(out.c_str());
        node >> restored;
        CHECK(restored.r == doctest::Approx(original.r));
        CHECK(restored.g == doctest::Approx(original.g));
        CHECK(restored.b == doctest::Approx(original.b));
        CHECK(restored.a == doctest::Approx(original.a));
        YAML::Node partial = YAML::Load("{r: 1, b: 0.25}");
        partial >> restored;
        CHECK(restored.g == 0.f);
        CHECK(restored.a == 0.f);
    }
}

// Color arithmetic and archive contracts, independent of the graphics backend.
#include <cereal/archives/binary.hpp>
#include <initializer_list>
TEST_SUITE("Salix::math::ColorAdditional") {
    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): result.r == doctest::Approx(1.25f).
    TEST_CASE("color arithmetic addition combines RGBA channels without implicit clamping") {
        const Salix::Color a(0.5f, 0.25f, 0.f, 0.75f);
        const Salix::Color b(0.75f, 0.25f, 0.5f, 0.5f);
        const auto result = a + b;
        CHECK(result.r == doctest::Approx(1.25f));
        CHECK(result.g == doctest::Approx(0.5f));
        CHECK(result.b == doctest::Approx(0.5f));
        CHECK(result.a == doctest::Approx(1.25f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): recovered.r == doctest::Approx(a.r).
    TEST_CASE("color arithmetic subtraction restores each original channel after addition") {
        const Salix::Color a(0.2f, 0.4f, 0.6f, 0.8f);
        const Salix::Color b(0.1f, 0.3f, 0.2f, 0.1f);
        const auto recovered = (a + b) - b;
        CHECK(recovered.r == doctest::Approx(a.r));
        CHECK(recovered.g == doctest::Approx(a.g));
        CHECK(recovered.b == doctest::Approx(a.b));
        CHECK(recovered.a == doctest::Approx(a.a));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): a + b == b + a.
    TEST_CASE("color arithmetic color addition is commutative including the alpha channel") {
        const Salix::Color a(0.25f, 0.125f, 0.5f, 0.125f);
        const Salix::Color b(0.5f, 0.25f, 0.125f, 0.5f);
        CHECK(a + b == b + a);
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): c * 2.f == 2.f * c.
    TEST_CASE("color arithmetic scalar multiplication has identical left and right overloads") {
        const Salix::Color c(0.125f, 0.25f, 0.5f, 1.f);
        CHECK(c * 2.f == 2.f * c);
        CHECK(c * 2.f == Salix::Color(0.25f, 0.5f, 1.f, 2.f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): c * 0.f == Salix::Color(0.f, 0.f, 0.f, 0.f).
    TEST_CASE("color arithmetic scalar zero suppresses all channels including alpha") {
        const Salix::Color c(0.1f, 0.2f, 0.3f, 0.9f);
        CHECK(c * 0.f == Salix::Color(0.f, 0.f, 0.f, 0.f));
        CHECK(c * 1.f == c);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(c, c, t) == c.
    TEST_CASE("color arithmetic lerp preserves identical endpoints for every interpolation fraction") {
        const Salix::Color c(0.125f, 0.25f, 0.5f, 0.875f);
        for (float t : { -4.f, 0.f, 0.25f, 0.5f, 1.f, 5.f }) {
            CHECK(Salix::Color::lerp(c, c, t) == c);
        }
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): ab.r == doctest::Approx(ba.r).
    TEST_CASE("color arithmetic lerp symmetry t versus one minus t holds across RGB and alpha") {
        const Salix::Color a(0.125f, 0.25f, 0.5f, 0.f);
        const Salix::Color b(0.5f, 0.125f, 0.25f, 1.f);
        const auto ab = Salix::Color::lerp(a, b, 0.25f);
        const auto ba = Salix::Color::lerp(b, a, 0.75f);
        CHECK(ab.r == doctest::Approx(ba.r));
        CHECK(ab.g == doctest::Approx(ba.g));
        CHECK(ab.b == doctest::Approx(ba.b));
        CHECK(ab.a == doctest::Approx(ba.a));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): partial.r == 0.f.
    TEST_CASE("color arithmetic transparent and opaque endpoints interpolate opacity independently") {
        const Salix::Color transparent(0.f, 0.f, 0.f, 0.f);
        const Salix::Color opaque(0.f, 0.f, 0.f, 1.f);
        const auto partial = Salix::Color::lerp(transparent, opaque, 0.125f);
        CHECK(partial.r == 0.f);
        CHECK(partial.g == 0.f);
        CHECK(partial.b == 0.f);
        CHECK(partial.a == doctest::Approx(0.125f));
    }

    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): loaded == source.
    TEST_CASE("color arithmetic binary archive preserves all four floating point channel values") {
        Salix::Color source(0.0625f, 0.375f, 0.625f, 0.9375f);
        std::stringstream bytes;
        { cereal::BinaryOutputArchive archive(bytes); archive(source); }
        Salix::Color loaded;
        { cereal::BinaryInputArchive archive(bytes); archive(loaded); }
        CHECK(loaded == source);
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r == doctest::Approx(64.f / 255.f).
    TEST_CASE("color arithmetic integer color conversion maps quarter and three-quarter intensities") {
        const auto c = Salix::Color::from_rgba_int(64, 128, 192, 32);
        CHECK(c.r == doctest::Approx(64.f / 255.f));
        CHECK(c.g == doctest::Approx(128.f / 255.f));
        CHECK(c.b == doctest::Approx(192.f / 255.f));
        CHECK(c.a == doctest::Approx(32.f / 255.f));
        CHECK(c.to_imvec4().w == doctest::Approx(c.a));
    }
}

// HDR algebra, HSV invariants and alpha serialization contracts.
TEST_SUITE("Salix::math::ColorAdditional20261019") {
    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r == 0.f.
    TEST_CASE("color extended RGBA factory maps all four byte endpoints without cross-channel interference") {
        const auto c=Salix::Color::from_rgba_int(0,255,0,128);
        CHECK(c.r == 0.f);
        CHECK(c.g == 1.f);
        CHECK(c.b == 0.f);
        CHECK(c.a == doctest::Approx(128.f/255.f));
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r>=previous.
    TEST_CASE("color extended integer conversion is monotone across a channel's byte domain") {
        float previous=-1.f;
        for (int n : {0,1,32,64,128,200,255}) {
            const auto c=Salix::Color::from_rgba_int(n,0,0);
            CHECK(c.r>=previous);
            previous=c.r;
        }
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): a == b.
    TEST_CASE("color extended HSV black is independent of saturation and hue") {
        const auto a=Salix::Color::from_hsv(30.f,1.f,0.f,0.25f);
        const auto b=Salix::Color::from_hsv(230.f,0.f,0.f,0.25f);
        CHECK(a == b);
        CHECK(a.r == 0.f);
        CHECK(a.g == 0.f);
        CHECK(a.b == 0.f);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): x == y.
    TEST_CASE("color extended HSV grayscale preserves opacity across hue changes") {
        const auto x=Salix::Color::from_hsv(0.f,0.f,0.625f,0.75f);
        const auto y=Salix::Color::from_hsv(320.f,0.f,0.625f,0.75f);
        CHECK(x == y);
        CHECK(x.a == doctest::Approx(0.75f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): b.r == doctest::Approx(a.r).
    TEST_CASE("color extended HSV hue one complete cycle later produces identical RGB") {
        const auto a=Salix::Color::from_hsv(60.f,1.f,1.f);
        const auto b=Salix::Color::from_hsv(420.f,1.f,1.f);
        CHECK(b.r == doctest::Approx(a.r));
        CHECK(b.g == doctest::Approx(a.g));
        CHECK(b.b == doctest::Approx(a.b));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start,end,-3.f) == start.
    TEST_CASE("color extended linear interpolation keeps both endpoints when fraction is clamped") {
        const Salix::Color start(0.1f,0.2f,0.3f,0.4f), end(0.6f,0.7f,0.8f,0.9f);
        CHECK(Salix::Color::lerp(start,end,-3.f) == start);
        CHECK(Salix::Color::lerp(start,end,3.f) == end);
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): result.r == doctest::Approx(0.25f).
    TEST_CASE("color extended linear RGBA interpolation separates transparency from RGB tint") {
        const Salix::Color start(0.25f,0.f,0.f,0.f), end(0.25f,0.f,0.f,1.f);
        const auto result=Salix::Color::lerp(start,end,0.25f);
        CHECK(result.r == doctest::Approx(0.25f));
        CHECK(result.g == 0.f);
        CHECK(result.a == doctest::Approx(0.25f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): c == a.
    TEST_CASE("color extended adding and subtracting colors retain unbounded HDR and alpha") {
        const Salix::Color a(2.f,0.5f,1.5f,1.25f), b(1.f,0.25f,0.5f,0.75f);
        const auto c=(a+b)-b;
        CHECK(c == a);
        CHECK((a+b).a == doctest::Approx(2.f));
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): value.r == doctest::Approx(0.125f).
    TEST_CASE("color extended YAML decoding replaces a previously initialized alpha value") {
        Salix::Color value(1.f,1.f,1.f,1.f);
        const YAML::Node yaml=YAML::Load("{r: 0.125, g: 0.25, b: 0.5, a: 0.75}");
        yaml >> value;
        CHECK(value.r == doctest::Approx(0.125f));
        CHECK(value.g == doctest::Approx(0.25f));
        CHECK(value.a == doctest::Approx(0.75f));
    }

    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): restored == source.
    TEST_CASE("color extended Cereal JSON roundtrip preserves non-byte-aligned opacity and tint") {
        Salix::Color source(0.125f,0.375f,0.625f,0.875f);
        std::stringstream data;
        { cereal::JSONOutputArchive out(data); out(source); }
        Salix::Color restored;
        { cereal::JSONInputArchive in(data); in(restored); }
        CHECK(restored == source);
    }
}

// Boundary behavior pinned against the implementation and public API.
TEST_SUITE("Salix::Batch747::ColorBatch747") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): c,Salix::Color(1.f,0.5f,0.f).
    TEST_CASE("color HSV orange at thirty degrees splits red and green halfway") {
        const auto c=Salix::Color::from_hsv(30.f,1.f,1.f);check_color_approx(c,Salix::Color(1.f,0.5f,0.f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): c,Salix::Color(0.5f,1.f,0.f).
    TEST_CASE("color HSV chartreuse at ninety degrees splits green and red halfway") {
        const auto c=Salix::Color::from_hsv(90.f,1.f,1.f);check_color_approx(c,Salix::Color(0.5f,1.f,0.f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): c,Salix::Color(0.f,1.f,0.5f).
    TEST_CASE("color HSV spring green at one hundred fifty degrees adds half blue") {
        const auto c=Salix::Color::from_hsv(150.f,1.f,1.f);check_color_approx(c,Salix::Color(0.f,1.f,0.5f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): c,Salix::Color(0.f,0.5f,1.f).
    TEST_CASE("color HSV azure at two hundred ten degrees adds half green") {
        const auto c=Salix::Color::from_hsv(210.f,1.f,1.f);check_color_approx(c,Salix::Color(0.f,0.5f,1.f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): c,Salix::Color(0.5f,0.f,1.f).
    TEST_CASE("color HSV violet at two hundred seventy degrees adds half red") {
        const auto c=Salix::Color::from_hsv(270.f,1.f,1.f);check_color_approx(c,Salix::Color(0.5f,0.f,1.f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): c,Salix::Color(1.f,0.f,0.5f).
    TEST_CASE("color HSV rose at three hundred thirty degrees adds half blue") {
        const auto c=Salix::Color::from_hsv(330.f,1.f,1.f);check_color_approx(c,Salix::Color(1.f,0.f,0.5f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): a,b.
    TEST_CASE("color negative HSV hue wraps to the corresponding positive hue") {
        const auto a=Salix::Color::from_hsv(-30.f,1.f,1.f,0.3f);const auto b=Salix::Color::from_hsv(330.f,1.f,1.f,0.3f);check_color_approx(a,b);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): a,b.
    TEST_CASE("color zero and negative saturation produce grayscale with user alpha") {
        const auto a=Salix::Color::from_hsv(123.f,-0.1f,0.375f,0.625f);const auto b=Salix::Color::from_hsv(15.f,0.f,0.375f,0.625f);check_color_approx(a,b);check_color_approx(a,Salix::Color(0.375f,0.375f,0.375f,0.625f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color_approx): c,Salix::Color(2.f,0.f,0.f,0.125f).
    TEST_CASE("color HSV supports overbright value without silently clipping HDR") {
        const auto c=Salix::Color::from_hsv(0.f,1.f,2.f,0.125f);check_color_approx(c,Salix::Color(2.f,0.f,0.f,0.125f));
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (check_color_approx): c,Salix::Color(0.25f,0.5f,0.75f,0.f).
    TEST_CASE("color YAML missing alpha explicitly clears preexisting opacity instead of keeping white default") {
        Salix::Color c(1.f,1.f,1.f,1.f);const YAML::Node n=YAML::Load("{r: 0.25, g: 0.5, b: 0.75}");n >> c;check_color_approx(c,Salix::Color(0.25f,0.5f,0.75f,0.f));
    }
}

namespace {
void check_color1747(const Salix::Color& value, float r, float g, float b, float a = 1.0f) {
    CHECK(value.r == doctest::Approx(r));
    CHECK(value.g == doctest::Approx(g));
    CHECK(value.b == doctest::Approx(b));
    CHECK(value.a == doctest::Approx(a));
}
}

TEST_SUITE("Salix::math::ColorClosure1747") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color1747): Salix::Color::from_hsv(30.0f, 1.0f, 1.0f), 1.0f, 0.5f, 0.0f.
    TEST_CASE("batch1747 color HSV sector zero interpolates red toward yellow") {
        check_color1747(Salix::Color::from_hsv(30.0f, 1.0f, 1.0f), 1.0f, 0.5f, 0.0f);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color1747): Salix::Color::from_hsv(90.0f, 1.0f, 1.0f), 0.5f, 1.0f, 0.0f.
    TEST_CASE("batch1747 color HSV sector one interpolates yellow toward green") {
        check_color1747(Salix::Color::from_hsv(90.0f, 1.0f, 1.0f), 0.5f, 1.0f, 0.0f);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color1747): Salix::Color::from_hsv(150.0f, 1.0f, 1.0f), 0.0f, 1.0f, 0.5f.
    TEST_CASE("batch1747 color HSV sector two interpolates green toward cyan") {
        check_color1747(Salix::Color::from_hsv(150.0f, 1.0f, 1.0f), 0.0f, 1.0f, 0.5f);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color1747): Salix::Color::from_hsv(210.0f, 1.0f, 1.0f), 0.0f, 0.5f, 1.0f.
    TEST_CASE("batch1747 color HSV sector three interpolates cyan toward blue") {
        check_color1747(Salix::Color::from_hsv(210.0f, 1.0f, 1.0f), 0.0f, 0.5f, 1.0f);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color1747): Salix::Color::from_hsv(270.0f, 1.0f, 1.0f), 0.5f, 0.0f, 1.0f.
    TEST_CASE("batch1747 color HSV sector four interpolates blue toward magenta") {
        check_color1747(Salix::Color::from_hsv(270.0f, 1.0f, 1.0f), 0.5f, 0.0f, 1.0f);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color1747): Salix::Color::from_hsv(330.0f, 1.0f, 1.0f), 1.0f, 0.0f, 0.5f.
    TEST_CASE("batch1747 color HSV sector five interpolates magenta toward red") {
        check_color1747(Salix::Color::from_hsv(330.0f, 1.0f, 1.0f), 1.0f, 0.0f, 0.5f);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): negative == wrapped.
    TEST_CASE("batch1747 color HSV negative hue wraps into equivalent positive sector") {
        const auto negative = Salix::Color::from_hsv(-30.0f, 1.0f, 1.0f, 0.25f);
        const auto wrapped = Salix::Color::from_hsv(330.0f, 1.0f, 1.0f, 0.25f);
        CHECK(negative == wrapped);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): long_hue.r == doctest::Approx(base_hue.r).
    TEST_CASE("batch1747 color HSV multiple full turns reduce to equivalent hue") {
        const auto long_hue = Salix::Color::from_hsv(750.0f, 1.0f, 1.0f);
        const auto base_hue = Salix::Color::from_hsv(30.0f, 1.0f, 1.0f);
        CHECK(long_hue.r == doctest::Approx(base_hue.r));
        CHECK(long_hue.g == doctest::Approx(base_hue.g));
        CHECK(long_hue.b == doctest::Approx(base_hue.b));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (check_color1747): Salix::Color::from_hsv(123.0f, 0.0f, 0.375f, 0.625f), 0.375f, 0.375f, 0.375f, 0.625f.
    TEST_CASE("batch1747 color HSV nonpositive saturation returns grayscale and preserves alpha") {
        check_color1747(Salix::Color::from_hsv(123.0f, 0.0f, 0.375f, 0.625f),
                        0.375f, 0.375f, 0.375f, 0.625f);
        check_color1747(Salix::Color::from_hsv(123.0f, -1.0f, 0.375f, 0.625f),
                        0.375f, 0.375f, 0.375f, 0.625f);
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (check_color1747): color, 2.0f, -1.0f, 0.0f, 1.0f.
    TEST_CASE("batch1747 color integer factory intentionally does not clamp out of byte range inputs") {
        const auto color = Salix::Color::from_rgba_int(510, -255, 0, 255);
        check_color1747(color, 2.0f, -1.0f, 0.0f, 1.0f);
    }
}

TEST_SUITE("Salix::math::ColorBatch2147") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.4f).
    TEST_CASE("batch2147 zero saturation HSV returns grayscale while preserving alpha") {
        const auto c = Salix::Color::from_hsv(123.0f, 0.0f, 0.4f, 0.25f);
        CHECK(c.r == doctest::Approx(0.4f)); CHECK(c.g == doctest::Approx(0.4f)); CHECK(c.b == doctest::Approx(0.4f)); CHECK(c.a == doctest::Approx(0.25f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(1.0f).
    TEST_CASE("batch2147 negative HSV hue wraps into magenta sector") {
        const auto c = Salix::Color::from_hsv(-60.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(1.0f)); CHECK(c.g == doctest::Approx(0.0f)); CHECK(c.b == doctest::Approx(1.0f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(1.0f).
    TEST_CASE("batch2147 full-turn HSV hue wraps back to red") {
        const auto c = Salix::Color::from_hsv(360.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(1.0f)); CHECK(c.g == doctest::Approx(0.0f)); CHECK(c.b == doctest::Approx(0.0f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(1.0f).
    TEST_CASE("batch2147 sixty degree HSV hue produces yellow") {
        const auto c = Salix::Color::from_hsv(60.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(1.0f)); CHECK(c.g == doctest::Approx(1.0f)); CHECK(c.b == doctest::Approx(0.0f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.0f).
    TEST_CASE("batch2147 one hundred twenty degree HSV hue produces green") {
        const auto c = Salix::Color::from_hsv(120.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(0.0f)); CHECK(c.g == doctest::Approx(1.0f)); CHECK(c.b == doctest::Approx(0.0f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.0f).
    TEST_CASE("batch2147 one hundred eighty degree HSV hue produces cyan") {
        const auto c = Salix::Color::from_hsv(180.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(0.0f)); CHECK(c.g == doctest::Approx(1.0f)); CHECK(c.b == doctest::Approx(1.0f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.0f).
    TEST_CASE("batch2147 two hundred forty degree HSV hue produces blue") {
        const auto c = Salix::Color::from_hsv(240.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(0.0f)); CHECK(c.g == doctest::Approx(0.0f)); CHECK(c.b == doctest::Approx(1.0f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(1.0f).
    TEST_CASE("batch2147 three hundred degree HSV hue produces magenta") {
        const auto c = Salix::Color::from_hsv(300.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(1.0f)); CHECK(c.g == doctest::Approx(0.0f)); CHECK(c.b == doctest::Approx(1.0f));
    }
    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): v.x == c.r.
    TEST_CASE("batch2147 ImGui conversion preserves every channel exactly") {
        const Salix::Color c(0.125f, 0.25f, 0.5f, 0.75f);
        const auto v = c.to_imvec4();
        CHECK(v.x == c.r); CHECK(v.y == c.g); CHECK(v.z == c.b); CHECK(v.w == c.a);
    }
    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c.r == doctest::Approx(0.25f).
    TEST_CASE("batch2147 YAML input defaults omitted channels to zero without disturbing supplied channels") {
        const YAML::Node node = YAML::Load("{r: 0.25, b: 0.75}");
        Salix::Color c(1.0f, 1.0f, 1.0f, 1.0f);
        node >> c;
        CHECK(c.r == doctest::Approx(0.25f)); CHECK(c.g == 0.0f); CHECK(c.b == doctest::Approx(0.75f)); CHECK(c.a == 0.0f);
    }
}

TEST_SUITE("Salix::math::ColorBatch2747") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r==doctest::Approx(0.8f).
    TEST_CASE("batch2747 HSV half saturation red retains value channel and reduced secondary channels") {
        const auto c=Salix::Color::from_hsv(0.f,0.5f,0.8f,0.75f);
        CHECK(c.r==doctest::Approx(0.8f)); CHECK(c.g==doctest::Approx(0.4f)); CHECK(c.b==doctest::Approx(0.4f)); CHECK(c.a==doctest::Approx(0.75f));
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): a==b.
    TEST_CASE("batch2747 HSV hue above one turn wraps to equivalent base hue") {
        const auto a=Salix::Color::from_hsv(420.f,1.f,1.f);
        const auto b=Salix::Color::from_hsv(60.f,1.f,1.f);
        CHECK(a==b);
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): a==b.
    TEST_CASE("batch2747 HSV two negative turns wrap to equivalent positive hue") {
        const auto a=Salix::Color::from_hsv(-420.f,1.f,1.f);
        const auto b=Salix::Color::from_hsv(300.f,1.f,1.f);
        CHECK(a==b);
    }
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r==doctest::Approx(1.5f).
    TEST_CASE("batch2747 HSV grayscale branch accepts negative saturation without clamping value") {
        const auto c=Salix::Color::from_hsv(45.f,-2.f,1.5f,0.5f);
        CHECK(c.r==doctest::Approx(1.5f)); CHECK(c.g==doctest::Approx(1.5f)); CHECK(c.b==doctest::Approx(1.5f)); CHECK(c.a==doctest::Approx(0.5f));
    }
    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): v.x==-1.f.
    TEST_CASE("batch2747 ImVec4 conversion preserves negative and above-unit diagnostic channels") {
        const Salix::Color c(-1.f,2.f,3.f,-4.f); const auto v=c.to_imvec4();
        CHECK(v.x==-1.f); CHECK(v.y==2.f); CHECK(v.z==3.f); CHECK(v.w==-4.f);
    }
    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c.r==doctest::Approx(-1.25f).
    TEST_CASE("batch2747 YAML input with all channels restores exact finite values") {
        const YAML::Node node=YAML::Load("{r: -1.25, g: 0.5, b: 2.75, a: 0.125}");
        Salix::Color c; node>>c;
        CHECK(c.r==doctest::Approx(-1.25f)); CHECK(c.g==doctest::Approx(0.5f)); CHECK(c.b==doctest::Approx(2.75f)); CHECK(c.a==doctest::Approx(0.125f));
    }
    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c==Salix::Color(0.f,0.f,0.f,0.f).
    TEST_CASE("batch2747 YAML input with empty mapping zeros every channel") {
        const YAML::Node node=YAML::Load("{}"); Salix::Color c(9.f,8.f,7.f,6.f); node>>c;
        CHECK(c==Salix::Color(0.f,0.f,0.f,0.f));
    }
    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): text.find("r")!=std::string::npos.
    TEST_CASE("batch2747 YAML emitter contains each named channel") {
        YAML::Emitter out; out<<Salix::Color(0.1f,0.2f,0.3f,0.4f); const std::string text(out.c_str());
        CHECK(text.find("r")!=std::string::npos); CHECK(text.find("g")!=std::string::npos); CHECK(text.find("b")!=std::string::npos); CHECK(text.find("a")!=std::string::npos);
    }
    // QA-006 teaching: Exact equality includes alpha as well as RGB; no implicit tolerance.
    // Observable (CHECK_FALSE): a==b.
    TEST_CASE("batch2747 color equality distinguishes alpha-only changes") {
        const Salix::Color a(1.f,2.f,3.f,4.f),b(1.f,2.f,3.f,5.f);
        CHECK(a!=b); CHECK_FALSE(a==b);
    }
    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r==0.f.
    TEST_CASE("batch2747 integer factory preserves default opaque alpha") {
        const auto c=Salix::Color::from_rgba_int(0,128,255);
        CHECK(c.r==0.f); CHECK(c.g==doctest::Approx(128.f/255.f)); CHECK(c.b==1.f); CHECK(c.a==1.f);
    }
}

TEST_SUITE("Salix::math::ColorBatch3147") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(1.0f).
    TEST_CASE("batch3147 HSV thirty degrees reaches midpoint between red and yellow") {
        const auto c = Salix::Color::from_hsv(30.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(1.0f)); CHECK(c.g == doctest::Approx(0.5f)); CHECK(c.b == doctest::Approx(0.0f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.5f).
    TEST_CASE("batch3147 HSV ninety degrees reaches midpoint between yellow and green") {
        const auto c = Salix::Color::from_hsv(90.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(0.5f)); CHECK(c.g == doctest::Approx(1.0f)); CHECK(c.b == doctest::Approx(0.0f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.0f).
    TEST_CASE("batch3147 HSV one hundred fifty degrees reaches midpoint between green and cyan") {
        const auto c = Salix::Color::from_hsv(150.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(0.0f)); CHECK(c.g == doctest::Approx(1.0f)); CHECK(c.b == doctest::Approx(0.5f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.0f).
    TEST_CASE("batch3147 HSV two hundred ten degrees reaches midpoint between cyan and blue") {
        const auto c = Salix::Color::from_hsv(210.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(0.0f)); CHECK(c.g == doctest::Approx(0.5f)); CHECK(c.b == doctest::Approx(1.0f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.5f).
    TEST_CASE("batch3147 HSV two hundred seventy degrees reaches midpoint between blue and magenta") {
        const auto c = Salix::Color::from_hsv(270.0f, 1.0f, 1.0f);
        CHECK(c.r == doctest::Approx(0.5f)); CHECK(c.g == doctest::Approx(0.0f)); CHECK(c.b == doctest::Approx(1.0f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.a == doctest::Approx(0.125f).
    TEST_CASE("batch3147 HSV sector calculation preserves caller alpha independently") {
        const auto c = Salix::Color::from_hsv(330.0f, 0.75f, 0.5f, 0.125f);
        CHECK(c.a == doctest::Approx(0.125f));
    }

    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): v.x == c.r.
    TEST_CASE("batch3147 ImVec4 conversion transports diagnostic out of range channels unchanged") {
        const Salix::Color c(-2.0f, 0.25f, 3.5f, -0.75f);
        const auto v = c.to_imvec4();
        CHECK(v.x == c.r); CHECK(v.y == c.g); CHECK(v.z == c.b); CHECK(v.w == c.a);
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c.r == 0.0f.
    TEST_CASE("batch3147 YAML partial decode zeros every omitted channel") {
        Salix::Color c(9.0f, 8.0f, 7.0f, 6.0f);
        const YAML::Node node = YAML::Load("{g: 0.375}");
        node >> c;
        CHECK(c.r == 0.0f); CHECK(c.g == doctest::Approx(0.375f)); CHECK(c.b == 0.0f); CHECK(c.a == 0.0f);
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): restored.r == doctest::Approx(original.r).
    TEST_CASE("batch3147 YAML emitter output decodes back to equivalent finite channels") {
        const Salix::Color original(0.125f, -0.25f, 1.5f, 0.875f);
        YAML::Emitter out; out << original;
        const YAML::Node node = YAML::Load(out.c_str());
        Salix::Color restored; node >> restored;
        CHECK(restored.r == doctest::Approx(original.r)); CHECK(restored.g == doctest::Approx(original.g));
        CHECK(restored.b == doctest::Approx(original.b)); CHECK(restored.a == doctest::Approx(original.a));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(-0.5f).
    TEST_CASE("batch3147 nonpositive saturation grayscale branch preserves value and alpha exactly") {
        const auto c = Salix::Color::from_hsv(271.0f, -0.001f, -0.5f, 0.625f);
        CHECK(c.r == doctest::Approx(-0.5f)); CHECK(c.g == doctest::Approx(-0.5f));
        CHECK(c.b == doctest::Approx(-0.5f)); CHECK(c.a == doctest::Approx(0.625f));
    }
}
TEST_SUITE("Salix::math::ColorBatch3547") {
    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, -10.0f) == start.
    TEST_CASE("batch3547 color lerp clamps negative interpolation to exact start") {
        const Salix::Color start(-1.0f, 0.25f, 2.0f, 0.5f);
        const Salix::Color end(3.0f, 4.0f, 5.0f, 1.0f);
        CHECK(Salix::Color::lerp(start, end, -10.0f) == start);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, 10.0f) == end.
    TEST_CASE("batch3547 color lerp clamps oversized interpolation to exact end") {
        const Salix::Color start(-1.0f, 0.25f, 2.0f, 0.5f);
        const Salix::Color end(3.0f, 4.0f, 5.0f, 1.0f);
        CHECK(Salix::Color::lerp(start, end, 10.0f) == end);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): mid.r == doctest::Approx(1.0f).
    TEST_CASE("batch3547 color midpoint interpolation includes alpha channel") {
        const Salix::Color start(0.0f, 2.0f, -2.0f, 0.25f);
        const Salix::Color end(2.0f, 4.0f, 2.0f, 0.75f);
        const auto mid = Salix::Color::lerp(start, end, 0.5f);
        CHECK(mid.r == doctest::Approx(1.0f));
        CHECK(mid.g == doctest::Approx(3.0f));
        CHECK(mid.b == doctest::Approx(0.0f));
        CHECK(mid.a == doctest::Approx(0.5f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): a + b == Salix::Color(0.5f, 3.5f, 1.0f, 4.25f).
    TEST_CASE("batch3547 color addition is componentwise including alpha") {
        const Salix::Color a(1.0f, 2.0f, 3.0f, 4.0f);
        const Salix::Color b(-0.5f, 1.5f, -2.0f, 0.25f);
        CHECK(a + b == Salix::Color(0.5f, 3.5f, 1.0f, 4.25f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): a - b == Salix::Color(1.5f, 0.5f, 5.0f, 3.75f).
    TEST_CASE("batch3547 color subtraction is componentwise including alpha") {
        const Salix::Color a(1.0f, 2.0f, 3.0f, 4.0f);
        const Salix::Color b(-0.5f, 1.5f, -2.0f, 0.25f);
        CHECK(a - b == Salix::Color(1.5f, 0.5f, 5.0f, 3.75f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): c * 2.0f == 2.0f * c.
    TEST_CASE("batch3547 scalar multiplication overloads are symmetric") {
        const Salix::Color c(-1.0f, 0.5f, 2.0f, 0.25f);
        CHECK(c * 2.0f == 2.0f * c);
        CHECK(c * 2.0f == Salix::Color(-2.0f, 1.0f, 4.0f, 0.5f));
    }

    // QA-006 teaching: Construction and predefined colors expose stored RGBA values; default is opaque white, with no implicit normalization.
    // Observable (CHECK): Salix::Red == Salix::Color(1.0f, 0.0f, 0.0f, 1.0f).
    TEST_CASE("batch3547 predefined primary and secondary colors retain opaque alpha") {
        CHECK(Salix::Red == Salix::Color(1.0f, 0.0f, 0.0f, 1.0f));
        CHECK(Salix::Green == Salix::Color(0.0f, 1.0f, 0.0f, 1.0f));
        CHECK(Salix::Blue == Salix::Color(0.0f, 0.0f, 1.0f, 1.0f));
        CHECK(Salix::Cyan == Salix::Color(0.0f, 1.0f, 1.0f, 1.0f));
        CHECK(Salix::Magenta == Salix::Color(1.0f, 0.0f, 1.0f, 1.0f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): full_turn == zero.
    TEST_CASE("batch3547 HSV hue exactly one turn is equivalent to zero degrees") {
        const auto zero = Salix::Color::from_hsv(0.0f, 0.75f, 0.8f, 0.6f);
        const auto full_turn = Salix::Color::from_hsv(360.0f, 0.75f, 0.8f, 0.6f);
        CHECK(full_turn == zero);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): negative == positive.
    TEST_CASE("batch3547 HSV negative fractional hue wraps to equivalent positive hue") {
        const auto negative = Salix::Color::from_hsv(-30.0f, 1.0f, 1.0f, 0.4f);
        const auto positive = Salix::Color::from_hsv(330.0f, 1.0f, 1.0f, 0.4f);
        CHECK(negative == positive);
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r == doctest::Approx(-1.0f / 255.0f).
    TEST_CASE("batch3547 integer color factory intentionally does not clamp diagnostic channel values") {
        const auto c = Salix::Color::from_rgba_int(-1, 256, 510, -255);
        CHECK(c.r == doctest::Approx(-1.0f / 255.0f));
        CHECK(c.g == doctest::Approx(256.0f / 255.0f));
        CHECK(c.b == doctest::Approx(2.0f));
        CHECK(c.a == doctest::Approx(-1.0f));
    }
}

TEST_SUITE("Salix::math::ColorBatch3947") {
    // QA-006 teaching: Construction and predefined colors expose stored RGBA values; default is opaque white, with no implicit normalization.
    // Observable (CHECK): c == Salix::Color(1.0f, 1.0f, 1.0f, 1.0f).
    TEST_CASE("batch3947 default color remains opaque white") {
        const Salix::Color c;
        CHECK(c == Salix::Color(1.0f, 1.0f, 1.0f, 1.0f));
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r == doctest::Approx(1.0f).
    TEST_CASE("batch3947 integer factory preserves explicit transparent alpha") {
        const auto c = Salix::Color::from_rgba_int(255, 128, 0, 0);
        CHECK(c.r == doctest::Approx(1.0f));
        CHECK(c.g == doctest::Approx(128.0f / 255.0f));
        CHECK(c.b == doctest::Approx(0.0f));
        CHECK(c.a == doctest::Approx(0.0f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): wrapped.r == doctest::Approx(base.r).
    TEST_CASE("batch3947 HSV hue beyond two turns wraps to equivalent base hue") {
        const auto wrapped = Salix::Color::from_hsv(750.0f, 0.6f, 0.8f, 0.5f);
        const auto base = Salix::Color::from_hsv(30.0f, 0.6f, 0.8f, 0.5f);
        CHECK(wrapped.r == doctest::Approx(base.r));
        CHECK(wrapped.g == doctest::Approx(base.g));
        CHECK(wrapped.b == doctest::Approx(base.b));
        CHECK(wrapped.a == doctest::Approx(base.a));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.375f).
    TEST_CASE("batch3947 zero saturation ignores hue and produces grayscale") {
        const auto c = Salix::Color::from_hsv(213.0f, 0.0f, 0.375f, 0.625f);
        CHECK(c.r == doctest::Approx(0.375f));
        CHECK(c.g == doctest::Approx(0.375f));
        CHECK(c.b == doctest::Approx(0.375f));
        CHECK(c.a == doctest::Approx(0.625f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.r == doctest::Approx(0.0f).
    TEST_CASE("batch3947 zero HSV value produces black while preserving alpha") {
        const auto c = Salix::Color::from_hsv(123.0f, 0.8f, 0.0f, 0.25f);
        CHECK(c.r == doctest::Approx(0.0f));
        CHECK(c.g == doctest::Approx(0.0f));
        CHECK(c.b == doctest::Approx(0.0f));
        CHECK(c.a == doctest::Approx(0.25f));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): c.r == doctest::Approx(1.0f).
    TEST_CASE("batch3947 quarter color interpolation advances every channel independently") {
        const Salix::Color a(0.0f, 2.0f, 4.0f, 0.0f);
        const Salix::Color b(4.0f, 6.0f, 8.0f, 1.0f);
        const auto c = Salix::Color::lerp(a, b, 0.25f);
        CHECK(c.r == doctest::Approx(1.0f));
        CHECK(c.g == doctest::Approx(3.0f));
        CHECK(c.b == doctest::Approx(5.0f));
        CHECK(c.a == doctest::Approx(0.25f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): c * 0.0f == Salix::Color(0.0f, 0.0f, 0.0f, 0.0f).
    TEST_CASE("batch3947 multiplying color by zero clears all four channels") {
        const Salix::Color c(-1.0f, 2.0f, 3.0f, 0.5f);
        CHECK(c * 0.0f == Salix::Color(0.0f, 0.0f, 0.0f, 0.0f));
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c.r == 0.0f.
    TEST_CASE("batch3947 YAML alpha only decode zeros omitted color channels") {
        Salix::Color c(9.0f, 8.0f, 7.0f, 6.0f);
        const YAML::Node node = YAML::Load("{a: 0.75}");
        node >> c;
        CHECK(c.r == 0.0f);
        CHECK(c.g == 0.0f);
        CHECK(c.b == 0.0f);
        CHECK(c.a == doctest::Approx(0.75f));
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): restored.r == doctest::Approx(original.r).
    TEST_CASE("batch3947 YAML emitter roundtrip preserves out of range diagnostic channels") {
        const Salix::Color original(-0.25f, 1.25f, 2.5f, -1.0f);
        YAML::Emitter out;
        out << original;
        Salix::Color restored;
        YAML::Load(out.c_str()) >> restored;
        CHECK(restored.r == doctest::Approx(original.r));
        CHECK(restored.g == doctest::Approx(original.g));
        CHECK(restored.b == doctest::Approx(original.b));
        CHECK(restored.a == doctest::Approx(original.a));
    }

    // QA-006 teaching: Stream output labels r/g/b/a in fixed order; diagnostic text is not serialization.
    // Observable (CHECK): stream.str() == "{ r: 1, g: -2, b: 3.5, a: 0.25 }".
    TEST_CASE("batch3947 color ostream preserves channel order") {
        const Salix::Color c(1.0f, -2.0f, 3.5f, 0.25f);
        std::stringstream stream;
        stream << c;
        CHECK(stream.str() == "{ r: 1, g: -2, b: 3.5, a: 0.25 }");
    }
}

TEST_SUITE("Salix::math::ColorBatch4247") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(0.0f, 1.0f, 1.0f) == Salix::Red.
    TEST_CASE("batch4247 HSV primary hues produce canonical RGB primaries") {
        CHECK(Salix::Color::from_hsv(0.0f, 1.0f, 1.0f) == Salix::Red);
        CHECK(Salix::Color::from_hsv(120.0f, 1.0f, 1.0f) == Salix::Green);
        CHECK(Salix::Color::from_hsv(240.0f, 1.0f, 1.0f) == Salix::Blue);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(60.0f, 1.0f, 1.0f) == Salix::Yellow.
    TEST_CASE("batch4247 HSV sixty degrees produces opaque yellow") {
        CHECK(Salix::Color::from_hsv(60.0f, 1.0f, 1.0f) == Salix::Yellow);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(180.0f, 1.0f, 1.0f) == Salix::Cyan.
    TEST_CASE("batch4247 HSV one eighty degrees produces opaque cyan") {
        CHECK(Salix::Color::from_hsv(180.0f, 1.0f, 1.0f) == Salix::Cyan);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(300.0f, 1.0f, 1.0f) == Salix::Magenta.
    TEST_CASE("batch4247 HSV three hundred degrees produces opaque magenta") {
        CHECK(Salix::Color::from_hsv(300.0f, 1.0f, 1.0f) == Salix::Magenta);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): negative == positive.
    TEST_CASE("batch4247 negative hue wraps to equivalent positive hue") {
        const auto negative = Salix::Color::from_hsv(-120.0f, 0.75f, 0.5f, 0.25f);
        const auto positive = Salix::Color::from_hsv(240.0f, 0.75f, 0.5f, 0.25f);
        CHECK(negative == positive);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c == Salix::Color(0.375f, 0.375f, 0.375f, 0.625f).
    TEST_CASE("batch4247 negative saturation follows grayscale branch and preserves alpha") {
        const auto c = Salix::Color::from_hsv(42.0f, -1.0f, 0.375f, 0.625f);
        CHECK(c == Salix::Color(0.375f, 0.375f, 0.375f, 0.625f));
    }

    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): v.x == c.r.
    TEST_CASE("batch4247 ImGui conversion preserves all four channel values") {
        const Salix::Color c(-1.0f, 2.0f, 0.5f, -0.25f);
        const auto v = c.to_imvec4();
        CHECK(v.x == c.r);
        CHECK(v.y == c.g);
        CHECK(v.z == c.b);
        CHECK(v.w == c.a);
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c == Salix::Color(0.0f, 0.0f, 0.0f, 0.0f).
    TEST_CASE("batch4247 empty YAML map clears all existing channels") {
        Salix::Color c(1.0f, 2.0f, 3.0f, 4.0f);
        YAML::Load("{}") >> c;
        CHECK(c == Salix::Color(0.0f, 0.0f, 0.0f, 0.0f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): (original + delta) - delta == original.
    TEST_CASE("batch4247 color arithmetic addition and subtraction restore original value") {
        const Salix::Color original(-1.0f, 2.0f, 3.0f, 0.5f);
        const Salix::Color delta(0.25f, -0.5f, 1.0f, 0.25f);
        CHECK((original + delta) - delta == original);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(a, b, -0.5f) == a.
    TEST_CASE("batch4247 interpolation clamps both outside endpoints") {
        const Salix::Color a(-1.0f, 2.0f, 3.0f, 0.25f);
        const Salix::Color b(4.0f, 5.0f, 6.0f, 0.75f);
        CHECK(Salix::Color::lerp(a, b, -0.5f) == a);
        CHECK(Salix::Color::lerp(a, b, 1.5f) == b);
    }
}

TEST_SUITE("Salix::math::ColorBatch4647") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): wrapped == base.
    TEST_CASE("batch4647 HSV two full turns wraps to zero degree hue") {
        const auto wrapped = Salix::Color::from_hsv(720.0f, 0.75f, 0.5f, 0.25f);
        const auto base = Salix::Color::from_hsv(0.0f, 0.75f, 0.5f, 0.25f);
        CHECK(wrapped == base);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): wrapped == base.
    TEST_CASE("batch4647 HSV negative two full turns wraps to zero degree hue") {
        const auto wrapped = Salix::Color::from_hsv(-720.0f, 0.6f, 0.8f, 0.4f);
        const auto base = Salix::Color::from_hsv(0.0f, 0.6f, 0.8f, 0.4f);
        CHECK(wrapped == base);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): wrapped == base.
    TEST_CASE("batch4647 HSV four hundred twenty degrees matches sixty degree hue") {
        const auto wrapped = Salix::Color::from_hsv(420.0f, 0.5f, 0.75f, 0.9f);
        const auto base = Salix::Color::from_hsv(60.0f, 0.5f, 0.75f, 0.9f);
        CHECK(wrapped == base);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c == Salix::Color(-0.5f, -0.5f, -0.5f, -0.25f).
    TEST_CASE("batch4647 zero saturation preserves negative diagnostic value as grayscale and exact alpha") {
        const auto c = Salix::Color::from_hsv(123.0f, 0.0f, -0.5f, -0.25f);
        CHECK(c == Salix::Color(-0.5f, -0.5f, -0.5f, -0.25f));
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r == doctest::Approx(2.0f).
    TEST_CASE("batch4647 integer factory converts each signed diagnostic channel independently") {
        const auto c = Salix::Color::from_rgba_int(510, -255, 128, 64);
        CHECK(c.r == doctest::Approx(2.0f));
        CHECK(c.g == doctest::Approx(-1.0f));
        CHECK(c.b == doctest::Approx(128.0f / 255.0f));
        CHECK(c.a == doctest::Approx(64.0f / 255.0f));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): c.r == doctest::Approx(-2.0f).
    TEST_CASE("batch4647 quarter interpolation handles out of range signed channels componentwise") {
        const Salix::Color a(-4.0f, 0.0f, 8.0f, -1.0f);
        const Salix::Color b(4.0f, 8.0f, 0.0f, 3.0f);
        const auto c = Salix::Color::lerp(a, b, 0.25f);
        CHECK(c.r == doctest::Approx(-2.0f));
        CHECK(c.g == doctest::Approx(2.0f));
        CHECK(c.b == doctest::Approx(6.0f));
        CHECK(c.a == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): c * -2.0f == Salix::Color(-2.0f, 4.0f, -6.0f, 8.0f).
    TEST_CASE("batch4647 negative scalar multiplication flips signs across all four channels") {
        const Salix::Color c(1.0f, -2.0f, 3.0f, -4.0f);
        CHECK(c * -2.0f == Salix::Color(-2.0f, 4.0f, -6.0f, 8.0f));
        CHECK(-2.0f * c == c * -2.0f);
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c.r == doctest::Approx(-4.647f).
    TEST_CASE("batch4647 partial YAML decode zeros omitted green and alpha channels") {
        Salix::Color c(9.0f, 8.0f, 7.0f, 6.0f);
        YAML::Load("{r: -4.647, b: 7.464}") >> c;
        CHECK(c.r == doctest::Approx(-4.647f));
        CHECK(c.g == 0.0f);
        CHECK(c.b == doctest::Approx(7.464f));
        CHECK(c.a == 0.0f);
    }

    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): restored == original.
    TEST_CASE("batch4647 JSON archive roundtrip preserves representative finite channels") {
        const Salix::Color original(-4.647f, 7.464f, 0.125f, 1.5f);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::Color restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): restored == original.
    TEST_CASE("batch4647 binary archive roundtrip preserves representative finite channels") {
        const Salix::Color original(-0.5f, 2.0f, -3.25f, 4.75f);
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(original); }
        Salix::Color restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }
}

TEST_SUITE("Salix::math::ColorBatch5047") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(0.0f, 1.0f, 1.0f) == Salix::Red.
    TEST_CASE("batch5047 HSV primary and secondary sector boundaries map to canonical colors") {
        CHECK(Salix::Color::from_hsv(0.0f, 1.0f, 1.0f) == Salix::Red);
        CHECK(Salix::Color::from_hsv(60.0f, 1.0f, 1.0f) == Salix::Yellow);
        CHECK(Salix::Color::from_hsv(120.0f, 1.0f, 1.0f) == Salix::Green);
        CHECK(Salix::Color::from_hsv(180.0f, 1.0f, 1.0f) == Salix::Cyan);
        CHECK(Salix::Color::from_hsv(240.0f, 1.0f, 1.0f) == Salix::Blue);
        CHECK(Salix::Color::from_hsv(300.0f, 1.0f, 1.0f) == Salix::Magenta);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(-60.0f, 1.0f, 1.0f) == Salix::Magenta.
    TEST_CASE("batch5047 negative sixty degree hue wraps to three hundred degree magenta") {
        CHECK(Salix::Color::from_hsv(-60.0f, 1.0f, 1.0f) == Salix::Magenta);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c == Salix::Color(0.25f, 0.25f, 0.25f, 0.75f).
    TEST_CASE("batch5047 negative saturation follows grayscale branch and preserves alpha") {
        const auto c = Salix::Color::from_hsv(240.0f, -1.0f, 0.25f, 0.75f);
        CHECK(c == Salix::Color(0.25f, 0.25f, 0.25f, 0.75f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c.a == 1.0f.
    TEST_CASE("batch5047 HSV factory default alpha remains opaque") {
        const auto c = Salix::Color::from_hsv(180.0f, 0.5f, 0.5f);
        CHECK(c.a == 1.0f);
    }

    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): v.x == -1.0f.
    TEST_CASE("batch5047 ImGui conversion observes mutations to every channel") {
        Salix::Color c;
        c.r = -1.0f; c.g = 2.0f; c.b = -3.0f; c.a = 4.0f;
        const auto v = c.to_imvec4();
        CHECK(v.x == -1.0f);
        CHECK(v.y == 2.0f);
        CHECK(v.z == -3.0f);
        CHECK(v.w == 4.0f);
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): restored.r == doctest::Approx(original.r).
    TEST_CASE("batch5047 YAML emitter roundtrip preserves all signed finite channels") {
        const Salix::Color original(-5.047f, 7.405f, -0.25f, 1.25f);
        YAML::Emitter out;
        out << original;
        Salix::Color restored;
        YAML::Load(out.c_str()) >> restored;
        CHECK(restored.r == doctest::Approx(original.r));
        CHECK(restored.g == doctest::Approx(original.g));
        CHECK(restored.b == doctest::Approx(original.b));
        CHECK(restored.a == doctest::Approx(original.a));
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c.r == 0.0f.
    TEST_CASE("batch5047 YAML decode with alpha only clears omitted color channels") {
        Salix::Color c(1.0f, 2.0f, 3.0f, 4.0f);
        YAML::Load("{a: 0.5047}") >> c;
        CHECK(c.r == 0.0f);
        CHECK(c.g == 0.0f);
        CHECK(c.b == 0.0f);
        CHECK(c.a == doctest::Approx(0.5047f));
    }

    // QA-006 teaching: Stream output labels r/g/b/a in fixed order; diagnostic text is not serialization.
    // Observable (CHECK): stream.str() == "{ r: 1, g: 2, b: 3, a: 4 }".
    TEST_CASE("batch5047 ostream preserves color channel order and labels") {
        const Salix::Color c(1.0f, 2.0f, 3.0f, 4.0f);
        std::stringstream stream;
        stream << c;
        CHECK(stream.str() == "{ r: 1, g: 2, b: 3, a: 4 }");
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(a, b, 0.5f) == Salix::Color(0.0f, 2.0f, 4.0f, 6.0f).
    TEST_CASE("batch5047 midpoint interpolation averages every channel independently") {
        const Salix::Color a(-2.0f, 0.0f, 2.0f, 4.0f);
        const Salix::Color b(2.0f, 4.0f, 6.0f, 8.0f);
        CHECK(Salix::Color::lerp(a, b, 0.5f) == Salix::Color(0.0f, 2.0f, 4.0f, 6.0f));
    }

    // QA-006 teaching: Exact equality includes alpha as well as RGB; no implicit tolerance.
    // Observable (CHECK_FALSE): a == b.
    TEST_CASE("batch5047 inequality detects alpha only difference") {
        const Salix::Color a(1.0f, 2.0f, 3.0f, 4.0f);
        const Salix::Color b(1.0f, 2.0f, 3.0f, 5.0f);
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }
}

TEST_SUITE("Salix::math::ColorBatch5447") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(360.0f, 1.0f, 1.0f) == Salix::Red.
    TEST_CASE("batch5447 HSV full rotation wraps to red") {
        CHECK(Salix::Color::from_hsv(360.0f, 1.0f, 1.0f) == Salix::Red);
        CHECK(Salix::Color::from_hsv(720.0f, 1.0f, 1.0f) == Salix::Red);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(-300.0f, 1.0f, 1.0f) == Salix::Yellow.
    TEST_CASE("batch5447 negative hue wraps across multiple rotations") {
        CHECK(Salix::Color::from_hsv(-300.0f, 1.0f, 1.0f) == Salix::Yellow);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c == Salix::Color(0.5447f, 0.5447f, 0.5447f, 0.25f).
    TEST_CASE("batch5447 zero saturation preserves value across RGB and explicit alpha") {
        const auto c = Salix::Color::from_hsv(123.0f, 0.0f, 0.5447f, 0.25f);
        CHECK(c == Salix::Color(0.5447f, 0.5447f, 0.5447f, 0.25f));
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r == doctest::Approx(2.0f).
    TEST_CASE("batch5447 integer factory preserves out of range numeric ratios without clamping") {
        const auto c = Salix::Color::from_rgba_int(510, -255, 255, 128);
        CHECK(c.r == doctest::Approx(2.0f));
        CHECK(c.g == doctest::Approx(-1.0f));
        CHECK(c.b == doctest::Approx(1.0f));
        CHECK(c.a == doctest::Approx(128.0f / 255.0f));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, -5.447f) == start.
    TEST_CASE("batch5447 interpolation clamps below zero to start color") {
        const Salix::Color start(-1.0f, 2.0f, -3.0f, 4.0f);
        const Salix::Color end(5.0f, 6.0f, 7.0f, 8.0f);
        CHECK(Salix::Color::lerp(start, end, -5.447f) == start);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, 5.447f) == end.
    TEST_CASE("batch5447 interpolation clamps above one to end color") {
        const Salix::Color start(-1.0f, 2.0f, -3.0f, 4.0f);
        const Salix::Color end(5.0f, 6.0f, 7.0f, 8.0f);
        CHECK(Salix::Color::lerp(start, end, 5.447f) == end);
    }

    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): v.x == c.r.
    TEST_CASE("batch5447 ImGui conversion preserves exact channel order") {
        const Salix::Color c(-5.0f, 4.0f, 4.0f, 7.0f);
        const auto v = c.to_imvec4();
        CHECK(v.x == c.r);
        CHECK(v.y == c.g);
        CHECK(v.z == c.b);
        CHECK(v.w == c.a);
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): c.r == 0.0f.
    TEST_CASE("batch5447 YAML decode with green and alpha only clears omitted channels") {
        Salix::Color c(9.0f, 8.0f, 7.0f, 6.0f);
        YAML::Load("{g: -5.447, a: 7.445}") >> c;
        CHECK(c.r == 0.0f);
        CHECK(c.g == doctest::Approx(-5.447f));
        CHECK(c.b == 0.0f);
        CHECK(c.a == doctest::Approx(7.445f));
    }

    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): restored == original.
    TEST_CASE("batch5447 JSON roundtrip preserves zero and negative channels") {
        const Salix::Color original(0.0f, -5.447f, 7.445f, -0.0f);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::Color restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): (original + delta) - delta == original.
    TEST_CASE("batch5447 arithmetic addition and subtraction restore original value") {
        const Salix::Color original(-5.0f, 4.0f, 4.0f, 7.0f);
        const Salix::Color delta(1.0f, -2.0f, 3.0f, -4.0f);
        CHECK((original + delta) - delta == original);
    }
}

TEST_SUITE("Salix::math::ColorBatch5847") {
    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(0.0f, 1.0f, 1.0f) == Salix::Red.
    TEST_CASE("batch5847 HSV primary sectors remain canonical") {
        CHECK(Salix::Color::from_hsv(0.0f, 1.0f, 1.0f) == Salix::Red);
        CHECK(Salix::Color::from_hsv(120.0f, 1.0f, 1.0f) == Salix::Green);
        CHECK(Salix::Color::from_hsv(240.0f, 1.0f, 1.0f) == Salix::Blue);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(360.0f, 1.0f, 1.0f) == Salix::Red.
    TEST_CASE("batch5847 hue wraps across positive and negative full rotations") {
        CHECK(Salix::Color::from_hsv(360.0f, 1.0f, 1.0f) == Salix::Red);
        CHECK(Salix::Color::from_hsv(-360.0f, 1.0f, 1.0f) == Salix::Red);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): c == Salix::Color(0.5847f, 0.5847f, 0.5847f, 0.7485f).
    TEST_CASE("batch5847 zero saturation produces grayscale and preserves alpha") {
        const auto c = Salix::Color::from_hsv(58.0f, 0.0f, 0.5847f, 0.7485f);
        CHECK(c == Salix::Color(0.5847f, 0.5847f, 0.5847f, 0.7485f));
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): c.r == doctest::Approx(2.0f).
    TEST_CASE("batch5847 integer RGBA conversion remains unclamped") {
        const auto c = Salix::Color::from_rgba_int(510, -255, 128, 255);
        CHECK(c.r == doctest::Approx(2.0f));
        CHECK(c.g == doctest::Approx(-1.0f));
        CHECK(c.b == doctest::Approx(128.0f / 255.0f));
        CHECK(c.a == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, -0.5847f) == start.
    TEST_CASE("batch5847 interpolation clamps below zero to start") {
        const Salix::Color start(-5.0f, 8.0f, -4.0f, 7.0f);
        const Salix::Color end(7.0f, -4.0f, 8.0f, -5.0f);
        CHECK(Salix::Color::lerp(start, end, -0.5847f) == start);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, 5.847f) == end.
    TEST_CASE("batch5847 interpolation clamps above one to end") {
        const Salix::Color start(-5.0f, 8.0f, -4.0f, 7.0f);
        const Salix::Color end(7.0f, -4.0f, 8.0f, -5.0f);
        CHECK(Salix::Color::lerp(start, end, 5.847f) == end);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(a, b, 0.5f) == Salix::Color(0.0f, 2.0f, 4.0f, 6.0f).
    TEST_CASE("batch5847 midpoint interpolation averages every channel") {
        const Salix::Color a(-2.0f, 0.0f, 2.0f, 4.0f);
        const Salix::Color b(2.0f, 4.0f, 6.0f, 8.0f);
        CHECK(Salix::Color::lerp(a, b, 0.5f) == Salix::Color(0.0f, 2.0f, 4.0f, 6.0f));
    }

    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): v.x == c.r.
    TEST_CASE("batch5847 ImGui conversion preserves channel order exactly") {
        const Salix::Color c(-5.0f, 8.0f, -4.0f, 7.0f);
        const auto v = c.to_imvec4();
        CHECK(v.x == c.r);
        CHECK(v.y == c.g);
        CHECK(v.z == c.b);
        CHECK(v.w == c.a);
    }

    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): restored == original.
    TEST_CASE("batch5847 JSON archive roundtrip preserves signed finite channels") {
        const Salix::Color original(-5.847f, 7.485f, 0.125f, -0.5f);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::Color restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): (original + delta) - delta == original.
    TEST_CASE("batch5847 arithmetic addition followed by subtraction restores original") {
        const Salix::Color original(-5.0f, 8.0f, -4.0f, 7.0f);
        const Salix::Color delta(1.0f, -2.0f, 3.0f, -4.0f);
        CHECK((original + delta) - delta == original);
    }
}

TEST_SUITE("Salix::math::ColorBatch6247") {
    // QA-006 teaching: Construction and predefined colors expose stored RGBA values; default is opaque white, with no implicit normalization.
    // Observable (CHECK): color == Salix::White.
    TEST_CASE("batch6247 default constructor remains canonical white") {
        const Salix::Color color;
        CHECK(color == Salix::White);
        CHECK(color.a == 1.0f);
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): color.r == 0.0f.
    TEST_CASE("batch6247 integer factory default alpha remains fully opaque") {
        const auto color = Salix::Color::from_rgba_int(0, 128, 255);
        CHECK(color.r == 0.0f);
        CHECK(color.g == doctest::Approx(128.0f / 255.0f));
        CHECK(color.b == 1.0f);
        CHECK(color.a == 1.0f);
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): color * 2.0f == 2.0f * color.
    TEST_CASE("batch6247 scalar multiplication from either side produces identical color") {
        const Salix::Color color(-6.0f, 2.0f, -4.0f, 7.0f);
        CHECK(color * 2.0f == 2.0f * color);
        CHECK(color * 2.0f == Salix::Color(-12.0f, 4.0f, -8.0f, 14.0f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): color * 0.0f == Salix::Color(0.0f, 0.0f, 0.0f, 0.0f).
    TEST_CASE("batch6247 scalar multiplication by zero clears every channel") {
        const Salix::Color color(-6.0f, 2.0f, -4.0f, 7.0f);
        CHECK(color * 0.0f == Salix::Color(0.0f, 0.0f, 0.0f, 0.0f));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, 0.0f) == start.
    TEST_CASE("batch6247 interpolation exact endpoints preserve exact source colors") {
        const Salix::Color start(-6.0f, 2.0f, -4.0f, 7.0f);
        const Salix::Color end(8.0f, -4.0f, 6.0f, -2.0f);
        CHECK(Salix::Color::lerp(start, end, 0.0f) == start);
        CHECK(Salix::Color::lerp(start, end, 1.0f) == end);
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(start, end, 0.25f) == Salix::Color(2.0f, 1.0f, 6.0f, 6.0f).
    TEST_CASE("batch6247 quarter interpolation computes each channel independently") {
        const Salix::Color start(0.0f, 0.0f, 4.0f, 8.0f);
        const Salix::Color end(8.0f, 4.0f, 12.0f, 0.0f);
        CHECK(Salix::Color::lerp(start, end, 0.25f) ==
              Salix::Color(2.0f, 1.0f, 6.0f, 6.0f));
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): Salix::Color::from_hsv(60.0f, 1.0f, 1.0f) == Salix::Yellow.
    TEST_CASE("batch6247 HSV secondary sectors produce canonical yellow cyan and magenta") {
        CHECK(Salix::Color::from_hsv(60.0f, 1.0f, 1.0f) == Salix::Yellow);
        CHECK(Salix::Color::from_hsv(180.0f, 1.0f, 1.0f) == Salix::Cyan);
        CHECK(Salix::Color::from_hsv(300.0f, 1.0f, 1.0f) == Salix::Magenta);
    }

    // QA-006 teaching: HSV wraps hue modulo 360, selects one of six RGB sectors or achromatic value, and preserves supplied alpha.
    // Observable (CHECK): color == Salix::Color(0.6247f, 0.6247f, 0.6247f, 0.5f).
    TEST_CASE("batch6247 nonpositive saturation produces grayscale for negative saturation too") {
        const auto color = Salix::Color::from_hsv(300.0f, -1.0f, 0.6247f, 0.5f);
        CHECK(color == Salix::Color(0.6247f, 0.6247f, 0.6247f, 0.5f));
    }

    // QA-006 teaching: YAML stream operators use r/g/b/a keys; missing extractor fields become zero, not opaque-white defaults.
    // Observable (CHECK): color.r == doctest::Approx(-6.247f).
    TEST_CASE("batch6247 YAML full mapping replaces every existing channel") {
        Salix::Color color(9.0f, 8.0f, 7.0f, 6.0f);
        YAML::Load("{r: -6.247, g: 2.0, b: 4.7, a: 0.25}") >> color;
        CHECK(color.r == doctest::Approx(-6.247f));
        CHECK(color.g == doctest::Approx(2.0f));
        CHECK(color.b == doctest::Approx(4.7f));
        CHECK(color.a == doctest::Approx(0.25f));
    }

    // QA-006 teaching: Stream output labels r/g/b/a in fixed order; diagnostic text is not serialization.
    // Observable (CHECK): stream.str() == "{ r: -6.5, g: 2.25, b: -4, a: 7.75 }".
    TEST_CASE("batch6247 ostream preserves canonical label order") {
        const Salix::Color color(-6.5f, 2.25f, -4.0f, 7.75f);
        std::stringstream stream;
        stream << color;
        CHECK(stream.str() == "{ r: -6.5, g: 2.25, b: -4, a: 7.75 }");
    }
}

TEST_SUITE("Salix::math::ColorBatch6847") {
    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): a + b == b + a.
    TEST_CASE("batch6847 addition is componentwise and commutative for finite values") {
        const Salix::Color a(-6.0f, 8.0f, 4.0f, 7.0f);
        const Salix::Color b(1.0f, -2.0f, 3.0f, -4.0f);
        CHECK(a + b == b + a);
        CHECK(a + b == Salix::Color(-5.0f, 6.0f, 7.0f, 3.0f));
    }

    // QA-006 teaching: Raw arithmetic combines/scales each channel independently, including alpha, without saturation.
    // Observable (CHECK): a - b == Salix::Color(5.0f, 6.0f, 1.0f, 3.0f).
    TEST_CASE("batch6847 subtraction preserves operand order per channel") {
        const Salix::Color a(6.0f, 8.0f, 4.0f, 7.0f);
        const Salix::Color b(1.0f, 2.0f, 3.0f, 4.0f);
        CHECK(a - b == Salix::Color(5.0f, 6.0f, 1.0f, 3.0f));
        CHECK(b - a == Salix::Color(-5.0f, -6.0f, -1.0f, -3.0f));
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): color.r == doctest::Approx(1.0f).
    TEST_CASE("batch6847 integer factory preserves custom alpha ratio") {
        const auto color = Salix::Color::from_rgba_int(255, 128, 0, 64);
        CHECK(color.r == doctest::Approx(1.0f));
        CHECK(color.g == doctest::Approx(128.0f / 255.0f));
        CHECK(color.b == doctest::Approx(0.0f));
        CHECK(color.a == doctest::Approx(64.0f / 255.0f));
    }

    // QA-006 teaching: Each integer channel is divided by 255 independently, default alpha 255; this is neither clipping nor gamma correction.
    // Observable (CHECK): color.r == doctest::Approx(2.0f).
    TEST_CASE("batch6847 integer factory does not clamp channels outside byte range") {
        const auto color = Salix::Color::from_rgba_int(510, -255, 255, 510);
        CHECK(color.r == doctest::Approx(2.0f));
        CHECK(color.g == doctest::Approx(-1.0f));
        CHECK(color.b == doctest::Approx(1.0f));
        CHECK(color.a == doctest::Approx(2.0f));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): result == Salix::Color(2.0f, 3.0f, 6.0f, 0.25f).
    TEST_CASE("batch6847 quarter lerp interpolates alpha independently") {
        const Salix::Color start(0.0f, 4.0f, 8.0f, 0.0f);
        const Salix::Color end(8.0f, 0.0f, 0.0f, 1.0f);
        const auto result = Salix::Color::lerp(start, end, 0.25f);
        CHECK(result == Salix::Color(2.0f, 3.0f, 6.0f, 0.25f));
    }

    // QA-006 teaching: Clamped lerp weights endpoints per channel, including opacity, rather than performing compositing.
    // Observable (CHECK): Salix::Color::lerp(value, value, 0.37f) == value.
    TEST_CASE("batch6847 lerp identical endpoints remains identical for interior t") {
        const Salix::Color value(-6.847f, 2.0f, 4.0f, 7.0f);
        CHECK(Salix::Color::lerp(value, value, 0.37f) == value);
    }

    // QA-006 teaching: ImVec4 transfers RGBA in order without quantizing or uploading pixels.
    // Observable (CHECK): vector.x == doctest::Approx(-6.847f).
    TEST_CASE("batch6847 ImVec conversion preserves out of range signed channels") {
        const Salix::Color color(-6.847f, 2.0f, -4.0f, 7.0f);
        const auto vector = color.to_imvec4();
        CHECK(vector.x == doctest::Approx(-6.847f));
        CHECK(vector.y == doctest::Approx(2.0f));
        CHECK(vector.z == doctest::Approx(-4.0f));
        CHECK(vector.w == doctest::Approx(7.0f));
    }

    // QA-006 teaching: Exact equality includes alpha as well as RGB; no implicit tolerance.
    // Observable (CHECK_FALSE): first == second.
    TEST_CASE("batch6847 inequality detects alpha only difference") {
        const Salix::Color first(1.0f, 2.0f, 3.0f, 4.0f);
        const Salix::Color second(1.0f, 2.0f, 3.0f, 5.0f);
        CHECK(first != second);
        CHECK_FALSE(first == second);
    }

    // QA-006 teaching: Color has independent owned float fields; source mutation cannot alias the copied value.
    // Observable (CHECK): copy == Salix::Color(-6.0f, 8.0f, 4.0f, 7.0f).
    TEST_CASE("batch6847 copy storage remains independent after source channel mutation") {
        Salix::Color source(-6.0f, 8.0f, 4.0f, 7.0f);
        const Salix::Color copy = source;
        source.r = 99.0f;
        source.a = -99.0f;
        CHECK(copy == Salix::Color(-6.0f, 8.0f, 4.0f, 7.0f));
    }

    // QA-006 teaching: Cereal transports all four floats including alpha and out-of-range channels; no texture is serialized.
    // Observable (CHECK): restored == source.
    TEST_CASE("batch6847 JSON roundtrip preserves channels outside normalized range") {
        const Salix::Color source(-6.847f, 2.5f, -4.25f, 7.75f);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Color restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == source);
    }
}
