// QA-006: YamlConverters defines value-only yaml-cpp conversions for engine GUIDs, vectors, colors, geometry, GLM matrices and reflected PropertyValue alternatives.
// Structural decoders must fail on wrong map/sequence shapes without silently changing existing destination values; node comparison must distinguish nested content and sequence ordering.
// YAML::Node often aliases its underlying graph. deep_clone_yaml is the explicit independent-value operation; these in-memory tests do not verify authored Realm publication, Cereal or disk persistence.
#include <doctest.h>
#include <Salix/serialization/YamlConverters.h>
#include <yaml-cpp/yaml.h>
#include <glm/glm.hpp>
#include <cstdint>
#include <string>
#include <Salix/reflection/EnumRegistry.h>
#include <typeindex>
#include <utility>
#include <vector>

TEST_SUITE("Salix::serialization::YamlConvertersBatch1547") {
    // QA-006 teaching: SimpleGuid YAML scalar conversion must preserve high 64-bit identity bits, not narrow IDs to int or 32 bits.
    TEST_CASE("YAML converter roundtrips SimpleGuid including high bits") {
        const Salix::SimpleGuid source = Salix::SimpleGuid::from_value(0xF000000012345678ULL);
        YAML::Node node = YAML::convert<Salix::SimpleGuid>::encode(source);
        Salix::SimpleGuid restored;
        REQUIRE(YAML::convert<Salix::SimpleGuid>::decode(node, restored));
        CHECK(restored == source);
    }

    // QA-006 teaching: Vector2 mapping stores signed floating x/y values and decodes them within ordinary float precision.
    TEST_CASE("YAML converter roundtrips Vector2 exactly within float precision") {
        Salix::Vector2 source{1.25f, -9.5f};
        YAML::Node node = YAML::convert<Salix::Vector2>::encode(source);
        Salix::Vector2 restored{};
        REQUIRE(YAML::convert<Salix::Vector2>::decode(node, restored));
        CHECK(restored.x == doctest::Approx(1.25f));
        CHECK(restored.y == doctest::Approx(-9.5f));
    }

    // QA-006 teaching: Vector3 requires the full three-component map; an omitted z is malformed rather than an implicit zero.
    TEST_CASE("YAML Vector3 converter rejects malformed maps with wrong member count") {
        YAML::Node node;
        node["x"] = 1.0f;
        node["y"] = 2.0f;
        Salix::Vector3 restored{};
        CHECK_FALSE(YAML::convert<Salix::Vector3>::decode(node, restored));
    }

    // QA-006 teaching: Color conversion stores and restores all RGBA channels independently, including fractional alpha.
    TEST_CASE("YAML converter roundtrips color channels") {
        Salix::Color source{0.1f, 0.25f, 0.75f, 0.5f};
        YAML::Node node = YAML::convert<Salix::Color>::encode(source);
        Salix::Color restored;
        REQUIRE(YAML::convert<Salix::Color>::decode(node, restored));
        CHECK(restored.r == doctest::Approx(source.r));
        CHECK(restored.g == doctest::Approx(source.g));
        CHECK(restored.b == doctest::Approx(source.b));
        CHECK(restored.a == doctest::Approx(source.a));
    }

    // QA-006 teaching: Point and Rect YAML adapters preserve signed integral coordinates and rectangle extent values.
    TEST_CASE("YAML converters preserve point and rectangle integer geometry") {
        Salix::Point point{7, -4};
        Salix::Rect rect{1, 2, 320, 200};
        Salix::Point restored_point{};
        Salix::Rect restored_rect{};
        REQUIRE(YAML::convert<Salix::Point>::decode(YAML::convert<Salix::Point>::encode(point), restored_point));
        REQUIRE(YAML::convert<Salix::Rect>::decode(YAML::convert<Salix::Rect>::encode(rect), restored_rect));
        CHECK(restored_point.x == 7);
        CHECK(restored_point.y == -4);
        CHECK(restored_rect == rect);
    }

    // QA-006 teaching: Matrix codec must preserve column/row structure and nonidentity elements across a 4x4 roundtrip.
    TEST_CASE("YAML converter roundtrips full four by four matrix") {
        glm::mat4 source(1.0f);
        source[0][3] = 2.5f;
        source[2][1] = -7.0f;
        YAML::Node node = YAML::convert<glm::mat4>::encode(source);
        glm::mat4 restored(0.0f);
        REQUIRE(YAML::convert<glm::mat4>::decode(node, restored));
        CHECK(restored[0][0] == doctest::Approx(1.0f));
        CHECK(restored[0][3] == doctest::Approx(2.5f));
        CHECK(restored[2][1] == doctest::Approx(-7.0f));
    }

    // QA-006 teaching: Converting a PropertyValue integer, boolean or string writes the correct scalar alternative rather than a variant index.
    TEST_CASE("property value to YAML node preserves primitive variant alternatives") {
        YAML::Node integer = YAML::property_value_to_node(Salix::PropertyValue{42});
        YAML::Node boolean = YAML::property_value_to_node(Salix::PropertyValue{true});
        YAML::Node text = YAML::property_value_to_node(Salix::PropertyValue{std::string("hello")});
        CHECK(integer.as<int>() == 42);
        CHECK(boolean.as<bool>());
        CHECK(text.as<std::string>() == "hello");
    }

    // QA-006 teaching: Property metadata drives YAML-to-PropertyValue typed conversion; a Vector3 map cannot be read as a scalar int.
    TEST_CASE("YAML node to property value respects reflected property type") {
        Salix::Property int_property;
        int_property.type = Salix::PropertyType::Int;
        Salix::Property vector_property;
        vector_property.type = Salix::PropertyType::Vector3;

        YAML::Node int_node = YAML::Load("123");
        YAML::Node vector_node;
        vector_node["x"] = 1.0f;
        vector_node["y"] = 2.0f;
        vector_node["z"] = 3.0f;

        auto int_value = YAML::node_to_property_value(int_node, int_property);
        auto vector_value = YAML::node_to_property_value(vector_node, vector_property);

        CHECK(std::get<int>(int_value) == 123);
        REQUIRE(std::holds_alternative<Salix::Vector3>(vector_value));
        CHECK(std::get<Salix::Vector3>(vector_value).z == doctest::Approx(3.0f));
    }

    // QA-006 teaching: Structural YAML comparison is recursive and map order-independent, but changes inside nested arrays must be detectable.
    TEST_CASE("YAML structural comparators detect nested equality and value differences") {
        YAML::Node first = YAML::Load("{name: test, values: [1, 2, 3], nested: {ok: true}}");
        YAML::Node same = YAML::Load("{nested: {ok: true}, values: [1, 2, 3], name: test}");
        YAML::Node different = YAML::Load("{name: test, values: [1, 9, 3], nested: {ok: true}}");
        CHECK(YAML::nodes_are_equal(first, same));
        CHECK(YAML::deep_compare_yaml(first, same));
        CHECK_FALSE(YAML::nodes_are_equal(first, different));
        CHECK_FALSE(YAML::deep_compare_yaml(first, different));
    }

    // QA-006 teaching: deep_clone_yaml must detach nested sequences/maps; mutating clone cannot alias the original YAML node graph.
    TEST_CASE("YAML deep clone duplicates nested structure without aliasing source") {
        YAML::Node source = YAML::Load("{root: {items: [alpha, beta], count: 2}}");
        YAML::Node clone = YAML::deep_clone_yaml(source);
        REQUIRE(YAML::deep_compare_yaml(source, clone));
        clone["root"]["items"][0] = "changed";
        clone["root"]["count"] = 9;
        CHECK(source["root"]["items"][0].as<std::string>() == "alpha");
        CHECK(source["root"]["count"].as<int>() == 2);
        CHECK_FALSE(YAML::deep_compare_yaml(source, clone));
    }
}

namespace {
struct Batch1847ConverterMissingEnum {};
}

TEST_SUITE("Salix::serialization::YamlConvertersBatch1847") {
    // QA-006 teaching: Non-scalar GUID YAML is invalid and must not overwrite a previously assigned SimpleGuid destination.
    TEST_CASE("SimpleGuid decoder rejects non-scalar YAML without mutating destination") {
        YAML::Node node; node["value"] = 7;
        Salix::SimpleGuid destination = Salix::SimpleGuid::from_value(55);
        CHECK_FALSE(YAML::convert<Salix::SimpleGuid>::decode(node, destination));
        CHECK(destination.get_value() == 55);
    }

    // QA-006 teaching: Vector2 rejects sequences and extra-key maps to avoid accepting ambiguous schema, retaining its old values.
    TEST_CASE("Vector2 decoder rejects both non-map and extra-member map shapes") {
        Salix::Vector2 value{9.0f, 8.0f};
        YAML::Node sequence(YAML::NodeType::Sequence); sequence.push_back(1.0f); sequence.push_back(2.0f);
        CHECK_FALSE(YAML::convert<Salix::Vector2>::decode(sequence, value));
        YAML::Node map; map["x"]=1.0f; map["y"]=2.0f; map["extra"]=3.0f;
        CHECK_FALSE(YAML::convert<Salix::Vector2>::decode(map, value));
    }

    // QA-006 teaching: A 4x4 matrix with an undersized inner column is malformed even if the outer sequence has four entries.
    TEST_CASE("matrix decoder rejects malformed inner column length after valid outer shape") {
        YAML::Node matrix(YAML::NodeType::Sequence);
        matrix.push_back(std::vector<float>{1,0,0,0});
        matrix.push_back(std::vector<float>{0,1,0});
        matrix.push_back(std::vector<float>{0,0,1,0});
        matrix.push_back(std::vector<float>{0,0,0,1});
        glm::mat4 value(1.0f);
        CHECK_FALSE(YAML::convert<glm::mat4>::decode(matrix, value));
    }

    // QA-006 teaching: Uint64 and float reflected values must encode through their own numeric alternatives without narrowing or bool conversion.
    TEST_CASE("property value conversion covers uint64 and float alternatives") {
        const std::uint64_t large = (std::uint64_t{1} << 60) + 5;
        CHECK(YAML::property_value_to_node(Salix::PropertyValue{large}).as<std::uint64_t>() == large);
        CHECK(YAML::property_value_to_node(Salix::PropertyValue{-3.25f}).as<float>() == doctest::Approx(-3.25f));
    }

    // QA-006 teaching: Vector2 and Vector3 values use distinct YAML map shapes and retain dimension-specific type on encoding.
    TEST_CASE("property value conversion covers Vector2 and Vector3 alternatives") {
        auto v2 = YAML::property_value_to_node(Salix::PropertyValue{Salix::Vector2(1.5f,-2.5f)}).as<Salix::Vector2>();
        auto v3 = YAML::property_value_to_node(Salix::PropertyValue{Salix::Vector3(3.0f,4.0f,5.0f)}).as<Salix::Vector3>();
        CHECK(v2 == Salix::Vector2(1.5f,-2.5f));
        CHECK(v3 == Salix::Vector3(3.0f,4.0f,5.0f));
    }

    // QA-006 teaching: RGBA Color and signed Point/Rect values encode with correct structured field names rather than a flattened string.
    TEST_CASE("property value conversion covers Color Point and Rect alternatives") {
        auto color = YAML::property_value_to_node(Salix::PropertyValue{Salix::Color(0.1f,0.2f,0.3f,0.4f)}).as<Salix::Color>();
        auto point = YAML::property_value_to_node(Salix::PropertyValue{Salix::Point{-2,7}}).as<Salix::Point>();
        auto rect = YAML::property_value_to_node(Salix::PropertyValue{Salix::Rect(1,2,3,4)}).as<Salix::Rect>();
        CHECK(color == Salix::Color(0.1f,0.2f,0.3f,0.4f));
        CHECK((point == Salix::Point{-2,7}));
        CHECK(rect == Salix::Rect(1,2,3,4));
    }

    // QA-006 teaching: Complete glm::mat4 PropertyValue alternative must serialize full matrix geometry.
    TEST_CASE("property value conversion covers full matrix alternative") {
        glm::mat4 matrix(1.0f); matrix[1][3] = 6.5f; matrix[3][0] = -2.0f;
        auto restored = YAML::property_value_to_node(Salix::PropertyValue{matrix}).as<glm::mat4>();
        CHECK(restored[1][3] == doctest::Approx(6.5f));
        CHECK(restored[3][0] == doctest::Approx(-2.0f));
    }

    // QA-006 teaching: node_to_property_value dispatches additional primitive and geometry cases according to reflected PropertyType.
    TEST_CASE("node to property value covers remaining primitive and geometry switch alternatives") {
        Salix::Property p;
        p.type=Salix::PropertyType::UInt64; CHECK(std::get<std::uint64_t>(YAML::node_to_property_value(YAML::Node(std::uint64_t{77}),p))==77);
        p.type=Salix::PropertyType::Float; CHECK(std::get<float>(YAML::node_to_property_value(YAML::Node(2.5f),p))==doctest::Approx(2.5f));
        p.type=Salix::PropertyType::Bool; CHECK(std::get<bool>(YAML::node_to_property_value(YAML::Node(true),p)));
        p.type=Salix::PropertyType::String; CHECK(std::get<std::string>(YAML::node_to_property_value(YAML::Node("text"),p))=="text");
        YAML::Node point; point["x"]=4; point["y"]=-3; p.type=Salix::PropertyType::Point; CHECK((std::get<Salix::Point>(YAML::node_to_property_value(point,p))==Salix::Point{4,-3}));
        YAML::Node rect; rect["x"]=1; rect["y"]=2; rect["w"]=3; rect["h"]=4; p.type=Salix::PropertyType::Rect; CHECK(std::get<Salix::Rect>(YAML::node_to_property_value(rect,p))==Salix::Rect(1,2,3,4));
    }

    // QA-006 teaching: A missing node or unsupported reflected type produces the documented neutral variant rather than dereferencing absent values.
    TEST_CASE("node to property value returns neutral variant for missing node and unsupported type") {
        Salix::Property p; p.type=Salix::PropertyType::Int;
        const YAML::Node parent = YAML::Load("{present: 1}");
        const YAML::Node missing_node = parent["missing"];
        REQUIRE_FALSE(missing_node.IsDefined());
        auto missing = YAML::node_to_property_value(missing_node, p);
        CHECK(std::holds_alternative<int>(missing)); CHECK(std::get<int>(missing)==0);
        YAML::Node scalar(9); p.type=Salix::PropertyType::Class;
        auto unsupported = YAML::node_to_property_value(scalar,p);
        CHECK(std::holds_alternative<int>(unsupported)); CHECK(std::get<int>(unsupported)==0);
    }

    // QA-006 teaching: EnumClass conversion with no EnumRegistry metadata uses its explicit fallback rather than an invented registered name.
    TEST_CASE("enum class node conversion falls back when type metadata points to an unregistered enum") {
        Salix::TypeInfo contained; contained.name="Missing"; contained.type_index=typeid(Batch1847ConverterMissingEnum);
        Salix::Property property; property.type=Salix::PropertyType::EnumClass; property.contained_type_info=&contained;
        auto value = YAML::node_to_property_value(YAML::Node("AnyName"), property);
        CHECK(std::holds_alternative<int>(value)); CHECK(std::get<int>(value)==0);
    }
}

TEST_SUITE("Salix::serialization::YamlConvertersBatch6747") {
    // QA-006 teaching: Vector3 encode contains exactly x, y and z fields; extra keys must not silently become user properties.
    TEST_CASE("batch6747 Vector3 encode exposes exactly x y and z keys") {
        const auto node = YAML::convert<Salix::Vector3>::encode(Salix::Vector3(-6.0f, 7.0f, 4.0f));
        CHECK(node.IsMap());
        CHECK(node.size() == 3);
        CHECK(node["x"].as<float>() == doctest::Approx(-6.0f));
        CHECK(node["y"].as<float>() == doctest::Approx(7.0f));
        CHECK(node["z"].as<float>() == doctest::Approx(4.0f));
    }

    // QA-006 teaching: Color decoder rejects a nonmap node without partially mutating destination channels.
    TEST_CASE("batch6747 Color decoder rejects non map without mutating destination") {
        Salix::Color value(0.1f, 0.2f, 0.3f, 0.4f);
        YAML::Node node(YAML::NodeType::Sequence);
        node.push_back(1.0f);
        CHECK_FALSE(YAML::convert<Salix::Color>::decode(node, value));
        CHECK(value == Salix::Color(0.1f, 0.2f, 0.3f, 0.4f));
    }

    // QA-006 teaching: Point decoder treats a map with an extra member as invalid instead of discarding unexpected authored data.
    TEST_CASE("batch6747 Point decoder rejects extra map member without mutation") {
        Salix::Point value{6, 7};
        YAML::Node node;
        node["x"] = 1;
        node["y"] = 2;
        node["extra"] = 3;
        CHECK_FALSE(YAML::convert<Salix::Point>::decode(node, value));
        CHECK((value == Salix::Point{6, 7}));
    }

    // QA-006 teaching: Rect decoder must reject sequence/scalar input and retain previously set rectangle dimensions.
    TEST_CASE("batch6747 Rect decoder rejects non map without mutation") {
        Salix::Rect value(6, 7, 4, 7);
        YAML::Node node(YAML::NodeType::Sequence);
        node.push_back(1);
        CHECK_FALSE(YAML::convert<Salix::Rect>::decode(node, value));
        CHECK(value == Salix::Rect(6, 7, 4, 7));
    }

    // QA-006 teaching: GLM matrix decode rejects wrong outer list length, not just mismatched row size.
    TEST_CASE("batch6747 matrix decoder rejects wrong outer sequence length") {
        YAML::Node node(YAML::NodeType::Sequence);
        node.push_back(std::vector<float>{1, 0, 0, 0});
        node.push_back(std::vector<float>{0, 1, 0, 0});
        node.push_back(std::vector<float>{0, 0, 1, 0});
        glm::mat4 value(1.0f);
        CHECK_FALSE(YAML::convert<glm::mat4>::decode(node, value));
    }

    // QA-006 teaching: An empty std::string remains the string alternative when converted to YAML, not a default int zero.
    TEST_CASE("batch6747 property value conversion preserves empty string alternative") {
        const Salix::PropertyValue value{std::string{}};
        const YAML::Node node = YAML::property_value_to_node(value);
        CHECK(node.IsScalar());
        CHECK(node.as<std::string>().empty());
    }

    // QA-006 teaching: Converting structured YAML vector fields back yields a typed Vector3 PropertyValue.
    TEST_CASE("batch6747 node to property value restores Vector3 alternative") {
        Salix::Property property;
        property.type = Salix::PropertyType::Vector3;
        YAML::Node node;
        node["x"] = -6.747f;
        node["y"] = 0.0f;
        node["z"] = 67.47f;
        const auto value = YAML::node_to_property_value(node, property);
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        const auto restored = std::get<Salix::Vector3>(value);
        CHECK(restored.x == doctest::Approx(-6.747f));
        CHECK(restored.z == doctest::Approx(67.47f));
    }

    // QA-006 teaching: Two explicit YAML null nodes compare equal in recursive structural comparison.
    TEST_CASE("batch6747 node comparators treat two explicit null nodes as equal") {
        const YAML::Node first(YAML::NodeType::Null);
        const YAML::Node second(YAML::NodeType::Null);
        CHECK(YAML::nodes_are_equal(first, second));
        CHECK(YAML::deep_compare_yaml(first, second));
    }

    // QA-006 teaching: Sequence ordering matters even when arrays contain the same elements in another order.
    TEST_CASE("batch6747 sequence ordering differences are detected") {
        const YAML::Node first = YAML::Load("[1, 2, 3]");
        const YAML::Node second = YAML::Load("[3, 2, 1]");
        CHECK_FALSE(YAML::nodes_are_equal(first, second));
        CHECK_FALSE(YAML::deep_compare_yaml(first, second));
    }

    // QA-006 teaching: Cloning a scalar YAML node creates independently mutable scalar storage, not a shared handle.
    TEST_CASE("batch6747 deep clone of scalar is independent scalar node") {
        YAML::Node source("Batch6747");
        YAML::Node clone = YAML::deep_clone_yaml(source);
        REQUIRE(YAML::deep_compare_yaml(source, clone));
        clone = "Changed6747";
        CHECK(source.as<std::string>() == "Batch6747");
        CHECK(clone.as<std::string>() == "Changed6747");
    }
}
