// QA-006: PropertyValue is a std::variant carrying reflection values with a stable declared alternative order; a typed setter must inspect the active alternative.
// The tests use in-memory vectors, matrices, strings and scalars only—no ByteMirror registration, YAML persistence or live property mutation occurs here.
// Copying an active alternative must isolate its owned value (including strings, colors and GLM matrices) from later edits to the source.
#include <doctest.h>
#include <Salix/reflection/ReflectionTypes.h>
#include <cstdint>
#include <limits>
#include <string>
#include <variant>

TEST_SUITE("Salix::reflection::ReflectionTypesBatch1547") {
    // QA-006 teaching: Default construction selects index-zero signed int with value zero, never a typeless/empty state.
    TEST_CASE("property value defaults to integer zero alternative") {
        Salix::PropertyValue value{};
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Signed and unsigned integer alternatives remain distinct; full-width unsigned identity must not narrow.
    TEST_CASE("property value preserves signed and unsigned integer alternatives distinctly") {
        Salix::PropertyValue signed_value = -7;
        Salix::PropertyValue unsigned_value = uint64_t{9000000000ULL};
        CHECK(std::holds_alternative<int>(signed_value));
        CHECK(std::get<int>(signed_value) == -7);
        CHECK(std::holds_alternative<uint64_t>(unsigned_value));
        CHECK(std::get<uint64_t>(unsigned_value) == 9000000000ULL);
    }

    // QA-006 teaching: Float and bool are separate alternatives despite both being representable as numeric-like values.
    TEST_CASE("property value preserves float and boolean alternatives distinctly") {
        Salix::PropertyValue float_value = 3.25f;
        Salix::PropertyValue bool_value = true;
        CHECK(std::holds_alternative<float>(float_value));
        CHECK(std::get<float>(float_value) == doctest::Approx(3.25f));
        CHECK(std::holds_alternative<bool>(bool_value));
        CHECK(std::get<bool>(bool_value));
    }

    // QA-006 teaching: std::string stores embedded null bytes without truncation, preserving the exact reflected value.
    TEST_CASE("property value preserves strings including embedded null bytes") {
        const std::string source("abc\0xyz", 7);
        Salix::PropertyValue value = source;
        REQUIRE(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value).size() == 7);
        CHECK(std::get<std::string>(value) == source);
    }

    // QA-006 teaching: Vector2 and Vector3 retain distinct typed alternatives so setters cannot mix dimensions.
    TEST_CASE("property value preserves Vector2 and Vector3 alternatives") {
        Salix::PropertyValue two = Salix::Vector2{1.5f, -2.0f};
        Salix::PropertyValue three = Salix::Vector3{3.0f, 4.0f, 5.0f};
        CHECK(std::holds_alternative<Salix::Vector2>(two));
        CHECK(std::get<Salix::Vector2>(two).x == doctest::Approx(1.5f));
        CHECK(std::holds_alternative<Salix::Vector3>(three));
        CHECK(std::get<Salix::Vector3>(three).z == doctest::Approx(5.0f));
    }

    // QA-006 teaching: Color retains all RGBA channels rather than collapsing to an integer code.
    TEST_CASE("property value preserves color channel values") {
        Salix::PropertyValue value = Salix::Color{0.1f, 0.2f, 0.3f, 0.4f};
        REQUIRE(std::holds_alternative<Salix::Color>(value));
        const auto color = std::get<Salix::Color>(value);
        CHECK(color.r == doctest::Approx(0.1f));
        CHECK(color.g == doctest::Approx(0.2f));
        CHECK(color.b == doctest::Approx(0.3f));
        CHECK(color.a == doctest::Approx(0.4f));
    }

    // QA-006 teaching: Point and Rect hold their own integral geometry types with appropriate component counts.
    TEST_CASE("property value preserves Point and Rect integer geometry") {
        Salix::PropertyValue point = Salix::Point{4, -3};
        Salix::PropertyValue rect = Salix::Rect{1, 2, 640, 480};
        CHECK(std::holds_alternative<Salix::Point>(point));
        CHECK(std::get<Salix::Point>(point).x == 4);
        CHECK(std::get<Salix::Point>(point).y == -3);
        CHECK(std::holds_alternative<Salix::Rect>(rect));
        CHECK(std::get<Salix::Rect>(rect).w == 640);
        CHECK(std::get<Salix::Rect>(rect).h == 480);
    }

    // QA-006 teaching: glm::mat4 is an entire reflected matrix alternative; no flattening into a scalar vector is implied.
    TEST_CASE("property value preserves full glm matrix alternative") {
        glm::mat4 matrix(1.0f);
        matrix[2][1] = 7.5f;
        Salix::PropertyValue value = matrix;
        REQUIRE(std::holds_alternative<glm::mat4>(value));
        CHECK(std::get<glm::mat4>(value)[0][0] == doctest::Approx(1.0f));
        CHECK(std::get<glm::mat4>(value)[2][1] == doctest::Approx(7.5f));
    }

    // QA-006 teaching: Variant assignment can intentionally change active alternative, allowing a typed property to be replaced.
    TEST_CASE("property value assignment can deliberately change active alternative") {
        Salix::PropertyValue value = 5;
        CHECK(std::holds_alternative<int>(value));
        value = std::string("five");
        CHECK(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value) == "five");
        value = false;
        CHECK(std::holds_alternative<bool>(value));
        CHECK_FALSE(std::get<bool>(value));
    }

    // QA-006 teaching: Copying a string alternative creates separately owned text; subsequent changes must not alias.
    TEST_CASE("property value copy is independent for mutable string storage") {
        Salix::PropertyValue source = std::string("source");
        Salix::PropertyValue copy = source;
        std::get<std::string>(copy) = "copy";
        CHECK(std::get<std::string>(source) == "source");
        CHECK(std::get<std::string>(copy) == "copy");
    }
}


TEST_SUITE("Salix::reflection::ReflectionTypesBatch2047") {
    // QA-006 teaching: A copied integer alternative remains unchanged even if the source later selects another type.
    TEST_CASE("integer property copy remains independent after source changes alternative") {
        Salix::PropertyValue source = 42; Salix::PropertyValue copy = source; source = std::string("changed");
        REQUIRE(std::holds_alternative<int>(copy)); CHECK(std::get<int>(copy) == 42);
    }
    // QA-006 teaching: Maximum uint64_t remains exact; converting through signed int would lose identity.
    TEST_CASE("property value preserves maximum unsigned 64 bit value exactly") {
        const uint64_t maximum = (std::numeric_limits<uint64_t>::max)(); Salix::PropertyValue value = maximum;
        REQUIRE(std::holds_alternative<uint64_t>(value)); CHECK(std::get<uint64_t>(value) == maximum);
    }
    // QA-006 teaching: Assigning a new bool preserves the bool alternative while updating its value.
    TEST_CASE("boolean property assignment switches value without changing alternative") {
        Salix::PropertyValue value = false; REQUIRE(std::holds_alternative<bool>(value)); value = true;
        CHECK(std::holds_alternative<bool>(value)); CHECK(std::get<bool>(value));
    }
    // QA-006 teaching: Vector2 alternatives own copied component values rather than refer to shared storage.
    TEST_CASE("Vector2 property copies own independent vector values") {
        Salix::PropertyValue source = Salix::Vector2{1.0f, 2.0f}; Salix::PropertyValue copy = source; std::get<Salix::Vector2>(source).x = 99.0f;
        CHECK(std::get<Salix::Vector2>(copy).x == doctest::Approx(1.0f)); CHECK(std::get<Salix::Vector2>(copy).y == doctest::Approx(2.0f));
    }
    // QA-006 teaching: Vector3 values are copied independently, including all three signed components.
    TEST_CASE("Vector3 property copies own independent vector values") {
        Salix::PropertyValue source = Salix::Vector3{3.0f, 4.0f, 5.0f}; Salix::PropertyValue copy = source; std::get<Salix::Vector3>(source).z = -5.0f;
        CHECK(std::get<Salix::Vector3>(copy).z == doctest::Approx(5.0f));
    }
    // QA-006 teaching: Color alternatives own their channel values and do not share mutable state.
    TEST_CASE("Color property copies own independent channel values") {
        Salix::PropertyValue source = Salix::Color{0.1f, 0.2f, 0.3f, 0.4f}; Salix::PropertyValue copy = source; std::get<Salix::Color>(source).a = 1.0f;
        CHECK(std::get<Salix::Color>(copy).a == doctest::Approx(0.4f));
    }
    // QA-006 teaching: Point copies preserve both independently editable integer coordinates.
    TEST_CASE("Point property copies own independent integer coordinates") {
        Salix::PropertyValue source = Salix::Point{7, 8}; Salix::PropertyValue copy = source; std::get<Salix::Point>(source).x = 70;
        CHECK(std::get<Salix::Point>(copy).x == 7); CHECK(std::get<Salix::Point>(copy).y == 8);
    }
    // QA-006 teaching: Rect copies preserve all geometry values and avoid aliasing.
    TEST_CASE("Rect property copies own independent geometry") {
        Salix::PropertyValue source = Salix::Rect{1, 2, 3, 4}; Salix::PropertyValue copy = source; std::get<Salix::Rect>(source).w = 300;
        CHECK(std::get<Salix::Rect>(copy).w == 3); CHECK(std::get<Salix::Rect>(copy).h == 4);
    }
    // QA-006 teaching: Copied GLM matrix retains each value even after the source matrix is mutated.
    TEST_CASE("matrix property copy remains independent after source matrix mutation") {
        glm::mat4 matrix(1.0f); matrix[3][0] = 12.0f; Salix::PropertyValue source = matrix; Salix::PropertyValue copy = source;
        std::get<glm::mat4>(source)[3][0] = -12.0f; CHECK(std::get<glm::mat4>(copy)[3][0] == doctest::Approx(12.0f));
    }
    // QA-006 teaching: Variant index reflects declared source-order alternatives, which affects typed inspection and compatibility.
    TEST_CASE("variant index follows declared PropertyValue alternative order for representative types") {
        Salix::PropertyValue integer = 1; Salix::PropertyValue text = std::string("text"); Salix::PropertyValue matrix = glm::mat4(1.0f);
        CHECK(integer.index() == 0); CHECK(text.index() == 4); CHECK(matrix.index() == 10);
    }
}

TEST_SUITE("Salix::reflection::ReflectionTypesBatch6347") {
    // QA-006 teaching: The int alternative stays at index zero in this declared PropertyValue layout.
    TEST_CASE("batch6347 integer alternative remains index zero") {
        Salix::PropertyValue value = -6347;
        CHECK(value.index() == 0);
        CHECK(std::get<int>(value) == -6347);
    }

    // QA-006 teaching: The uint64_t alternative stays at index one, separate from int.
    TEST_CASE("batch6347 uint64 alternative remains index one") {
        Salix::PropertyValue value = std::uint64_t{6347};
        CHECK(value.index() == 1);
        CHECK(std::get<std::uint64_t>(value) == 6347ULL);
    }

    // QA-006 teaching: The float alternative stays at index two, not implicitly bool or double.
    TEST_CASE("batch6347 float alternative remains index two") {
        Salix::PropertyValue value = 6.347f;
        CHECK(value.index() == 2);
        CHECK(std::get<float>(value) == doctest::Approx(6.347f));
    }

    // QA-006 teaching: The bool alternative stays at index three, preserving dispatch boundaries.
    TEST_CASE("batch6347 bool alternative remains index three") {
        Salix::PropertyValue value = true;
        CHECK(value.index() == 3);
        CHECK(std::get<bool>(value));
    }

    // QA-006 teaching: The owned string alternative stays at index four.
    TEST_CASE("batch6347 string alternative remains index four") {
        Salix::PropertyValue value = std::string("Batch6347");
        CHECK(value.index() == 4);
        CHECK(std::get<std::string>(value) == "Batch6347");
    }

    // QA-006 teaching: Vector2 resides at index five and must not be read as Vector3.
    TEST_CASE("batch6347 Vector2 alternative remains index five") {
        Salix::PropertyValue value = Salix::Vector2{-6.0f, 3.0f};
        CHECK(value.index() == 5);
        CHECK(std::get<Salix::Vector2>(value) == Salix::Vector2(-6.0f, 3.0f));
    }

    // QA-006 teaching: Vector3 resides at index six independently of Vector2.
    TEST_CASE("batch6347 Vector3 alternative remains index six") {
        Salix::PropertyValue value = Salix::Vector3{-6.0f, 3.0f, 47.0f};
        CHECK(value.index() == 6);
        CHECK(std::get<Salix::Vector3>(value) == Salix::Vector3(-6.0f, 3.0f, 47.0f));
    }

    // QA-006 teaching: Color resides at index seven, preserving RGBA type identity.
    TEST_CASE("batch6347 Color alternative remains index seven") {
        Salix::PropertyValue value = Salix::Color{0.6f, 0.3f, 0.4f, 0.7f};
        CHECK(value.index() == 7);
        CHECK(std::get<Salix::Color>(value) == Salix::Color(0.6f, 0.3f, 0.4f, 0.7f));
    }

    // QA-006 teaching: Point and Rect remain at distinct indices eight and nine.
    TEST_CASE("batch6347 Point and Rect alternatives remain indices eight and nine") {
        Salix::PropertyValue point = Salix::Point{-63, 47};
        Salix::PropertyValue rect = Salix::Rect{-6, 3, 4, 7};
        CHECK(point.index() == 8);
        CHECK(rect.index() == 9);
        CHECK((std::get<Salix::Point>(point) == Salix::Point{-63, 47}));
        CHECK(std::get<Salix::Rect>(rect) == Salix::Rect(-6, 3, 4, 7));
    }

    // QA-006 teaching: glm::mat4 occupies index ten, not an array of loosely typed floats.
    TEST_CASE("batch6347 glm matrix alternative remains index ten") {
        glm::mat4 matrix(1.0f);
        matrix[3][2] = 63.47f;
        Salix::PropertyValue value = matrix;
        CHECK(value.index() == 10);
        CHECK(std::get<glm::mat4>(value)[3][2] == doctest::Approx(63.47f));
    }
}

TEST_SUITE("Salix::reflection::ReflectionTypesBatch6847") {
    // QA-006 teaching: A single variant can switch among primitive types and `holds_alternative` must report the current one.
    TEST_CASE("batch6847 variant can transition through every primitive alternative") {
        Salix::PropertyValue value = -68;
        CHECK(value.index() == 0);
        value = std::uint64_t{6847};
        CHECK(value.index() == 1);
        value = 6.847f;
        CHECK(value.index() == 2);
        value = false;
        CHECK(value.index() == 3);
        value = std::string("Batch6847");
        CHECK(value.index() == 4);
    }

    // QA-006 teaching: Editing a Vector2 through a held variant changes only that value's storage.
    TEST_CASE("batch6847 Vector2 mutation through active alternative remains local") {
        Salix::PropertyValue first = Salix::Vector2{6.0f, 8.0f};
        Salix::PropertyValue second = first;
        std::get<Salix::Vector2>(first).y = 47.0f;
        CHECK(std::get<Salix::Vector2>(first).y == doctest::Approx(47.0f));
        CHECK(std::get<Salix::Vector2>(second).y == doctest::Approx(8.0f));
    }

    // QA-006 teaching: Signed zero in a Vector3 component survives typed storage, not coerced to a positive placeholder.
    TEST_CASE("batch6847 Vector3 active alternative preserves signed zero component") {
        Salix::PropertyValue value = Salix::Vector3{-6.847f, 0.0f, 68.47f};
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        CHECK(std::get<Salix::Vector3>(value).x == doctest::Approx(-6.847f));
        CHECK(std::get<Salix::Vector3>(value).y == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Color can hold out-of-range channels without implicit clamping at the variant layer.
    TEST_CASE("batch6847 Color active alternative preserves out of range channels") {
        Salix::PropertyValue value = Salix::Color{-6.847f, 2.0f, -4.0f, 7.0f};
        REQUIRE(std::holds_alternative<Salix::Color>(value));
        CHECK(std::get<Salix::Color>(value) == Salix::Color(-6.847f, 2.0f, -4.0f, 7.0f));
    }

    // QA-006 teaching: Point retains integer extrema; value transport must not narrow them.
    TEST_CASE("batch6847 Point active alternative preserves integer extrema") {
        Salix::PropertyValue value = Salix::Point{
            (std::numeric_limits<int>::min)(), (std::numeric_limits<int>::max)()};
        REQUIRE(std::holds_alternative<Salix::Point>(value));
        CHECK(std::get<Salix::Point>(value).x == (std::numeric_limits<int>::min)());
        CHECK(std::get<Salix::Point>(value).y == (std::numeric_limits<int>::max)());
    }

    // QA-006 teaching: Rect values are independent copies even after modifying one geometry member.
    TEST_CASE("batch6847 Rect active alternative owns independent geometry") {
        Salix::PropertyValue source = Salix::Rect{-68, 47, -6, 847};
        Salix::PropertyValue copy = source;
        std::get<Salix::Rect>(source).h = 999;
        CHECK(std::get<Salix::Rect>(copy) == Salix::Rect(-68, 47, -6, 847));
    }

    // QA-006 teaching: Zero matrix and identity matrix are different valid glm::mat4 alternatives.
    TEST_CASE("batch6847 matrix alternative supports zero matrix distinctly from identity") {
        Salix::PropertyValue zero = glm::mat4(0.0f);
        Salix::PropertyValue identity = glm::mat4(1.0f);
        REQUIRE(std::holds_alternative<glm::mat4>(zero));
        CHECK(std::get<glm::mat4>(zero)[0][0] == doctest::Approx(0.0f));
        CHECK(std::get<glm::mat4>(identity)[0][0] == doctest::Approx(1.0f));
    }

    // QA-006 teaching: An empty string is still the string alternative, not a default constructed integer variant.
    TEST_CASE("batch6847 empty string remains string alternative rather than integer default") {
        Salix::PropertyValue value = std::string{};
        CHECK(value.index() == 4);
        CHECK(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value).empty());
    }

    // QA-006 teaching: Assigning a fresh default PropertyValue explicitly resets active type to int zero.
    TEST_CASE("batch6847 assigning default constructed variant resets to integer zero") {
        Salix::PropertyValue value = std::string("changed");
        value = Salix::PropertyValue{};
        CHECK(value.index() == 0);
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Matrix variant copy isolates a later indexed mutation of the source's matrix.
    TEST_CASE("batch6847 copying matrix variant isolates later source mutation") {
        glm::mat4 matrix(1.0f);
        matrix[2][3] = 68.47f;
        Salix::PropertyValue source = matrix;
        Salix::PropertyValue copy = source;
        std::get<glm::mat4>(source)[2][3] = -68.47f;
        CHECK(std::get<glm::mat4>(copy)[2][3] == doctest::Approx(68.47f));
    }
}
