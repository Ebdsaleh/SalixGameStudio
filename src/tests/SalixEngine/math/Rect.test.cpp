// QA-006: Rect_<T> is a four-field (x,y,w,h) VALUE type with exported int/float/double specializations; Rect and RectI are identical aliases. Its arithmetic constructor static_casts each field independently; cross-Rect_<U> conversion is explicitly requested, never an implicit geometry policy.
// Converting fractional floats/doubles to int truncates toward zero, including negative fractions. The type preserves signed dimensions, negative zero and finite precision; it does NOT normalize negative extents, clip coordinates, validate overlap, or compute collision geometry.
// Equality compares all FOUR fields exactly (IEEE -0 == +0 for float values), ostream prints labelled fields in a fixed order, and Cereal JSON/Binary archives persist x/y/w/h without sorting or deduplicating sequences. Tests use in-memory archives, not image pixels or external files.
// =================================================================================
// Filename:    src/Tests/SalixEngine/math/Rect.test.cpp
// Description: Contains unit tests for the Rect functions.
// ================================================================================= 

#include <doctest.h>
#include <Salix/math/Rect.h>
#include <type_traits>
#include <cereal/archives/json.hpp>
#include <sstream>

TEST_SUITE("Salix::math::Rect") {
    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("integer rect (RectI) constructors and equality") {
        // ARRANGE
        Salix::RectI r1 {10, 20, 30, 40};
        Salix::RectI r2 {10, 20, 30, 40};
        Salix::RectI r3 {0, 0, 0, 0};

        // ASSERT
        CHECK(r1.x == 10);
        CHECK(r1.y == 20);
        CHECK(r1.w == 30);
        CHECK(r1.h == 40);

        CHECK(r1 == r2);
        CHECK(r1 != r3);

    }
    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("floating point rect (RectF) constructors and equality") {
        // ARRANGE
        Salix::RectF r1{1.5f, 2.5f, 3.5f, 4.5f};

        // ASSERT
        CHECK(r1.x == 1.5f);
        CHECK(r1.y == 2.5f);
        CHECK(r1.w == 3.5f);
        CHECK(r1.h == 4.5f);
    }
    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("generic and converting constructors") {
        SUBCASE("int from mixed number types") {
            // ARRANGE: Create an integer Rect from mixed float/int types.
            // This tests the generic constructor and expects truncation.
            Salix::Rect r_from_mixed_number_types(10, 20.7f, 30, 40.2f);

            // ASSERT: x:10, y:20.7f, w:30, h:40.2 should be x:10, y:20, w:30 , h:40
            CHECK(r_from_mixed_number_types.x == 10);
            CHECK(r_from_mixed_number_types.y == 20);
            CHECK(r_from_mixed_number_types.w == 30);
            CHECK(r_from_mixed_number_types.h == 40);
        }
        SUBCASE("int from float") {
            // ARRANGE: Create a float Rect and then convert it to an integer Rect.
            Salix::RectF rf {5.8f, 6.3f, 7.9f, 8.1f};
            Salix::Rect r_from_float_conversion(rf);

            // ASSERT: x:5.8f, y:6.3f, w:7.9f, h:8.1f should be x:5, y:6, w:7 , h:8
            CHECK(r_from_float_conversion.x == 5);
            CHECK(r_from_float_conversion.y == 6);
            CHECK(r_from_float_conversion.w == 7);
            CHECK(r_from_float_conversion.h == 8);
        }
        SUBCASE("int from double") {
            // ARRANGE: Create a double Rect and then convert it to an integer Rect.
            Salix::RectD rd {22.5, 46.1, 5.9, 17.90};
            Salix::Rect r_from_double_conversion(rd);

            // ASSERT: x:22.5, y:46.1, w:5.9, h:17.90 should be x:22, y:46, w:5 , h:17
            CHECK(r_from_double_conversion.x == 22);
            CHECK(r_from_double_conversion.y == 46);
            CHECK(r_from_double_conversion.w == 5);
            CHECK(r_from_double_conversion.h == 17);
        }
    }
    // QA-006 teaching: Four-field Cereal value archive — Cereal's four named scalar fields preserve the complete rectangle, not only its position or extents.
    TEST_CASE("can be serialized and deserialized correctly") {
        // ARRANGE
        Salix::Rect original_rect = {10, 20, 30, 40};
        std::stringstream ss;
        // ACT: serialization
        {
            cereal::JSONOutputArchive output_archive(ss);
            output_archive(original_rect);
        }

        
        // ACT: deserialization
        Salix::Rect loaded_rect;
        {
            cereal::JSONInputArchive input_archive(ss);
            input_archive(loaded_rect);
        }
        // ASSERT: loaded_rect will be equal to the original_rect.
        CHECK(loaded_rect.x == original_rect.x);
        CHECK(loaded_rect.y == original_rect.y);
        CHECK(loaded_rect.w == original_rect.w);
        CHECK(loaded_rect.h == original_rect.h);

    }
    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("can handle '<<' ostream correctly") {
        // ARRANGE
        Salix::Rect r1 = {10, 20, 30 ,40};
        std::stringstream ss;
        
        // ACT
        ss << r1;
        
        // ASSERT
        CHECK( ss.str() == "{ x: 10, y: 20, w: 30, h: 40 }");
    }
}

// Additional contract tests: signed extents, typed conversion and archive fidelity.
#include <cereal/archives/binary.hpp>
#include <string>
#include <utility>

TEST_SUITE("Salix::math::RectAdditional") {
    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("rect negative fractional coordinates truncate toward zero in integer rectangles") {
        const Salix::RectI value(-1.9, -2.1, 3.9, -4.9);
        CHECK(value.x == -1);
        CHECK(value.y == -2);
        CHECK(value.w == 3);
        CHECK(value.h == -4);
    }

    // QA-006 teaching: Unnormalized scalar field representation — Negative x/y or w/h remain signed values; Rect_ does not turn them into a canonical positive extent.
    TEST_CASE("rect negative extents remain signed instead of silently normalizing geometry") {
        const Salix::RectF value(12.f, 15.f, -3.f, -7.f);
        CHECK(value.w == -3.f);
        CHECK(value.h == -7.f);
        CHECK(value.x == 12.f);
        CHECK(value.y == 15.f);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("rect converting integer rectangles to double preserves all coordinates") {
        const Salix::RectI original(-100, 250, 16, 80);
        const Salix::RectD converted(original);
        CHECK(converted.x == -100.0);
        CHECK(converted.y == 250.0);
        CHECK(converted.w == 16.0);
        CHECK(converted.h == 80.0);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("rect converting fractional double rectangles to float preserves halves") {
        const Salix::RectD original(-3.5, 8.25, 12.5, -7.75);
        const Salix::RectF converted(original);
        CHECK(converted.x == doctest::Approx(-3.5f));
        CHECK(converted.y == doctest::Approx(8.25f));
        CHECK(converted.w == doctest::Approx(12.5f));
        CHECK(converted.h == doctest::Approx(-7.75f));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("rect equality distinguishes each independently modified field") {
        const Salix::RectI baseline(1, 2, 3, 4);
        CHECK(baseline != Salix::RectI(5, 2, 3, 4));
        CHECK(baseline != Salix::RectI(1, 5, 3, 4));
        CHECK(baseline != Salix::RectI(1, 2, 5, 4));
        CHECK(baseline != Salix::RectI(1, 2, 3, 5));
        CHECK_FALSE(baseline != Salix::RectI(1, 2, 3, 4));
    }

    // QA-006 teaching: Rect specialization and defaults — Default initialization sets x, y, w and h to zero separately, without constructing a nonzero physical box.
    TEST_CASE("rect default floating and double rectangles are zero-valued") {
        const Salix::RectF floating;
        const Salix::RectD double_precision;
        CHECK(floating == Salix::RectF(0.f, 0.f, 0.f, 0.f));
        CHECK(double_precision == Salix::RectD(0.0, 0.0, 0.0, 0.0));
    }

    // QA-006 teaching: Four-field Cereal value archive — JSON emits separate named x, y, w and h fields, preserving the distinction between position and dimensions.
    TEST_CASE("rect JSON roundtrip preserves signed and fractional rectangle members") {
        Salix::RectF original(-0.5f, 100.25f, 2.75f, -8.125f);
        std::stringstream stream;
        { cereal::JSONOutputArchive archive(stream); archive(original); }
        Salix::RectF restored;
        { cereal::JSONInputArchive archive(stream); archive(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("rect binary roundtrip preserves negative coordinates and dimensions") {
        Salix::RectI original(-88, 555, -21, 32);
        std::stringstream stream;
        { cereal::BinaryOutputArchive archive(stream); archive(original); }
        Salix::RectI restored;
        { cereal::BinaryInputArchive archive(stream); archive(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("rect stream output includes signed decimals and retains all labels") {
        const Salix::RectF value(-1.5f, 0.25f, 3.5f, -4.75f);
        std::ostringstream stream;
        stream << value;
        CHECK(stream.str() == "{ x: -1.5, y: 0.25, w: 3.5, h: -4.75 }");
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — The generic constructor uses enable_if to accept arithmetic inputs only; unsupported object types must fail overload selection at compile time.
    TEST_CASE("rect rectangle constructors reject nonarithmetic fields at compile time") {
        CHECK((std::is_constructible_v<Salix::RectI, int, float, double, short>));
        CHECK_FALSE((std::is_constructible_v<Salix::RectI, int, std::string, int, int>));
        CHECK((std::is_constructible_v<Salix::RectD, const Salix::RectI&>));
    }
}

// Rectangle value semantics, precision-preserving archives and signed extents.
TEST_SUITE("Salix::math::RectExtended") {
    // QA-006 teaching: Unnormalized scalar field representation — Binary fractions that fit the destination scalar are retained as values without rasterization or pixel rounding.
    TEST_CASE("rect extended double precision rectangles preserve subunit coordinates") {
        const Salix::RectD rect(-1.125, 0.0625, 5.375, -8.875);
        CHECK(rect.x == -1.125);
        CHECK(rect.y == 0.0625);
        CHECK(rect.w == 5.375);
        CHECK(rect.h == -8.875);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("rect extended copying rectangles preserves value state without aliasing") {
        Salix::RectI original(-20, 15, 12, 9);
        Salix::RectI copy(original);
        copy.w = 0;
        CHECK(original.w == 12);
        CHECK(copy != original);
        CHECK(copy.x == original.x);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("rect extended assignment replaces all members of destination rectangle") {
        const Salix::RectI src(4, -9, -7, 21);
        Salix::RectI dst(8, 8, 8, 8);
        dst = src;
        CHECK(dst == src);
        CHECK(dst.x == 4);
        CHECK(dst.y == -9);
        CHECK(dst.w == -7);
        CHECK(dst.h == 21);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("rect extended conversion from floats to ints truncates negative fractions toward zero") {
        const Salix::RectF original(-1.75f, -2.25f, -3.875f, -4.125f);
        const Salix::RectI result(original);
        CHECK(result == Salix::RectI(-1, -2, -3, -4));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Representable integral coordinates and extents convert componentwise into the destination arithmetic type without shape normalization.
    TEST_CASE("rect extended int to double and back conversion preserves representable coordinates") {
        const Salix::RectI original(-300, 200, 640, 480);
        const Salix::RectD doubles(original);
        const Salix::RectI restored(doubles);
        CHECK(restored == original);
    }

    // QA-006 teaching: Strict four-component equality — Even a degenerate zero-area rectangle remains distinguished by its position and the other fields.
    TEST_CASE("rect extended zero width and height still participate in strict value equality") {
        const Salix::RectI empty(5, 7, 0, 0);
        CHECK(empty == Salix::RectI(5, 7, 0, 0));
        CHECK(empty != Salix::RectI(5, 8, 0, 0));
        CHECK(empty != Salix::RectI(5, 7, 0, 1));
    }

    // QA-006 teaching: Unnormalized scalar field representation — Negative x/y or w/h remain signed values; Rect_ does not turn them into a canonical positive extent.
    TEST_CASE("rect extended negative rectangle extents are distinct from their positive counterparts") {
        const Salix::RectI flipped(0, 0, -64, -32);
        const Salix::RectI normal(0, 0, 64, 32);
        CHECK(flipped != normal);
        CHECK(flipped.w == -64);
        CHECK(flipped.h == -32);
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("rect extended binary serialization of double rectangle roundtrips exact values") {
        Salix::RectD original(-0.125, 22.5, 12345.75, -333.0625);
        std::stringstream bytes;
        { cereal::BinaryOutputArchive out(bytes); out(original); }
        Salix::RectD restored;
        { cereal::BinaryInputArchive in(bytes); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Four-field Cereal value archive — JSON emits separate named x, y, w and h fields, preserving the distinction between position and dimensions.
    TEST_CASE("rect extended JSON serialization uses named coordinate fields for portability") {
        Salix::RectI original(17, -8, 99, 201);
        std::stringstream json;
        { cereal::JSONOutputArchive out(json); out(original); }
        const std::string data = json.str();
        CHECK(data.find("\"x\"") != std::string::npos);
        CHECK(data.find("\"y\"") != std::string::npos);
        CHECK(data.find("\"w\"") != std::string::npos);
        CHECK(data.find("\"h\"") != std::string::npos);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("rect extended rectangle stream output handles zero negative dimensions and signs") {
        std::ostringstream stream;
        stream << Salix::RectI(0, -7, 0, -10);
        CHECK(stream.str() == "{ x: 0, y: -7, w: 0, h: -10 }");
    }
}

// Value and ownership contracts for the existing canonical suite.
#include <vector>
#include <cereal/types/vector.hpp>
TEST_SUITE("Salix::math::RectBatch647") {
    // QA-006 teaching: Value-only precision conversion — Roundtripping dyadic fractions from double to float and back preserves only values exactly representable by both types; no Cereal archive participates.
    TEST_CASE("a double-to-float-to-double roundtrip retains dyadic fractional rectangles") {
        Salix::RectD original(-1.125,2.25,7.5,-8.75);
        const Salix::RectF as_float(original);
        const Salix::RectD restored(as_float);
        CHECK(restored==original);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("integer conversion of signed fractional extents truncates toward zero") {
        Salix::RectD real(-8.75,3.5,-20.25,10.99);
        const Salix::RectI converted(real);
        CHECK(converted==Salix::RectI(-8,3,-20,10));
    }

    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("mixed numeric constructors preserve independently typed components") {
        Salix::RectD value(-4,3.25f,5ULL,-0.5);
        CHECK(value.x==-4.);
        CHECK(value.y==3.25);
        CHECK(value.w==5.);
        CHECK(value.h==-0.5);
    }

    // QA-006 teaching: Strict four-component equality — Even a degenerate zero-area rectangle remains distinguished by its position and the other fields.
    TEST_CASE("rectangle equality depends on the position even for zero-area rectangles") {
        const Salix::RectI a(0,0,0,0),b(1,0,0,0),c(0,1,0,0);
        CHECK(a!=b);
        CHECK(a!=c);
        CHECK(b!=c);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("rectangle assignment does not alias copied value fields") {
        Salix::RectI a(2,4,6,8),b=a;
        b.w=100;b.h=-50;
        CHECK(a.w==6);
        CHECK(a.h==8);
        CHECK(b!=a);
    }

    // QA-006 teaching: Four-field Cereal value archive — JSON emits separate named x, y, w and h fields, preserving the distinction between position and dimensions.
    TEST_CASE("serialized JSON includes all four independently named members") {
        Salix::RectD original(-2.5,4.125,8.25,-16.5);
        std::stringstream stream;{cereal::JSONOutputArchive out(stream);out(original);}
        const std::string json=stream.str();
        for(const char* key:{"\"x\"","\"y\"","\"w\"","\"h\""})CHECK(json.find(key)!=std::string::npos);
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("JSON roundtrip maintains negative and positive double precision dimensions") {
        Salix::RectD original(-0.125,0.375,-9.625,1200.5);
        std::stringstream stream;{cereal::JSONOutputArchive out(stream);out(original);}
        Salix::RectD restored;{cereal::JSONInputArchive in(stream);in(restored);}
        CHECK(restored==original);
    }

    // QA-006 teaching: Four-field Cereal value archive — Cereal keeps each rectangle's own x/y/w/h plus sequence ordering and duplicates; it does not sort rectangles by position.
    TEST_CASE("binary archive roundtrips multiple rectangles without losing order") {
        std::vector<Salix::RectI> values{Salix::RectI(1,2,3,4),Salix::RectI(-4,-3,-2,-1)};
        std::stringstream stream;{cereal::BinaryOutputArchive out(stream);out(values);}
        std::vector<Salix::RectI> loaded;{cereal::BinaryInputArchive in(stream);in(loaded);}
        REQUIRE(loaded.size()==2);
        CHECK(loaded[0]==values[0]);
        CHECK(loaded[1]==values[1]);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("a float rectangle retains the same signed values in its stream representation") {
        std::ostringstream out;out<<Salix::RectF(-2.5f,0.f,3.25f,-4.f);
        CHECK(out.str()=="{ x: -2.5, y: 0, w: 3.25, h: -4 }");
    }

    // QA-006 teaching: Four-field Cereal value archive — Loading into an existing rectangle must replace all four prior field values rather than retaining stale destination width/height.
    TEST_CASE("restoring JSON into a populated rectangle replaces every coordinate") {
        Salix::RectI original(-20,-10,30,40),target(1,2,3,4);
        std::stringstream data;{cereal::JSONOutputArchive out(data);out(original);}
        {cereal::JSONInputArchive in(data);in(target);}
        CHECK(target==original);
        CHECK(original==Salix::RectI(-20,-10,30,40));
    }
}

// Typed value and archive boundary tests added without touching runtime assets.
TEST_SUITE("Salix::Batch747::RectBatch747") {
    // QA-006 teaching: Typed arithmetic and explicit conversion — Arithmetic constructor accepts bool/char values; booleans are converted to numeric zero/one for the affected components.
    TEST_CASE("rectangle arithmetic constructor accepts boolean extents as zero and one") {
        const Salix::RectI r(-7,4,true,false);CHECK(r.x==-7);CHECK(r.y==4);CHECK(r.w==1);CHECK(r.h==0);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("rectangle double coordinate conversion to float preserves exact power of two fractions") {
        const Salix::RectD src(-0.0625,1.125,4.5,-8.25);const Salix::RectF out(src);CHECK(out==Salix::RectF(-0.0625f,1.125f,4.5f,-8.25f));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("rectangle converting signed decimal fractions into integers truncates each member individually") {
        const Salix::RectD src(-0.99,-3.01,5.99,-8.99);const Salix::RectI out(src);CHECK(out==Salix::RectI(0,-3,5,-8));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("rectangle integral construction retains large representable signed dimensions") {
        const Salix::RectI r(-1048576,1048576,32768,-32768);CHECK(r.x==-1048576);CHECK(r.y==1048576);CHECK(r.w==32768);CHECK(r.h==-32768);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("rectangle independent copies of floating extents do not share mutable storage") {
        Salix::RectF a(-2.f,3.f,4.f,-5.f),b=a;b.x=100.f;b.h=0.f;CHECK(a==Salix::RectF(-2.f,3.f,4.f,-5.f));CHECK(b!=a);
    }

    // QA-006 teaching: Strict four-component equality — Exact equality is transitive for the tested finite values and does not permit one-field tolerance.
    TEST_CASE("rectangle four-field equality is transitive across separately constructed double values") {
        const Salix::RectD a(2.125,-3.5,100.25,-1.125),b=a,c=b;CHECK(a==b);CHECK(b==c);CHECK(a==c);CHECK_FALSE(a!=c);
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("rectangle flipping width sign cannot preserve equality even at the same position") {
        const Salix::RectD positive(-4.,7.,16.,9.),flipped(-4.,7.,-16.,9.);CHECK(positive!=flipped);CHECK(positive.x==flipped.x);CHECK(positive.y==flipped.y);
    }

    // QA-006 teaching: Four-field Cereal value archive — Cereal keeps each rectangle's own x/y/w/h plus sequence ordering and duplicates; it does not sort rectangles by position.
    TEST_CASE("rectangle binary consecutive archives restore float and integer values separately") {
        Salix::RectI ints(-1,2,-3,4);Salix::RectF floats(0.125f,-0.5f,3.25f,10.f);std::stringstream ss;{cereal::BinaryOutputArchive out(ss);out(ints,floats);}Salix::RectI a;Salix::RectF b;{cereal::BinaryInputArchive in(ss);in(a,b);}CHECK(a==ints);CHECK(b==floats);
    }

    // QA-006 teaching: Four-field Cereal value archive — Cereal keeps each rectangle's own x/y/w/h plus sequence ordering and duplicates; it does not sort rectangles by position.
    TEST_CASE("rectangle JSON vector retains duplicate rectangles and a final negative-width rectangle") {
        std::vector<Salix::RectI> a{Salix::RectI(1,2,3,4),Salix::RectI(1,2,3,4),Salix::RectI(1,2,-3,4)};std::stringstream ss;{cereal::JSONOutputArchive out(ss);out(a);}std::vector<Salix::RectI> b;{cereal::JSONInputArchive in(ss);in(b);}REQUIRE(b.size()==3);CHECK(b[0]==b[1]);CHECK(b[1]!=b[2]);
    }

    // QA-006 teaching: Four-field Cereal value archive — Loading into an existing rectangle must replace all four prior field values rather than retaining stale destination width/height.
    TEST_CASE("rectangle serializing and restoring an empty double rectangle replaces populated destination") {
        Salix::RectD empty(0.,0.,0.,0.),target(1.,2.,3.,4.);std::stringstream ss;{cereal::JSONOutputArchive out(ss);out(empty);}{cereal::JSONInputArchive in(ss);in(target);}CHECK(target==empty);
    }
}

#include <cmath>
#include <cstdint>
#include <limits>
TEST_SUITE("Salix::math::RectBatch947") {
    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("Rect and RectI aliases resolve to the exact same integer rectangle type") {
        CHECK((std::is_same_v<Salix::Rect, Salix::RectI>));
        CHECK(sizeof(Salix::Rect) == sizeof(Salix::RectI));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Rect_<U> to Rect_<T> conversion is explicit: callers must opt in instead of silently changing scalar precision.
    TEST_CASE("cross-type rectangle conversion is constructible but deliberately explicit") {
        CHECK((std::is_constructible_v<Salix::RectI, Salix::RectD>));
        CHECK_FALSE((std::is_convertible_v<Salix::RectD, Salix::RectI>));
        CHECK((std::is_constructible_v<Salix::RectD, Salix::RectI>));
        CHECK_FALSE((std::is_convertible_v<Salix::RectI, Salix::RectD>));
    }

    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("long double constructor inputs convert independently into double rectangle fields") {
        Salix::RectD rect(1.25L, -2.5L, 4.0L, 8.125L);
        CHECK(rect.x == doctest::Approx(1.25));
        CHECK(rect.y == doctest::Approx(-2.5));
        CHECK(rect.w == doctest::Approx(4.0));
        CHECK(rect.h == doctest::Approx(8.125));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Representable integral coordinates and extents convert componentwise into the destination arithmetic type without shape normalization.
    TEST_CASE("mixed short and unsigned short inputs preserve representable integer fields") {
        const short x = -123;
        const unsigned short y = 456;
        const short w = 789;
        const unsigned short h = 1024;
        Salix::RectI rect(x, y, w, h);
        CHECK(rect.x == -123);
        CHECK(rect.y == 456);
        CHECK(rect.w == 789);
        CHECK(rect.h == 1024);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("integer to float to integer conversion is exact for modest signed coordinates") {
        const Salix::RectI source{-4096, 2048, 512, -256};
        const Salix::RectF as_float(source);
        const Salix::RectI restored(as_float);
        CHECK(restored == source);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("floating rectangle preserves signed zero in each independently supplied field") {
        const Salix::RectF rect{-0.0f, 0.0f, -0.0f, 0.0f};
        CHECK(std::signbit(rect.x));
        CHECK_FALSE(std::signbit(rect.y));
        CHECK(std::signbit(rect.w));
        CHECK_FALSE(std::signbit(rect.h));
    }

    // QA-006 teaching: Unnormalized scalar field representation — Signed infinity may be stored as a float/double diagnostic value; this does not mean the rectangle is valid for clipping.
    TEST_CASE("double rectangle accepts signed infinities without normalizing them") {
        const double inf = std::numeric_limits<double>::infinity();
        const Salix::RectD rect{-inf, inf, inf, -inf};
        CHECK(std::isinf(rect.x));
        CHECK(std::signbit(rect.x));
        CHECK(std::isinf(rect.y));
        CHECK_FALSE(std::signbit(rect.y));
        CHECK(std::isinf(rect.w));
        CHECK(std::isinf(rect.h));
        CHECK(std::signbit(rect.h));
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("JSON roundtrip preserves exact dyadic double rectangle values") {
        const Salix::RectD source{-0.125, 0.25, 1024.5, -2048.25};
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::RectD restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == source);
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("binary roundtrip preserves signed fractional float rectangle values") {
        const Salix::RectF source{-1.5f, 2.25f, -3.75f, 4.5f};
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RectF restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == source);
    }

    // QA-006 teaching: Independent value-copy semantics — Assigning a rectangle to itself preserves all four fields, not a partially mutated tuple.
    TEST_CASE("self assignment preserves every double rectangle field") {
        Salix::RectD rect{-7.5, 8.25, 0.0, -11.125};
        const Salix::RectD expected = rect;
        rect = rect;
        CHECK(rect == expected);
    }
}

TEST_SUITE("Salix::math::RectClosure1747") {
    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch1747 rect aliases preserve their intended scalar member types") {
        CHECK((std::is_same_v<decltype(Salix::RectI{}.x), int>));
        CHECK((std::is_same_v<decltype(Salix::RectF{}.x), float>));
        CHECK((std::is_same_v<decltype(Salix::RectD{}.x), double>));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Rect_<U> to Rect_<T> conversion is explicit: callers must opt in instead of silently changing scalar precision.
    TEST_CASE("batch1747 rect converting constructor is explicit while remaining constructible") {
        CHECK((std::is_constructible_v<Salix::RectI, const Salix::RectF&>));
        CHECK_FALSE((std::is_convertible_v<Salix::RectF, Salix::RectI>));
        CHECK((std::is_constructible_v<Salix::RectD, const Salix::RectI&>));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Arithmetic constructor accepts bool/char values; booleans are converted to numeric zero/one for the affected components.
    TEST_CASE("batch1747 rect generic arithmetic constructor accepts bool and char members") {
        const Salix::RectI rect(true, false, static_cast<char>(7), static_cast<unsigned char>(9));
        CHECK(rect.x == 1);
        CHECK(rect.y == 0);
        CHECK(rect.w == 7);
        CHECK(rect.h == 9);
    }

    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("batch1747 rect mixed long long and unsigned construction converts each member independently") {
        const Salix::RectD rect(-123456789LL, 42ULL, -3.5f, 8);
        CHECK(rect.x == doctest::Approx(-123456789.0));
        CHECK(rect.y == doctest::Approx(42.0));
        CHECK(rect.w == doctest::Approx(-3.5));
        CHECK(rect.h == doctest::Approx(8.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch1747 rect fractional to integer conversion truncates every component toward zero") {
        const Salix::RectD source(-0.999, 0.999, -7.999, 7.999);
        const Salix::RectI converted(source);
        CHECK(converted == Salix::RectI(0, 0, -7, 7));
    }

    // QA-006 teaching: Independent value-copy semantics — Assigning a rectangle to itself preserves all four fields, not a partially mutated tuple.
    TEST_CASE("batch1747 rect self assignment preserves all four members") {
        Salix::RectI rect(-5, 6, -7, 8);
        rect = rect;
        CHECK(rect == Salix::RectI(-5, 6, -7, 8));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch1747 rect swapping values exchanges position and extents together") {
        Salix::RectF first(1.0f, 2.0f, 3.0f, 4.0f);
        Salix::RectF second(-1.0f, -2.0f, -3.0f, -4.0f);
        std::swap(first, second);
        CHECK(first == Salix::RectF(-1.0f, -2.0f, -3.0f, -4.0f));
        CHECK(second == Salix::RectF(1.0f, 2.0f, 3.0f, 4.0f));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch1747 rect equality and inequality remain strict complements") {
        const Salix::RectD a(1.0, 2.0, 3.0, 4.0);
        const Salix::RectD b(1.0, 2.0, 3.0, 4.0);
        const Salix::RectD c(1.0, 2.0, 3.0, 4.5);
        CHECK(a == b);
        CHECK_FALSE(a != b);
        CHECK(a != c);
        CHECK_FALSE(a == c);
    }

    // QA-006 teaching: Four-field Cereal value archive — Identical source values produce stable output in the same archive format; this is not a cross-version Cereal compatibility promise.
    TEST_CASE("batch1747 rect JSON serialization is deterministic for identical values") {
        const Salix::RectI value(-12, 34, 56, -78);
        std::stringstream first, second;
        { cereal::JSONOutputArchive out(first); out(value); }
        { cereal::JSONOutputArchive out(second); out(value); }
        CHECK(first.str() == second.str());
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch1747 rect binary serialization is deterministic for identical double rectangles") {
        const Salix::RectD value(-0.125, 2.5, -16.75, 32.0);
        std::stringstream first, second;
        { cereal::BinaryOutputArchive out(first); out(value); }
        { cereal::BinaryOutputArchive out(second); out(value); }
        CHECK(first.str() == second.str());
    }
}

TEST_SUITE("Salix::math::RectBatch2547") {
    // QA-006 teaching: Rect specialization and defaults — Rect aliases RectI as the same exported int specialization; RectF and RectD are separate float/double value types.
    TEST_CASE("batch2547 default rectangles of every exported scalar type begin zeroed") {
        const Salix::RectI a; const Salix::RectF b; const Salix::RectD c;
        CHECK(a==Salix::RectI(0,0,0,0)); CHECK(b==Salix::RectF(0.f,0.f,0.f,0.f)); CHECK(c==Salix::RectD(0.0,0.0,0.0,0.0));
    }
    // QA-006 teaching: Unnormalized scalar field representation — Negative x/y or w/h remain signed values; Rect_ does not turn them into a canonical positive extent.
    TEST_CASE("batch2547 integer rectangle preserves signed extreme representable values") {
        const Salix::RectI r(std::numeric_limits<int>::min(),std::numeric_limits<int>::max(),-1,0);
        CHECK(r.x==std::numeric_limits<int>::min()); CHECK(r.y==std::numeric_limits<int>::max()); CHECK(r.w==-1); CHECK(r.h==0);
    }
    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch2547 float to integer conversion truncates positive and negative fractions toward zero") {
        const Salix::RectF source(-9.99f,9.99f,-0.25f,0.25f); const Salix::RectI r(source);
        CHECK(r==Salix::RectI(-9,9,0,0));
    }
    // QA-006 teaching: Typed arithmetic and explicit conversion — Representable integral coordinates and extents convert componentwise into the destination arithmetic type without shape normalization.
    TEST_CASE("batch2547 integer to double conversion preserves moderate coordinates exactly") {
        const Salix::RectI source(-12345,23456,-3456,4567); const Salix::RectD r(source);
        CHECK(r.x==-12345.0); CHECK(r.y==23456.0); CHECK(r.w==-3456.0); CHECK(r.h==4567.0);
    }
    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("batch2547 mixed arithmetic constructor converts each component independently") {
        const Salix::RectF r(static_cast<short>(-7),8.5,static_cast<unsigned char>(9),10LL);
        CHECK(r.x==doctest::Approx(-7.f)); CHECK(r.y==doctest::Approx(8.5f)); CHECK(r.w==doctest::Approx(9.f)); CHECK(r.h==doctest::Approx(10.f));
    }
    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch2547 equality changes when only x differs") {
        const Salix::RectI a(1,2,3,4),b(9,2,3,4); CHECK(a!=b); CHECK_FALSE(a==b);
    }
    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch2547 equality changes when only width differs") {
        const Salix::RectD a(1,2,3,4),b(1,2,8,4); CHECK(a!=b); CHECK_FALSE(a==b);
    }
    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch2547 ostream formatting preserves negative floating components") {
        const Salix::RectF r(-1.5f,2.25f,-3.75f,4.5f); std::stringstream ss; ss<<r;
        CHECK(ss.str()=="{ x: -1.5, y: 2.25, w: -3.75, h: 4.5 }");
    }
    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch2547 JSON roundtrip preserves zero and negative integer extents") {
        const Salix::RectI source(0,-2,0,-4); std::stringstream ss; {cereal::JSONOutputArchive out(ss); out(source);}
        Salix::RectI restored; {cereal::JSONInputArchive in(ss); in(restored);} CHECK(restored==source);
    }
    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch2547 binary roundtrip preserves finite double components exactly") {
        const Salix::RectD source(0.125,-0.25,4096.5,-8192.75); std::stringstream ss; {cereal::BinaryOutputArchive out(ss); out(source);}
        Salix::RectD restored; {cereal::BinaryInputArchive in(ss); in(restored);} CHECK(restored==source);
    }
}

TEST_SUITE("Salix::math::RectBatch3147") {
    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch3147 Rect alias remains exactly integer Rect specialization") {
        CHECK((std::is_same_v<Salix::Rect, Salix::Rect_<int>>));
        CHECK((std::is_same_v<Salix::Rect, Salix::RectI>));
    }

    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("batch3147 float rectangle constructor converts integral arguments independently") {
        const Salix::RectF r(-1, 2, 3, -4);
        CHECK(r == Salix::RectF(-1.0f, 2.0f, 3.0f, -4.0f));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("batch3147 double rectangle constructor preserves mixed finite arithmetic arguments") {
        const Salix::RectD r(-1.25f, 2, 3.5, -4LL);
        CHECK(r.x == doctest::Approx(-1.25)); CHECK(r.y == doctest::Approx(2.0));
        CHECK(r.w == doctest::Approx(3.5)); CHECK(r.h == doctest::Approx(-4.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Rect_<U> to Rect_<T> conversion is explicit: callers must opt in instead of silently changing scalar precision.
    TEST_CASE("batch3147 explicit double to float conversion preserves moderate fractional coordinates") {
        const Salix::RectD source(-1.25, 2.5, -3.75, 4.0);
        const Salix::RectF converted(source);
        CHECK(converted == Salix::RectF(-1.25f, 2.5f, -3.75f, 4.0f));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Representable integral coordinates and extents convert componentwise into the destination arithmetic type without shape normalization.
    TEST_CASE("batch3147 integer to double conversion preserves negative extents exactly") {
        const Salix::RectI source(12, -34, -56, 78);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(12.0, -34.0, -56.0, 78.0));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch3147 equality distinguishes a Y-only change") {
        const Salix::RectI a(1, 2, 3, 4), b(1, 9, 3, 4);
        CHECK(a != b); CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch3147 equality distinguishes a height-only change") {
        const Salix::RectF a(1.0f, 2.0f, 3.0f, 4.0f), b(1.0f, 2.0f, 3.0f, 5.0f);
        CHECK(a != b); CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch3147 ostream formatting preserves zero integer rectangle") {
        const Salix::RectI r(0, 0, 0, 0);
        std::stringstream stream; stream << r;
        CHECK(stream.str() == "{ x: 0, y: 0, w: 0, h: 0 }");
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch3147 JSON roundtrip preserves mixed signed float rectangle") {
        const Salix::RectF original(-0.125f, 1.5f, -32.25f, 64.75f);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectF restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch3147 copy assignment transfers all four double members independently") {
        Salix::RectD target(1.0, 2.0, 3.0, 4.0);
        const Salix::RectD source(-5.0, 6.25, -7.5, 8.75);
        target = source;
        CHECK(target == source);
    }
}
TEST_SUITE("Salix::math::RectBatch3547") {
    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch3547 boolean arithmetic constructor converts true and false to integer components") {
        const Salix::RectI r(true, false, true, false);
        CHECK(r == Salix::RectI(1, 0, 1, 0));
    }

    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("batch3547 mixed small integral types convert independently into double rectangle") {
        const Salix::RectD r(static_cast<signed char>(-8), static_cast<unsigned char>(9),
                             static_cast<short>(-10), static_cast<unsigned short>(11));
        CHECK(r == Salix::RectD(-8.0, 9.0, -10.0, 11.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("batch3547 integer to float conversion preserves signed moderate extents") {
        const Salix::RectI source(-101, 202, -303, 404);
        const Salix::RectF converted(source);
        CHECK(converted == Salix::RectF(-101.0f, 202.0f, -303.0f, 404.0f));
    }

    // QA-006 teaching: Explicit scalar precision conversion — Binary-power fractions that fit both float and double retain exact values on a componentwise Rect_<T> cast; no Cereal serialization is involved.
    TEST_CASE("batch3547 float to double conversion preserves representative binary fractions") {
        const Salix::RectF source(-0.5f, 0.25f, -8.125f, 16.75f);
        const Salix::RectD converted(source);
        CHECK(converted.x == doctest::Approx(-0.5));
        CHECK(converted.y == doctest::Approx(0.25));
        CHECK(converted.w == doctest::Approx(-8.125));
        CHECK(converted.h == doctest::Approx(16.75));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch3547 double to integer conversion truncates every signed fraction toward zero") {
        const Salix::RectD source(-9.75, 8.75, -0.99, 0.99);
        const Salix::RectI converted(source);
        CHECK(converted == Salix::RectI(-9, 8, 0, 0));
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch3547 copy construction creates independent rectangle storage") {
        Salix::RectI source(1, 2, 3, 4);
        Salix::RectI copy(source);
        source.x = 99; source.h = 88;
        CHECK(copy == Salix::RectI(1, 2, 3, 4));
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch3547 copy assignment creates independent double rectangle storage") {
        Salix::RectD source(-1.0, 2.0, -3.0, 4.0);
        Salix::RectD copy;
        copy = source;
        source.y = 200.0;
        source.w = 300.0;
        CHECK(copy == Salix::RectD(-1.0, 2.0, -3.0, 4.0));
    }

    // QA-006 teaching: Strict four-component equality — Floating +0 and -0 compare equal under IEEE numeric `==`; stored sign bits can still be distinct.
    TEST_CASE("batch3547 floating negative zero rectangle compares equal to positive zero rectangle") {
        const Salix::RectF negative_zero(-0.0f, 0.0f, -0.0f, 0.0f);
        const Salix::RectF positive_zero(0.0f, 0.0f, 0.0f, 0.0f);
        CHECK(negative_zero == positive_zero);
        CHECK_FALSE(negative_zero != positive_zero);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch3547 double rectangle ostream preserves component order and signs") {
        const Salix::RectD r(-1.25, 2.5, -3.75, 4.125);
        std::stringstream stream;
        stream << r;
        CHECK(stream.str() == "{ x: -1.25, y: 2.5, w: -3.75, h: 4.125 }");
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Rect_<U> to Rect_<T> conversion is explicit: callers must opt in instead of silently changing scalar precision.
    TEST_CASE("batch3547 cross scalar rectangle conversion remains explicit but constructible") {
        CHECK((std::is_constructible_v<Salix::RectI, const Salix::RectF&>));
        CHECK_FALSE((std::is_convertible_v<Salix::RectF, Salix::RectI>));
    }
}

TEST_SUITE("Salix::math::RectBatch3947") {
    // QA-006 teaching: Typed arithmetic and explicit conversion — Arithmetic constructor accepts bool/char values; booleans are converted to numeric zero/one for the affected components.
    TEST_CASE("batch3947 boolean arithmetic constructor maps directly into double components") {
        const Salix::RectD r(true, false, true, false);
        CHECK(r == Salix::RectD(1.0, 0.0, 1.0, 0.0));
    }

    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("batch3947 unsigned arithmetic constructor converts components independently into integer rectangle") {
        const Salix::RectI r(1u, 2u, 3u, 4u);
        CHECK(r == Salix::RectI(1, 2, 3, 4));
    }

    // QA-006 teaching: Explicit scalar precision conversion — Binary-power fractions that fit both float and double retain exact values on a componentwise Rect_<T> cast; no Cereal serialization is involved.
    TEST_CASE("batch3947 double to float conversion preserves moderate binary fractions") {
        const Salix::RectD source(-0.5, 0.25, -8.125, 16.75);
        const Salix::RectF converted(source);
        CHECK(converted == Salix::RectF(-0.5f, 0.25f, -8.125f, 16.75f));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch3947 float to integer conversion truncates fractions near zero toward zero") {
        const Salix::RectF source(-0.75f, 0.75f, -1.25f, 1.25f);
        const Salix::RectI converted(source);
        CHECK(converted == Salix::RectI(0, 0, -1, 1));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch3947 inequality detects an x only difference") {
        const Salix::RectD a(1.0, 2.0, 3.0, 4.0);
        const Salix::RectD b(1.5, 2.0, 3.0, 4.0);
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Strict four-component equality — Floating +0 and -0 compare equal under IEEE numeric `==`; stored sign bits can still be distinct.
    TEST_CASE("batch3947 negative zero double rectangle equals positive zero rectangle") {
        const Salix::RectD a(-0.0, 0.0, -0.0, 0.0);
        const Salix::RectD b(0.0, 0.0, 0.0, 0.0);
        CHECK(a == b);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch3947 integer rectangle ostream preserves signed extents") {
        const Salix::RectI r(-1, 2, -3, 4);
        std::stringstream stream;
        stream << r;
        CHECK(stream.str() == "{ x: -1, y: 2, w: -3, h: 4 }");
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch3947 JSON roundtrip preserves representative double rectangle") {
        const Salix::RectD original(-0.125, 2.5, -16.75, 32.0);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectD restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch3947 binary roundtrip preserves representative float rectangle") {
        const Salix::RectF original(-1.25f, 2.5f, -3.75f, 4.125f);
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(original); }
        Salix::RectF restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Rect_<U> to Rect_<T> conversion is explicit: callers must opt in instead of silently changing scalar precision.
    TEST_CASE("batch3947 cross scalar rectangle conversion remains explicit") {
        CHECK((std::is_constructible_v<Salix::RectF, const Salix::RectD&>));
        CHECK_FALSE((std::is_convertible_v<Salix::RectD, Salix::RectF>));
    }
}

TEST_SUITE("Salix::math::RectBatch4247") {
    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch4247 default rectangle aliases start at four zero components") {
        const Salix::RectI i;
        const Salix::RectF f;
        const Salix::RectD d;
        CHECK(i == Salix::RectI(0, 0, 0, 0));
        CHECK(f == Salix::RectF(0.0f, 0.0f, 0.0f, 0.0f));
        CHECK(d == Salix::RectD(0.0, 0.0, 0.0, 0.0));
    }

    // QA-006 teaching: Componentwise arithmetic construction — Rect_<T> statically casts each of x, y, w and h independently; converting mixed arithmetic input is not a shared-buffer copy.
    TEST_CASE("batch4247 mixed arithmetic constructor converts each integer component independently") {
        const Salix::RectI r(-1.9, 2.9f, -3LL, 4u);
        CHECK(r == Salix::RectI(-1, 2, -3, 4));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("batch4247 integer to float conversion preserves signed extents") {
        const Salix::RectI source(-42, 47, -84, 94);
        const Salix::RectF converted(source);
        CHECK(converted == Salix::RectF(-42.0f, 47.0f, -84.0f, 94.0f));
    }

    // QA-006 teaching: Explicit scalar precision conversion — Binary-power fractions that fit both float and double retain exact values on a componentwise Rect_<T> cast; no Cereal serialization is involved.
    TEST_CASE("batch4247 float to double conversion preserves binary fractions") {
        const Salix::RectF source(-0.5f, 0.25f, -8.125f, 16.75f);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(-0.5, 0.25, -8.125, 16.75));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch4247 double to integer conversion truncates signed fractions toward zero") {
        const Salix::RectD source(-4.9, 4.9, -0.5, 0.5);
        const Salix::RectI converted(source);
        CHECK(converted == Salix::RectI(-4, 4, 0, 0));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch4247 inequality detects width only difference") {
        const Salix::RectI a(1, 2, 3, 4);
        const Salix::RectI b(1, 2, 30, 4);
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch4247 copy construction remains independent after source mutation") {
        Salix::RectF source(1.0f, 2.0f, 3.0f, 4.0f);
        const Salix::RectF copy(source);
        source.x = 99.0f;
        source.h = 88.0f;
        CHECK(copy == Salix::RectF(1.0f, 2.0f, 3.0f, 4.0f));
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch4247 integer rectangle ostream preserves component ordering") {
        const Salix::RectI r(-42, 47, -84, 94);
        std::stringstream stream;
        stream << r;
        CHECK(stream.str() == "{ x: -42, y: 47, w: -84, h: 94 }");
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch4247 JSON roundtrip preserves double rectangle values") {
        const Salix::RectD original(-4.247, 7.424, -42.47, 74.24);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectD restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Rect_<U> to Rect_<T> conversion is explicit: callers must opt in instead of silently changing scalar precision.
    TEST_CASE("batch4247 cross scalar rectangle construction remains explicit") {
        CHECK((std::is_constructible_v<Salix::RectI, const Salix::RectD&>));
        CHECK_FALSE((std::is_convertible_v<Salix::RectD, Salix::RectI>));
    }
}

TEST_SUITE("Salix::math::RectBatch4647") {
    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("batch4647 float rectangle accepts mixed arithmetic constructor arguments componentwise") {
        const Salix::RectF r(-4, 6.5, 47u, -8LL);
        CHECK(r == Salix::RectF(-4.0f, 6.5f, 47.0f, -8.0f));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Arithmetic constructor accepts bool/char values; booleans are converted to numeric zero/one for the affected components.
    TEST_CASE("batch4647 double rectangle converts boolean arithmetic constructor values directly") {
        const Salix::RectD r(false, true, false, true);
        CHECK(r == Salix::RectD(0.0, 1.0, 0.0, 1.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Rect_<U> to Rect_<T> conversion is explicit: callers must opt in instead of silently changing scalar precision.
    TEST_CASE("batch4647 integer to double explicit conversion preserves signed components") {
        const Salix::RectI source(-4647, 7464, -47, 64);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(-4647.0, 7464.0, -47.0, 64.0));
    }

    // QA-006 teaching: Explicit scalar precision conversion — Binary-power fractions that fit both float and double retain exact values on a componentwise Rect_<T> cast; no Cereal serialization is involved.
    TEST_CASE("batch4647 moderate double to float explicit conversion preserves binary fractions") {
        const Salix::RectD source(-0.5, 0.25, -8.125, 16.75);
        const Salix::RectF converted(source);
        CHECK(converted == Salix::RectF(-0.5f, 0.25f, -8.125f, 16.75f));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch4647 inequality detects y only difference") {
        const Salix::RectI a(1, 2, 3, 4);
        const Salix::RectI b(1, 20, 3, 4);
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch4647 inequality detects height only difference") {
        const Salix::RectD a(1.0, 2.0, 3.0, 4.0);
        const Salix::RectD b(1.0, 2.0, 3.0, 40.0);
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch4647 copy assignment leaves destination independent after source mutation") {
        Salix::RectF source(-1.0f, 2.0f, -3.0f, 4.0f);
        Salix::RectF copy;
        copy = source;
        source.x = 99.0f;
        source.y = 88.0f;
        CHECK(copy == Salix::RectF(-1.0f, 2.0f, -3.0f, 4.0f));
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch4647 JSON archive roundtrip preserves signed integer rectangle") {
        const Salix::RectI original(-4647, 7464, -123, 456);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectI restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch4647 binary archive roundtrip preserves representative double rectangle") {
        const Salix::RectD original(-4.647, 7.464, -0.125, 16.5);
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(original); }
        Salix::RectD restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch4647 floating rectangle ostream preserves component order") {
        const Salix::RectF r(-4.5f, 7.25f, -6.0f, 8.125f);
        std::stringstream stream;
        stream << r;
        CHECK(stream.str() == "{ x: -4.5, y: 7.25, w: -6, h: 8.125 }");
    }
}

TEST_SUITE("Salix::math::RectBatch5047") {
    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch5047 default aliases initialize every component to zero") {
        CHECK(Salix::RectI() == Salix::RectI(0, 0, 0, 0));
        CHECK(Salix::RectF() == Salix::RectF(0.0f, 0.0f, 0.0f, 0.0f));
        CHECK(Salix::RectD() == Salix::RectD(0.0, 0.0, 0.0, 0.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch5047 mixed floating constructor truncates integer rectangle components toward zero") {
        const Salix::RectI r(-5.9, 4.9, -7.1, 8.1);
        CHECK(r == Salix::RectI(-5, 4, -7, 8));
    }

    // QA-006 teaching: Rect specialization and defaults — Each Rect_<T> specialization holds four scalar values directly, with no heap-owned geometry or renderer resources.
    TEST_CASE("batch5047 floating rectangle converts boolean constructor values to numeric channels") {
        const Salix::RectF r(true, false, true, false);
        CHECK(r == Salix::RectF(1.0f, 0.0f, 1.0f, 0.0f));
    }

    // QA-006 teaching: Explicit scalar precision conversion — Binary-power fractions that fit both float and double retain exact values on a componentwise Rect_<T> cast; no Cereal serialization is involved.
    TEST_CASE("batch5047 float to double explicit conversion preserves exact binary fractions") {
        const Salix::RectF source(-0.5f, 0.25f, -8.125f, 16.75f);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(-0.5, 0.25, -8.125, 16.75));
    }

    // QA-006 teaching: Independent value-copy semantics — Assigning a rectangle to itself preserves all four fields, not a partially mutated tuple.
    TEST_CASE("batch5047 self assignment preserves complete rectangle value") {
        Salix::RectD r(-5.047, 7.405, -50.0, 47.0);
        r = r;
        CHECK(r == Salix::RectD(-5.047, 7.405, -50.0, 47.0));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch5047 inequality detects x only difference") {
        const Salix::RectI a(1, 2, 3, 4);
        const Salix::RectI b(10, 2, 3, 4);
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch5047 inequality detects width only difference") {
        const Salix::RectF a(1.0f, 2.0f, 3.0f, 4.0f);
        const Salix::RectF b(1.0f, 2.0f, 30.0f, 4.0f);
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Four-field Cereal value archive — An all-zero rectangle is a legitimate serializable value and should overwrite a nonzero destination.
    TEST_CASE("batch5047 JSON archive roundtrip preserves canonical zero rectangle") {
        const Salix::RectD original;
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectD restored(1.0, 2.0, 3.0, 4.0);
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch5047 ostream formats signed integer rectangle in canonical field order") {
        const Salix::RectI r(-5, 0, 47, -9);
        std::stringstream stream;
        stream << r;
        CHECK(stream.str() == "{ x: -5, y: 0, w: 47, h: -9 }");
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch5047 rectangle aliases remain copy and move constructible value types") {
        CHECK((std::is_copy_constructible_v<Salix::RectI>));
        CHECK((std::is_move_constructible_v<Salix::RectF>));
        CHECK((std::is_copy_assignable_v<Salix::RectD>));
        CHECK((std::is_move_assignable_v<Salix::RectD>));
    }
}

TEST_SUITE("Salix::math::RectBatch5447") {
    // QA-006 teaching: Unnormalized scalar field representation — Negative x/y or w/h remain signed values; Rect_ does not turn them into a canonical positive extent.
    TEST_CASE("batch5447 integer rectangle stores signed components verbatim") {
        const Salix::RectI r(-5, 4, -4, 7);
        CHECK(r.x == -5);
        CHECK(r.y == 4);
        CHECK(r.w == -4);
        CHECK(r.h == 7);
    }

    // QA-006 teaching: Unnormalized scalar field representation — Signed floating zero can be stored in individual members, even though numeric == treats +0 and -0 as equal.
    TEST_CASE("batch5447 floating rectangle stores signed zero and fractions verbatim") {
        const Salix::RectF r(-0.0f, 0.25f, -5.447f, 7.445f);
        CHECK(r.x == -0.0f);
        CHECK(r.y == 0.25f);
        CHECK(r.w == -5.447f);
        CHECK(r.h == 7.445f);
    }

    // QA-006 teaching: Rect specialization and defaults — Each Rect_<T> specialization holds four scalar values directly, with no heap-owned geometry or renderer resources.
    TEST_CASE("batch5447 double rectangle generic constructor converts integer inputs") {
        const Salix::RectD r(-5, 4, -4, 7);
        CHECK(r == Salix::RectD(-5.0, 4.0, -4.0, 7.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch5447 float to integer conversion truncates every component toward zero") {
        const Salix::RectF source(-5.9f, 4.9f, -4.1f, 7.8f);
        const Salix::RectI converted(source);
        CHECK(converted == Salix::RectI(-5, 4, -4, 7));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Representable integral coordinates and extents convert componentwise into the destination arithmetic type without shape normalization.
    TEST_CASE("batch5447 integer to double conversion preserves exact integral components") {
        const Salix::RectI source(-5447, 7445, 0, 1);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(-5447.0, 7445.0, 0.0, 1.0));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch5447 equality requires every component to match") {
        const Salix::RectI base(1, 2, 3, 4);
        CHECK(base == Salix::RectI(1, 2, 3, 4));
        CHECK(base != Salix::RectI(1, 2, 3, 5));
        CHECK(base != Salix::RectI(1, 2, 30, 4));
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch5447 copy construction remains independent after source mutation") {
        Salix::RectF source(-5.0f, 4.0f, -4.0f, 7.0f);
        const Salix::RectF copy(source);
        source.x = 99.0f;
        CHECK(copy == Salix::RectF(-5.0f, 4.0f, -4.0f, 7.0f));
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch5447 JSON roundtrip preserves negative dimensions") {
        const Salix::RectI original(-5, 4, -44, -77);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectI restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch5447 ostream formats double rectangle in canonical field order") {
        const Salix::RectD r(-5.5, 4.25, -4.0, 7.75);
        std::stringstream stream;
        stream << r;
        CHECK(stream.str() == "{ x: -5.5, y: 4.25, w: -4, h: 7.75 }");
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch5447 all aliases retain standard value copy assignment behavior") {
        Salix::RectI a(1, 2, 3, 4), b;
        Salix::RectF c(1.0f, 2.0f, 3.0f, 4.0f), d;
        Salix::RectD e(1.0, 2.0, 3.0, 4.0), f;
        b = a; d = c; f = e;
        CHECK(b == a);
        CHECK(d == c);
        CHECK(f == e);
    }
}

TEST_SUITE("Salix::math::RectBatch5847") {
    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch5847 default aliases initialize all components to zero") {
        CHECK(Salix::RectI() == Salix::RectI(0, 0, 0, 0));
        CHECK(Salix::RectF() == Salix::RectF(0.0f, 0.0f, 0.0f, 0.0f));
        CHECK(Salix::RectD() == Salix::RectD(0.0, 0.0, 0.0, 0.0));
    }

    // QA-006 teaching: Unnormalized scalar field representation — Negative x/y or w/h remain signed values; Rect_ does not turn them into a canonical positive extent.
    TEST_CASE("batch5847 signed integer components are stored verbatim") {
        const Salix::RectI r(-58, 47, -5847, 7485);
        CHECK(r.x == -58);
        CHECK(r.y == 47);
        CHECK(r.w == -5847);
        CHECK(r.h == 7485);
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch5847 mixed floating construction truncates integer components toward zero") {
        const Salix::RectI r(-58.9, 47.9, -5.847, 7.485);
        CHECK(r == Salix::RectI(-58, 47, -5, 7));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch5847 float to integer conversion truncates every component toward zero") {
        const Salix::RectF source(-5.9f, 8.9f, -4.1f, 7.8f);
        const Salix::RectI converted(source);
        CHECK(converted == Salix::RectI(-5, 8, -4, 7));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Representable integral coordinates and extents convert componentwise into the destination arithmetic type without shape normalization.
    TEST_CASE("batch5847 integer to double conversion preserves integral values exactly") {
        const Salix::RectI source(-5847, 7485, 0, 1);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(-5847.0, 7485.0, 0.0, 1.0));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch5847 equality and inequality inspect every component") {
        const Salix::RectI base(1, 2, 3, 4);
        CHECK(base == Salix::RectI(1, 2, 3, 4));
        CHECK(base != Salix::RectI(9, 2, 3, 4));
        CHECK(base != Salix::RectI(1, 2, 3, 9));
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch5847 copy remains independent after source mutation") {
        Salix::RectF source(-5.0f, 8.0f, -4.0f, 7.0f);
        const Salix::RectF copy(source);
        source.x = 99.0f;
        source.w = 100.0f;
        CHECK(copy == Salix::RectF(-5.0f, 8.0f, -4.0f, 7.0f));
    }

    // QA-006 teaching: Independent value-copy semantics — Assigning a rectangle to itself preserves all four fields, not a partially mutated tuple.
    TEST_CASE("batch5847 self assignment preserves complete value") {
        Salix::RectD r(-5.847, 7.485, -58.0, 47.0);
        r = r;
        CHECK(r == Salix::RectD(-5.847, 7.485, -58.0, 47.0));
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch5847 JSON archive roundtrip preserves negative extents") {
        const Salix::RectI original(-58, 47, -5847, -7485);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectI restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch5847 ostream preserves canonical component labels and order") {
        const Salix::RectD r(-5.5, 8.25, -4.0, 7.75);
        std::stringstream stream;
        stream << r;
        CHECK(stream.str() == "{ x: -5.5, y: 8.25, w: -4, h: 7.75 }");
    }
}

TEST_SUITE("Salix::math::RectBatch6247") {
    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch6247 generic integer rectangle constructor truncates mixed floating inputs") {
        const Salix::RectI rect(6.9, -2.9f, 4.7, -7.9f);
        CHECK(rect == Salix::RectI(6, -2, 4, -7));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Each numeric x/y/w/h constructor input is static_cast independently to the destination scalar specialization.
    TEST_CASE("batch6247 generic float rectangle constructor converts mixed integer and double inputs") {
        const Salix::RectF rect(6, -2.5, 4, 7.25);
        CHECK(rect.x == doctest::Approx(6.0f));
        CHECK(rect.y == doctest::Approx(-2.5f));
        CHECK(rect.w == doctest::Approx(4.0f));
        CHECK(rect.h == doctest::Approx(7.25f));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Moderate binary fractions and dyadic values survive float/double conversion exactly when representable; no decimal-rounding policy is applied.
    TEST_CASE("batch6247 double to float converting constructor preserves ordinary finite values") {
        const Salix::RectD source(-6.25, 2.5, -4.75, 7.125);
        const Salix::RectF converted(source);
        CHECK(converted.x == doctest::Approx(-6.25f));
        CHECK(converted.y == doctest::Approx(2.5f));
        CHECK(converted.w == doctest::Approx(-4.75f));
        CHECK(converted.h == doctest::Approx(7.125f));
    }

    // QA-006 teaching: Explicit scalar precision conversion — Binary-power fractions that fit both float and double retain exact values on a componentwise Rect_<T> cast; no Cereal serialization is involved.
    TEST_CASE("batch6247 float to double converting constructor preserves exact binary fractions") {
        const Salix::RectF source(-6.25f, 2.5f, -4.75f, 7.125f);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(-6.25, 2.5, -4.75, 7.125));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch6247 equality rejects x only difference") {
        const Salix::RectI base(6, 2, 4, 7);
        CHECK(base != Salix::RectI(5, 2, 4, 7));
        CHECK_FALSE(base == Salix::RectI(5, 2, 4, 7));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch6247 equality rejects y only difference") {
        const Salix::RectI base(6, 2, 4, 7);
        CHECK(base != Salix::RectI(6, 3, 4, 7));
        CHECK_FALSE(base == Salix::RectI(6, 3, 4, 7));
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch6247 assignment replaces all components independently") {
        Salix::RectF target(1.0f, 2.0f, 3.0f, 4.0f);
        const Salix::RectF source(-6.0f, 2.0f, -4.0f, 7.0f);
        target = source;
        CHECK(target == source);
        CHECK(target == Salix::RectF(-6.0f, 2.0f, -4.0f, 7.0f));
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch6247 JSON roundtrip preserves floating signed components") {
        const Salix::RectF original(-6.247f, 2.0f, -4.7f, 0.25f);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectF restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Four-field Cereal value archive — Signed/fractional representable x/y/w/h values must survive the intended archive type without being coerced to unsigned geometry.
    TEST_CASE("batch6247 JSON roundtrip preserves double zero extents") {
        const Salix::RectD original(-6.25, 2.5, 0.0, 0.0);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::RectD restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch6247 ostream formats integer rectangle with signed components") {
        const Salix::RectI rect(-62, 47, -6, 247);
        std::stringstream stream;
        stream << rect;
        CHECK(stream.str() == "{ x: -62, y: 47, w: -6, h: 247 }");
    }
}

TEST_SUITE("Salix::math::RectBatch6847") {
    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch6847 default aliases all begin with zero components") {
        const Salix::RectI integer_rect{};
        const Salix::RectF float_rect{};
        const Salix::RectD double_rect{};
        CHECK(integer_rect == Salix::RectI(0, 0, 0, 0));
        CHECK(float_rect == Salix::RectF(0.0f, 0.0f, 0.0f, 0.0f));
        CHECK(double_rect == Salix::RectD(0.0, 0.0, 0.0, 0.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch6847 mixed constructor conversion truncates negative float toward zero") {
        const Salix::RectI rect(-6.9f, 8.9f, -4.9f, 7.9f);
        CHECK(rect == Salix::RectI(-6, 8, -4, 7));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — Representable integral coordinates and extents convert componentwise into the destination arithmetic type without shape normalization.
    TEST_CASE("batch6847 integer to double conversion preserves all exact components") {
        const Salix::RectI source(-68, 47, -6, 847);
        const Salix::RectD converted(source);
        CHECK(converted == Salix::RectD(-68.0, 47.0, -6.0, 847.0));
    }

    // QA-006 teaching: Typed arithmetic and explicit conversion — static_cast<int> truncates each signed fractional member independently toward zero; negative input is not floor-rounded.
    TEST_CASE("batch6847 double to integer conversion truncates every fractional component") {
        const Salix::RectD source(-6.75, 8.25, -4.99, 7.01);
        const Salix::RectI converted(source);
        CHECK(converted == Salix::RectI(-6, 8, -4, 7));
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch6847 inequality detects width only difference") {
        const Salix::RectI first(1, 2, 3, 4);
        const Salix::RectI second(1, 2, 9, 4);
        CHECK(first != second);
        CHECK_FALSE(first == second);
    }

    // QA-006 teaching: Strict four-component equality — operator== requires exact equality of x, y, w and h; a change in even one axis/extent makes != true.
    TEST_CASE("batch6847 inequality detects height only difference") {
        const Salix::RectI first(1, 2, 3, 4);
        const Salix::RectI second(1, 2, 3, 9);
        CHECK(first != second);
        CHECK_FALSE(first == second);
    }

    // QA-006 teaching: Independent value-copy semantics — Copy/assignment/move of a Rect_<T> transports four scalar members; later mutation cannot alias another object's storage.
    TEST_CASE("batch6847 copy construction owns independent component storage") {
        Salix::RectF source(-6.0f, 8.0f, -4.0f, 7.0f);
        Salix::RectF copy(source);
        copy.x = 99.0f;
        copy.h = -99.0f;
        CHECK(source == Salix::RectF(-6.0f, 8.0f, -4.0f, 7.0f));
    }

    // QA-006 teaching: Independent value-copy semantics — Assigning a rectangle to itself preserves all four fields, not a partially mutated tuple.
    TEST_CASE("batch6847 self assignment preserves double precision components") {
        Salix::RectD rect(-6.847, 8.476, -4.25, 7.125);
        rect = rect;
        CHECK(rect == Salix::RectD(-6.847, 8.476, -4.25, 7.125));
    }

    // QA-006 teaching: Four-field Cereal value archive — Loading into an existing rectangle must replace all four prior field values rather than retaining stale destination width/height.
    TEST_CASE("batch6847 JSON roundtrip replaces all destination float components") {
        const Salix::RectF source(-6.847f, 8.476f, -4.25f, 7.125f);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::RectF restored(9.0f, 9.0f, 9.0f, 9.0f);
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == source);
    }

    // QA-006 teaching: Canonical ostream debugging format — operator<< emits `{ x: ..., y: ..., w: ..., h: ... }` in order, preserving signed component text rather than calculating area or clipping.
    TEST_CASE("batch6847 ostream preserves signed double component order") {
        const Salix::RectD rect(-6.5, 8.25, -4.0, 7.75);
        std::stringstream stream;
        stream << rect;
        CHECK(stream.str() == "{ x: -6.5, y: 8.25, w: -4, h: 7.75 }");
    }
}
