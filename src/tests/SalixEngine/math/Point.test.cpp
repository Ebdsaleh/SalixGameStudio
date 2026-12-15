// QA-006: Point is a small owned pair of signed integer coordinates with value equality, stream formatting, and Cereal JSON/binary roundtrips.
// The archive fixtures use std::stringstream only; they do not validate filesystem writes, real display pixels or floating point geometry.
// Negative values and integer extrema must remain exact, while copies, aggregate binding and vector archives preserve independent storage and insertion order.
// =================================================================================
// Filename:    src/Tests/SalixEngine/math/Point.test.cpp
// Description: Contains unit tests for the Point functions.
// ================================================================================= 

#include <doctest.h>
#include <Salix/math/Point.h>
#include <sstream>
#include <cereal/archives/json.hpp>


TEST_SUITE("Salix::math::Point") {
    // QA-006 teaching: Construction stores X/Y exactly and zero-defaults both coordinates; equality compares the complete pair rather than object identity.
    TEST_CASE("constructors and equality operators") {
        // ARRANGE
        Salix::Point p1{10, 20};
        Salix::Point p2{10, 20};
        Salix::Point p3{-5, 15};
        Salix::Point p_default;

        // ASSERT
        CHECK(p1.x == 10);
        CHECK(p1.y == 20);
        
        CHECK(p_default.x == 0);
        CHECK(p_default.y == 0);

        CHECK(p1 == p2);
        CHECK(p1 != p3);
    }
    // QA-006 teaching: ostream renders the stable labelled x/y representation for readable debugging without hidden coordinate transformation.
    TEST_CASE("can handle '<<' ostream correctly") {
        // ARRANGE
        Salix::Point p1 = {10, 20};
        std::stringstream ss;
        
        // ACT
        ss << p1;
        
        // ASSERT
        CHECK( ss.str() == "{ x: 10, y: 20 }");
    }
    // QA-006 teaching: Cereal JSON roundtrip must restore both integer axes exactly rather than reconstructing one from the other.
    TEST_CASE("can be serialized and deserialized correctly") {
        // ARRANGE
        Salix::Point original_point = {10, 20};
        std::stringstream ss;
        // ACT: serialization
        {
            cereal::JSONOutputArchive output_archive(ss);
            output_archive(original_point);
        }

        // ACT: deserialization
        Salix::Point loaded_point;
        {
            cereal::JSONInputArchive input_archive(ss);
            input_archive(loaded_point);
        }
        // ASSERT: loaded_rect will be equal to the original_rect.
        CHECK(loaded_point.x == original_point.x);
        CHECK(loaded_point.y == original_point.y);
    }
}

// Signed coordinate, value-semantics and archive compatibility cases.
#include <cereal/archives/binary.hpp>
#include <type_traits>
#include <utility>

TEST_SUITE("Salix::math::PointExtended") {
    // QA-006 teaching: Negative coordinates remain signed data; equality cannot silently take absolute values.
    TEST_CASE("point negative coordinates preserve their signs across equality") {
        Salix::Point a{-7, -11}, b{-7, -11}, c{7, -11};
        CHECK(a == b);
        CHECK(a != c);
        CHECK(b != c);
    }

    // QA-006 teaching: Changing only X must make points unequal without changing Y.
    TEST_CASE("point changing only X breaks equality without changing Y") {
        Salix::Point a{2, 5}, b = a;
        b.x = -9;
        CHECK(a != b);
        CHECK(a.y == b.y);
        CHECK(b.x == -9);
    }

    // QA-006 teaching: Changing only Y must independently affect value equality while X remains untouched.
    TEST_CASE("point changing only Y breaks equality without changing X") {
        Salix::Point a{2, 5}, b = a;
        b.y = 15;
        CHECK(a != b);
        CHECK(a.x == b.x);
        CHECK(b.y == 15);
    }

    // QA-006 teaching: Copy construction owns its own coordinate values, so later edits to one point cannot alias another.
    TEST_CASE("point copy construction produces independent coordinate storage") {
        Salix::Point original{-13, 24};
        Salix::Point copy(original);
        copy.x = 123;
        CHECK(copy != original);
        CHECK(original.x == -13);
        CHECK(original.y == 24);
    }

    // QA-006 teaching: Copy assignment replaces both destination axes but cannot mutate source coordinates.
    TEST_CASE("point copy assignment replaces both coordinates but keeps source intact") {
        Salix::Point original{9, -8}, target{-4, 3};
        target = original;
        CHECK(target == original);
        target.y = 42;
        CHECK(original.y == -8);
        CHECK(target.x == 9);
    }

    // QA-006 teaching: Two separately constructed default points both equal the origin without shared storage.
    TEST_CASE("point default points compare equal regardless of separate construction") {
        const Salix::Point a{}, b{};
        CHECK(a == b);
        CHECK_FALSE(a != b);
        CHECK(a.x == 0);
        CHECK(b.y == 0);
    }

    // QA-006 teaching: Stream formatting includes negative signs, exact labels and stable spacing.
    TEST_CASE("point stream formatting includes signed coordinates and no extra spaces") {
        std::ostringstream out;
        out << Salix::Point{-5, 17};
        CHECK(out.str() == "{ x: -5, y: 17 }");
    }

    // QA-006 teaching: JSON archive retains large signed positive and negative axes without narrowing.
    TEST_CASE("point JSON archive retains large positive and negative coordinates") {
        Salix::Point original{1234567, -7654321};
        std::stringstream buffer;
        { cereal::JSONOutputArchive out(buffer); out(original); }
        Salix::Point loaded;
        { cereal::JSONInputArchive in(buffer); in(loaded); }
        CHECK(loaded == original);
    }

    // QA-006 teaching: Binary archive preserves negative-quadrant coordinates as signed integers.
    TEST_CASE("point binary archive keeps coordinates for negative quadrant") {
        Salix::Point original{-256, -1024};
        std::stringstream bytes;
        { cereal::BinaryOutputArchive out(bytes); out(original); }
        Salix::Point restored;
        { cereal::BinaryInputArchive in(bytes); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: Deserializing into an already populated point overwrites both old axis values.
    TEST_CASE("point archive decoding replaces both prepopulated fields") {
        Salix::Point source{0, -99};
        std::stringstream buffer;
        { cereal::JSONOutputArchive out(buffer); out(source); }
        Salix::Point destination{555, 777};
        { cereal::JSONInputArchive in(buffer); in(destination); }
        CHECK(destination.x == 0);
        CHECK(destination.y == -99);
    }
}

// Persistence, identity and lifecycle invariants.
#include <limits>
#include <vector>
#include <cereal/types/vector.hpp>
TEST_SUITE("Salix::math::PointBatch647") {
    // QA-006 teaching: Minimum and maximum signed integer endpoints must survive JSON serialization losslessly.
    TEST_CASE("signed minimum and maximum coordinates serialize through JSON losslessly") {
        Salix::Point original{std::numeric_limits<int>::min(),std::numeric_limits<int>::max()};
        std::stringstream data;{cereal::JSONOutputArchive out(data);out(original);}
        Salix::Point restored;{cereal::JSONInputArchive in(data);in(restored);}
        CHECK(restored==original);
    }

    // QA-006 teaching: Binary archive must transport signed int extrema without wrapping.
    TEST_CASE("binary encoding retains the signed integer extrema") {
        Salix::Point original{std::numeric_limits<int>::max(),std::numeric_limits<int>::min()};
        std::stringstream data;{cereal::BinaryOutputArchive out(data);out(original);}
        Salix::Point restored;{cereal::BinaryInputArchive in(data);in(restored);}
        CHECK(restored==original);
    }

    // QA-006 teaching: Equality remains reflexive and symmetric even for points with negative axes.
    TEST_CASE("Point equality is reflexive and symmetric for negative values") {
        Salix::Point a{-14,27},b{-14,27};
        CHECK(a==a);CHECK(a==b);CHECK(b==a);
        CHECK_FALSE(a!=b);
    }

    // QA-006 teaching: Editing a copied coordinate cannot propagate back into source storage.
    TEST_CASE("copying coordinates and then editing one cannot modify the original") {
        Salix::Point original{-200,300};
        Salix::Point copied=original;copied.x=25;copied.y=-35;
        CHECK(original.x==-200);
        CHECK(original.y==300);
        CHECK(copied!=original);
    }

    // QA-006 teaching: Assigning a new complete pair replaces both existing components together.
    TEST_CASE("assignment replaces both components of an existing point") {
        const Salix::Point desired{0,-88};
        Salix::Point target{123,777};
        target=desired;
        CHECK(target==desired);
        CHECK(target.x==0);
        CHECK(target.y==-88);
    }

    // QA-006 teaching: ostream prints negative X and zero Y without stripping the minus sign.
    TEST_CASE("stream output preserves a negative X and zero Y") {
        std::ostringstream out;out<<Salix::Point{-55,0};
        CHECK(out.str()=="{ x: -55, y: 0 }");
    }

    // QA-006 teaching: Maximum representable positive X is printed without truncation.
    TEST_CASE("stream output preserves the largest representable positive X") {
        std::ostringstream out;out<<Salix::Point{std::numeric_limits<int>::max(),-1};
        CHECK(out.str().find(std::to_string(std::numeric_limits<int>::max()))!=std::string::npos);
        CHECK(out.str().find("y: -1")!=std::string::npos);
    }

    // QA-006 teaching: Cereal binary serializes a vector of Point values preserving ordered positions.
    TEST_CASE("a vector of points persists in the original order using binary archive") {
        std::vector<Salix::Point> points{{0,0},{7,-8},{-90,200}};
        std::stringstream data;{cereal::BinaryOutputArchive out(data);out(points);}
        std::vector<Salix::Point> loaded;{cereal::BinaryInputArchive in(data);in(loaded);}
        REQUIRE(loaded.size()==points.size());
        for(size_t i=0;i<points.size();++i)CHECK(loaded[i]==points[i]);
    }

    // QA-006 teaching: JSON vector archive preserves signed point order, not sorting by X or Y.
    TEST_CASE("a vector of signed points persists in the original order using JSON") {
        std::vector<Salix::Point> points{{-3,-2},{0,1},{500,-1000}};
        std::stringstream data;{cereal::JSONOutputArchive out(data);out(points);}
        std::vector<Salix::Point> loaded;{cereal::JSONInputArchive in(data);in(loaded);}
        REQUIRE(loaded.size()==points.size());
        for(size_t i=0;i<points.size();++i)CHECK(loaded[i]==points[i]);
    }

    // QA-006 teaching: Loading JSON into a different point must leave the source instance unchanged.
    TEST_CASE("loading JSON overwrites both fields but does not modify the source Point") {
        Salix::Point source{-7,0},destination{50,99};
        std::stringstream data;{cereal::JSONOutputArchive out(data);out(source);}
        {cereal::JSONInputArchive in(data);in(destination);}
        CHECK(destination==source);
        CHECK(source.x==-7);
        CHECK(source.y==0);
    }
}

// Deterministic geometry and persistence boundary scenarios.
TEST_SUITE("Salix::Batch747::PointBatch747") {
    // QA-006 teaching: JSON serialization exposes named x/y axes for stable and readable wire representation.
    TEST_CASE("point JSON uses explicit named axes instead of positional-only fields") {
        Salix::Point p{-25,128};std::stringstream ss;{cereal::JSONOutputArchive out(ss);out(p);}CHECK(ss.str().find("\"x\"")!=std::string::npos);CHECK(ss.str().find("\"y\"")!=std::string::npos);
    }

    // QA-006 teaching: Diagonal reflections are distinct positions, even if their coordinate magnitudes match.
    TEST_CASE("point equality distinguishes diagonal mirror coordinates") {
        const Salix::Point p{12,-12},q{-12,12};CHECK(p!=q);CHECK_FALSE(p==q);
    }

    // QA-006 teaching: Swapped X/Y must not compare equal just because component sums match.
    TEST_CASE("point equality distinguishes swapped coordinates even when the sum agrees") {
        const Salix::Point p{1,99},q{99,1};CHECK(p!=q);CHECK(p.x+p.y==q.x+q.y);
    }

    // QA-006 teaching: Setting one coordinate to zero in a copy leaves the source coordinate intact.
    TEST_CASE("point clearing one copied coordinate does not clear its independent source") {
        Salix::Point first{3,7},second=first;second.x=0;CHECK((first==Salix::Point{3,7}));CHECK((second==Salix::Point{0,7}));
    }

    // QA-006 teaching: Point self-assignment must preserve both signed axes.
    TEST_CASE("point self assignment preserves both axes of a signed location") {
        Salix::Point p{-256,32767};p=p;CHECK(p.x==-256);CHECK(p.y==32767);
    }

    // QA-006 teaching: Streaming multiple points consecutively must preserve each complete labelled representation.
    TEST_CASE("point output stream can concatenate two coordinates without corrupting formatting") {
        std::ostringstream out;out<<Salix::Point{1,-2}<<" | "<<Salix::Point{-3,4};CHECK(out.str()=="{ x: 1, y: -2 } | { x: -3, y: 4 }");
    }

    // QA-006 teaching: Consecutive JSON archive values must restore as separate positions in original order.
    TEST_CASE("point JSON consecutive archive values restore two separate positions") {
        Salix::Point a{-9,5},b{27,-4};std::stringstream ss;{cereal::JSONOutputArchive out(ss);out(a,b);}Salix::Point x,y;{cereal::JSONInputArchive in(ss);in(x,y);}CHECK(x==a);CHECK(y==b);
    }

    // QA-006 teaching: Consecutive binary archive values must likewise retain boundaries and per-point axes.
    TEST_CASE("point binary consecutive archive values restore two separate positions") {
        Salix::Point a{0,-300},b{-10,0};std::stringstream ss;{cereal::BinaryOutputArchive out(ss);out(a,b);}Salix::Point x,y;{cereal::BinaryInputArchive in(ss);in(x,y);}CHECK(x==a);CHECK(y==b);
    }

    // QA-006 teaching: JSON vector archive deliberately preserves equal duplicate coordinates rather than deduplicating.
    TEST_CASE("point vector JSON archive preserves repeated equal positions without deduplication") {
        std::vector<Salix::Point> source{Salix::Point{2,3},Salix::Point{2,3},Salix::Point{-1,8}};std::stringstream ss;{cereal::JSONOutputArchive out(ss);out(source);}std::vector<Salix::Point> loaded;{cereal::JSONInputArchive in(ss);in(loaded);}REQUIRE(loaded.size()==3);CHECK(loaded[0]==loaded[1]);CHECK(loaded[2]==source[2]);
    }

    // QA-006 teaching: Binary encoding of identical values is deterministic in the same archive format.
    TEST_CASE("point binary archive output remains deterministic for identical values") {
        Salix::Point source{42,-99};std::stringstream a,b;{cereal::BinaryOutputArchive out(a);out(source);}{cereal::BinaryOutputArchive out(b);out(source);}CHECK(a.str()==b.str());
    }
}

TEST_SUITE("Salix::math::PointClosure1747") {
    // QA-006 teaching: Aggregate and standard-layout traits permit simple coordinate data transport without hidden object ownership.
    TEST_CASE("batch1747 point remains an aggregate with standard layout") {
        CHECK((std::is_aggregate_v<Salix::Point>));
        CHECK((std::is_standard_layout_v<Salix::Point>));
    }

    // QA-006 teaching: Trivially copyable representation means copying a point does not own external resources.
    TEST_CASE("batch1747 point remains trivially copyable for lightweight coordinate transport") {
        CHECK((std::is_trivially_copyable_v<Salix::Point>));
    }

    // QA-006 teaching: Structured bindings expose the expected X and Y values as independently copied locals.
    TEST_CASE("batch1747 point structured binding exposes copied X and Y values") {
        const Salix::Point point{-12, 34};
        const auto [x, y] = point;
        CHECK(x == -12);
        CHECK(y == 34);
    }

    // QA-006 teaching: Equality must be transitive across three separate instances with equal axes.
    TEST_CASE("batch1747 point equality is transitive across three separately created values") {
        const Salix::Point a{-4, 9}, b{-4, 9}, c{-4, 9};
        CHECK(a == b);
        CHECK(b == c);
        CHECK(a == c);
    }

    // QA-006 teaching: Inequality is precisely the complement of equality even after mutating only one axis.
    TEST_CASE("batch1747 point inequality remains exact complement of equality after one axis mutation") {
        Salix::Point a{8, 13};
        Salix::Point b = a;
        CHECK(a == b);
        b.y += 1;
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Swapping two Point values exchanges complete X/Y pairs without mixing coordinates.
    TEST_CASE("batch1747 point swapping two values exchanges both coordinates atomically") {
        Salix::Point a{1, 2}, b{-3, -4};
        std::swap(a, b);
        CHECK((a == Salix::Point{-3, -4}));
        CHECK((b == Salix::Point{1, 2}));
    }

    // QA-006 teaching: ostream must represent signed integer extrema in the correct labelled order.
    TEST_CASE("batch1747 point stream prints signed integer extrema without losing labels") {
        std::ostringstream out;
        out << Salix::Point{std::numeric_limits<int>::min(), std::numeric_limits<int>::max()};
        CHECK(out.str().find("x: " + std::to_string(std::numeric_limits<int>::min())) != std::string::npos);
        CHECK(out.str().find("y: " + std::to_string(std::numeric_limits<int>::max())) != std::string::npos);
    }

    // QA-006 teaching: JSON load into a prepopulated destination replaces the old extrema and other data.
    TEST_CASE("batch1747 point JSON archive restores extrema into a prepopulated destination") {
        const Salix::Point source{std::numeric_limits<int>::max(), std::numeric_limits<int>::min()};
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Point target{7, 8};
        { cereal::JSONInputArchive in(stream); in(target); }
        CHECK(target == source);
    }

    // QA-006 teaching: Repeated binary encoding of the same coordinate pair produces stable bytes.
    TEST_CASE("batch1747 point binary archive is deterministic for identical coordinate values") {
        const Salix::Point source{-123456, 654321};
        std::stringstream first, second;
        { cereal::BinaryOutputArchive out(first); out(source); }
        { cereal::BinaryOutputArchive out(second); out(source); }
        CHECK(first.str() == second.str());
    }

    // QA-006 teaching: Self-assignment leaves a signed coordinate pair unchanged.
    TEST_CASE("batch1747 point self assignment retains both coordinate fields") {
        Salix::Point point{-17, 29};
        point = point;
        CHECK((point == Salix::Point{-17, 29}));
    }
}

TEST_SUITE("Salix::math::PointBatch6347") {
    // QA-006 teaching: Default Point still represents integer origin exactly.
    TEST_CASE("batch6347 default point remains origin") {
        const Salix::Point point{};
        CHECK(point.x == 0);
        CHECK(point.y == 0);
    }

    // QA-006 teaching: Explicitly signed coordinate values remain stored without normalization.
    TEST_CASE("batch6347 signed coordinates are stored verbatim") {
        const Salix::Point point{-63, 47};
        CHECK(point.x == -63);
        CHECK(point.y == 47);
    }

    // QA-006 teaching: Two points with matching negative components compare equal by value.
    TEST_CASE("batch6347 equality accepts identical negative coordinates") {
        const Salix::Point a{-6, -347};
        const Salix::Point b{-6, -347};
        CHECK(a == b);
        CHECK_FALSE(a != b);
    }

    // QA-006 teaching: An X-only difference must be detected even when Y matches.
    TEST_CASE("batch6347 inequality detects x only difference") {
        const Salix::Point a{6, 347};
        const Salix::Point b{7, 347};
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: A Y-only difference must be detected even when X matches.
    TEST_CASE("batch6347 inequality detects y only difference") {
        const Salix::Point a{6, 347};
        const Salix::Point b{6, 348};
        CHECK(a != b);
        CHECK_FALSE(a == b);
    }

    // QA-006 teaching: Copy construction retains independent coordinates after the source changes.
    TEST_CASE("batch6347 copy remains independent after source mutation") {
        Salix::Point source{-63, 47};
        const Salix::Point copy = source;
        source.x = 99;
        source.y = 100;
        CHECK((copy == Salix::Point{-63, 47}));
    }

    // QA-006 teaching: Assignment replaces both coordinates without carrying stale destination values.
    TEST_CASE("batch6347 assignment replaces both coordinates") {
        Salix::Point target{1, 2};
        const Salix::Point source{-63, 47};
        target = source;
        CHECK(target == source);
    }

    // QA-006 teaching: References to X and Y mutate only the selected axis, not both members.
    TEST_CASE("batch6347 retained coordinate references mutate only selected axis") {
        Salix::Point point{6, 347};
        int& x = point.x;
        x = -63;
        CHECK(point.x == -63);
        CHECK(point.y == 347);
    }

    // QA-006 teaching: JSON roundtrip preserves a signed pair without converting to unsigned text.
    TEST_CASE("batch6347 JSON archive roundtrip preserves signed point") {
        const Salix::Point original{-6347, 7436};
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::Point restored{};
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
    }

    // QA-006 teaching: ostream uses canonical labels and ordering for signed coordinates.
    TEST_CASE("batch6347 ostream preserves canonical field order for signed point") {
        const Salix::Point point{-63, 47};
        std::stringstream stream;
        stream << point;
        CHECK(stream.str() == "{ x: -63, y: 47 }");
    }
}

TEST_SUITE("Salix::math::PointBatch6847") {
    // QA-006 teaching: Two default-constructed points remain equal and zero valued.
    TEST_CASE("batch6847 default constructed points compare equal") {
        const Salix::Point first{};
        const Salix::Point second{};
        CHECK(first == second);
        CHECK_FALSE(first != second);
    }

    // QA-006 teaching: Min and max signed integer values can coexist in different axes without loss.
    TEST_CASE("batch6847 minimum and maximum coordinates remain independently representable") {
        const Salix::Point point{(std::numeric_limits<int>::min)(), (std::numeric_limits<int>::max)()};
        CHECK(point.x == (std::numeric_limits<int>::min)());
        CHECK(point.y == (std::numeric_limits<int>::max)());
    }

    // QA-006 teaching: Mutating X alone cannot rewrite Y.
    TEST_CASE("batch6847 changing x only preserves y exactly") {
        Salix::Point point{68, 47};
        point.x = -68;
        CHECK(point.x == -68);
        CHECK(point.y == 47);
    }

    // QA-006 teaching: Mutating Y alone cannot rewrite X.
    TEST_CASE("batch6847 changing y only preserves x exactly") {
        Salix::Point point{68, 47};
        point.y = -47;
        CHECK(point.x == 68);
        CHECK(point.y == -47);
    }

    // QA-006 teaching: Swapped coordinate pairs are distinct even if they represent same unordered set.
    TEST_CASE("batch6847 equality rejects simultaneous swapped coordinates") {
        const Salix::Point first{68, 47};
        const Salix::Point second{47, 68};
        CHECK(first != second);
    }

    // QA-006 teaching: Copy assignment and later destination edits cannot change source values.
    TEST_CASE("batch6847 copy assignment remains independent after destination mutation") {
        const Salix::Point source{-68, 47};
        Salix::Point destination{1, 2};
        destination = source;
        destination.x = 999;
        CHECK((source == Salix::Point{-68, 47}));
        CHECK((destination == Salix::Point{999, 47}));
    }

    // QA-006 teaching: Self-assignment preserves a point with mixed signed components.
    TEST_CASE("batch6847 self assignment preserves signed coordinates") {
        Salix::Point point{-6847, 7486};
        point = point;
        CHECK((point == Salix::Point{-6847, 7486}));
    }

    // QA-006 teaching: Canonical output contains zero and negative Y in correct field positions.
    TEST_CASE("batch6847 ostream handles zero and negative coordinates canonically") {
        std::stringstream stream;
        stream << Salix::Point{0, -6847};
        CHECK(stream.str() == "{ x: 0, y: -6847 }");
    }

    // QA-006 teaching: JSON load replaces an already populated destination with both archived axes.
    TEST_CASE("batch6847 JSON roundtrip replaces prepopulated destination") {
        const Salix::Point source{-6847, 7486};
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Point destination{99, 100};
        { cereal::JSONInputArchive in(stream); in(destination); }
        CHECK(destination == source);
    }

    // QA-006 teaching: Binary roundtrip preserves both signed coordinates bit-for-bit at the value layer.
    TEST_CASE("batch6847 binary roundtrip preserves signed coordinates exactly") {
        const Salix::Point source{-6847, 7486};
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::Point restored{};
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == source);
    }
}
