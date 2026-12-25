// QA-006 suite contract: Live handle copies Property metadata but borrows Element. Getter rejects missing instance/callback, unsupported type and null data before returning a typed value copy. Setter requires the exact variant alternative and synchronously passes a local copy to the reflected setter. Enum/EnumClass use int; GlmMat4 is readable but has no set_value implementation. Class/Struct/unknown type uses neutral fallback. Test-only bypass is a scoped branch probe, not public policy.
#include <doctest.h>
#include <Salix/reflection/PropertyHandleLive.h>
#include <Salix/ecs/Element.h>
#include <Salix/math/Vector2.h>
#include <Salix/math/Vector3.h>
#include <Salix/math/Color.h>
#include <Salix/math/Point.h>
#include <Salix/math/Rect.h>
#include <glm/glm.hpp>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <cmath>

namespace {
class Batch1147LiveElement : public Salix::Element {
public:
    int integer = 4;
    std::uint64_t identifier = 9;
    float scalar = 1.5f;
    bool flag = false;
    std::string text = "initial";
    Salix::Vector2 vector2{1.0f, 2.0f};
    Salix::Vector3 vector3{3.0f, 4.0f, 5.0f};
    Salix::Point point{6, 7};
    Salix::Color color{0.1f, 0.2f, 0.3f, 0.4f};
    Salix::Rect rect{8, 9, 10, 11};
    int enum_value = 2;
    int enum_class_value = 3;
    glm::mat4 matrix{1.0f};

    const char* get_class_name() const override { return "Batch1147LiveElement"; }
};

Salix::Property batch1147_property(
    const std::string& name,
    Salix::PropertyType type,
    Salix::getter_func getter,
    Salix::setter_func setter) {
    Salix::Property property;
    property.name = name;
    property.type = type;
    property.get_data = std::move(getter);
    property.set_data = std::move(setter);
    return property;
}
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch1147") {
    // QA-006 teaching: PropertyHandle retains the supplied descriptor by value; subsequent get/set operates on the borrowed instance and does not replace metadata.
    // Observable (CHECK): handle.get_name() == "integer".
    TEST_CASE("handle exposes reflection metadata supplied by Property") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "integer", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        property.hint = Salix::UIHint::MultilineText;
        property.is_read_only = true;
        property.display_order = 27;
        Salix::PropertyHandleLive handle(property, &element);
        CHECK(handle.get_name() == "integer");
        CHECK(handle.get_type() == Salix::PropertyType::Int);
        CHECK(handle.get_hint() == Salix::UIHint::MultilineText);
        CHECK(handle.is_read_only());
        CHECK(handle.get_display_order() == 27);
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("null instance returns default variant and ignores writes") {
        auto property = batch1147_property(
            "integer", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, nullptr);
        const auto value = handle.get_value();
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
        CHECK_NOTHROW(handle.set_value(Salix::PropertyValue{123}));
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::get<int>(read_handle.get_value()) == 0.
    TEST_CASE("missing getter produces default value while missing setter preserves live state") {
        Batch1147LiveElement element;
        Salix::Property no_getter;
        no_getter.name = "integer";
        no_getter.type = Salix::PropertyType::Int;
        no_getter.set_data = [](void* instance, void* value) {
            static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value);
        };
        Salix::PropertyHandleLive read_handle(no_getter, &element);
        CHECK(std::get<int>(read_handle.get_value()) == 0);

        Salix::Property no_setter;
        no_setter.name = "integer";
        no_setter.type = Salix::PropertyType::Int;
        no_setter.get_data = [](void* instance) {
            return &static_cast<Batch1147LiveElement*>(instance)->integer;
        };
        Salix::PropertyHandleLive write_handle(no_setter, &element);
        write_handle.set_value(Salix::PropertyValue{99});
        CHECK(element.integer == 4);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): std::get<int>(handle.get_value()) == 4.
    TEST_CASE("integer property reads writes and rejects mismatched variant type") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "integer", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        CHECK(std::get<int>(handle.get_value()) == 4);
        handle.set_value(Salix::PropertyValue{-17});
        CHECK(element.integer == -17);
        handle.set_value(Salix::PropertyValue{std::string("wrong")});
        CHECK(element.integer == -17);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<std::uint64_t>(id_handle.get_value()) == large.
    TEST_CASE("uint64 and float properties preserve their exact numeric domains") {
        Batch1147LiveElement element;
        auto id_property = batch1147_property(
            "identifier", Salix::PropertyType::UInt64,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->identifier; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->identifier = *static_cast<std::uint64_t*>(value); });
        auto scalar_property = batch1147_property(
            "scalar", Salix::PropertyType::Float,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->scalar; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->scalar = *static_cast<float*>(value); });
        Salix::PropertyHandleLive id_handle(id_property, &element);
        Salix::PropertyHandleLive scalar_handle(scalar_property, &element);

        const std::uint64_t large = (std::uint64_t{1} << 54) + 3;
        id_handle.set_value(Salix::PropertyValue{large});
        scalar_handle.set_value(Salix::PropertyValue{-2.75f});
        CHECK(std::get<std::uint64_t>(id_handle.get_value()) == large);
        CHECK(std::get<float>(scalar_handle.get_value()) == doctest::Approx(-2.75f));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<bool>(bool_handle.get_value()).
    TEST_CASE("bool and string properties roundtrip independently through the type-erased bridge") {
        Batch1147LiveElement element;
        auto bool_property = batch1147_property(
            "flag", Salix::PropertyType::Bool,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->flag; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->flag = *static_cast<bool*>(value); });
        auto string_property = batch1147_property(
            "text", Salix::PropertyType::String,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->text; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->text = *static_cast<std::string*>(value); });
        Salix::PropertyHandleLive bool_handle(bool_property, &element);
        Salix::PropertyHandleLive string_handle(string_property, &element);

        bool_handle.set_value(Salix::PropertyValue{true});
        string_handle.set_value(Salix::PropertyValue{std::string("updated")});
        CHECK(std::get<bool>(bool_handle.get_value()));
        CHECK(std::get<std::string>(string_handle.get_value()) == "updated");
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Vector2>(h2.get_value()) == Salix::Vector2(-1.0f, 8.5f).
    TEST_CASE("Vector2 and Vector3 properties preserve each component on read and write") {
        Batch1147LiveElement element;
        auto p2 = batch1147_property(
            "vector2", Salix::PropertyType::Vector2,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->vector2; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->vector2 = *static_cast<Salix::Vector2*>(value); });
        auto p3 = batch1147_property(
            "vector3", Salix::PropertyType::Vector3,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->vector3; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->vector3 = *static_cast<Salix::Vector3*>(value); });
        Salix::PropertyHandleLive h2(p2, &element);
        Salix::PropertyHandleLive h3(p3, &element);

        h2.set_value(Salix::PropertyValue{Salix::Vector2(-1.0f, 8.5f)});
        h3.set_value(Salix::PropertyValue{Salix::Vector3(9.0f, -4.0f, 2.5f)});
        CHECK(std::get<Salix::Vector2>(h2.get_value()) == Salix::Vector2(-1.0f, 8.5f));
        CHECK(std::get<Salix::Vector3>(h3.get_value()) == Salix::Vector3(9.0f, -4.0f, 2.5f));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): (std::get<Salix::Point>(point_handle.get_value()) == Salix::Point{-3, 12}).
    TEST_CASE("Point Color and Rect properties preserve structured values") {
        Batch1147LiveElement element;
        auto point_property = batch1147_property(
            "point", Salix::PropertyType::Point,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->point; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->point = *static_cast<Salix::Point*>(value); });
        auto color_property = batch1147_property(
            "color", Salix::PropertyType::Color,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->color; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->color = *static_cast<Salix::Color*>(value); });
        auto rect_property = batch1147_property(
            "rect", Salix::PropertyType::Rect,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->rect; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->rect = *static_cast<Salix::Rect*>(value); });

        Salix::PropertyHandleLive point_handle(point_property, &element);
        Salix::PropertyHandleLive color_handle(color_property, &element);
        Salix::PropertyHandleLive rect_handle(rect_property, &element);
        point_handle.set_value(Salix::PropertyValue{Salix::Point{-3, 12}});
        color_handle.set_value(Salix::PropertyValue{Salix::Color(1.0f, 0.5f, 0.25f, 0.75f)});
        rect_handle.set_value(Salix::PropertyValue{Salix::Rect(-4, 5, 60, 70)});

        CHECK((std::get<Salix::Point>(point_handle.get_value()) == Salix::Point{-3, 12}));
        CHECK(std::get<Salix::Color>(color_handle.get_value()) == Salix::Color(1.0f, 0.5f, 0.25f, 0.75f));
        CHECK(std::get<Salix::Rect>(rect_handle.get_value()) == Salix::Rect(-4, 5, 60, 70));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(plain_handle.get_value()) == 7.
    TEST_CASE("enum and enum class properties use integer variant representation") {
        Batch1147LiveElement element;
        auto plain = batch1147_property(
            "enum_value", Salix::PropertyType::Enum,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_value = *static_cast<int*>(value); });
        auto scoped = batch1147_property(
            "enum_class_value", Salix::PropertyType::EnumClass,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_class_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_class_value = *static_cast<int*>(value); });
        Salix::PropertyHandleLive plain_handle(plain, &element);
        Salix::PropertyHandleLive scoped_handle(scoped, &element);
        plain_handle.set_value(Salix::PropertyValue{7});
        scoped_handle.set_value(Salix::PropertyValue{11});
        CHECK(std::get<int>(plain_handle.get_value()) == 7);
        CHECK(std::get<int>(scoped_handle.get_value()) == 11);
    }

    // QA-006 teaching: GlmMat4 getter copies the live 4x4 value, while PropertyHandleLive::set_value intentionally has no matrix write path; no GPU matrix upload occurs.
    // Observable (CHECK): initial[2][1] == doctest::Approx(6.5f).
    TEST_CASE("glm matrix can be read but write path intentionally remains read only") {
        Batch1147LiveElement element;
        element.matrix[2][1] = 6.5f;
        auto property = batch1147_property(
            "matrix", Salix::PropertyType::GlmMat4,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->matrix; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->matrix = *static_cast<glm::mat4*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const auto initial = std::get<glm::mat4>(handle.get_value());
        CHECK(initial[2][1] == doctest::Approx(6.5f));

        glm::mat4 replacement(2.0f);
        replacement[2][1] = -9.0f;
        handle.set_value(Salix::PropertyValue{replacement});
        CHECK(element.matrix[0][0] == doctest::Approx(1.0f));
        CHECK(element.matrix[2][1] == doctest::Approx(6.5f));
    }
}

namespace {
class Batch1847LiveElement : public Salix::Element {
public:
    std::uint64_t u64 = 91;
    float scalar = 2.5f;
    bool flag = true;
    std::string text = "keep";
    Salix::Vector2 v2{1.0f, 2.0f};
    Salix::Vector3 v3{3.0f, 4.0f, 5.0f};
    Salix::Point point{6, 7};
    Salix::Color color{0.1f, 0.2f, 0.3f, 0.4f};
    Salix::Rect rect{8, 9, 10, 11};
    const char* get_class_name() const override { return "Batch1847LiveElement"; }
};

Salix::Property batch1847_live_property(const char* name, Salix::PropertyType type,
    Salix::getter_func getter, Salix::setter_func setter) {
    Salix::Property property;
    property.name = name;
    property.type = type;
    property.get_data = std::move(getter);
    property.set_data = std::move(setter);
    return property;
}
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch1847") {
    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("class and struct property types use the neutral fallback value and ignore writes") {
        Batch1847LiveElement element;
        int setter_calls = 0;
        for (auto type : {Salix::PropertyType::Class, Salix::PropertyType::Struct}) {
            auto property = batch1847_live_property("opaque", type,
                [](void*) -> void* { return nullptr; },
                [&](void*, void*) { ++setter_calls; });
            Salix::PropertyHandleLive handle(property, &element);
            auto value = handle.get_value();
            CHECK(std::holds_alternative<int>(value));
            CHECK(std::get<int>(value) == 0);
            handle.set_value(Salix::PropertyValue{123});
        }
        CHECK(setter_calls == 0);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("uint64 property rejects an integer variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("u64", Salix::PropertyType::UInt64,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->u64; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{42});
        CHECK(calls == 0); CHECK(element.u64 == 91);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("float property rejects an integer variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("scalar", Salix::PropertyType::Float,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->scalar; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{42});
        CHECK(calls == 0); CHECK(element.scalar == doctest::Approx(2.5f));
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("bool property rejects an integer variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("flag", Salix::PropertyType::Bool,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->flag; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{1});
        CHECK(calls == 0); CHECK(element.flag);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("string property rejects an integer variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("text", Salix::PropertyType::String,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->text; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{17});
        CHECK(calls == 0); CHECK(element.text == "keep");
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("Vector2 property rejects Vector3 variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("v2", Salix::PropertyType::Vector2,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->v2; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{Salix::Vector3(9.0f, 8.0f, 7.0f)});
        CHECK(calls == 0); CHECK(element.v2 == Salix::Vector2(1.0f, 2.0f));
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("Vector3 property rejects Vector2 variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("v3", Salix::PropertyType::Vector3,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->v3; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{Salix::Vector2(9.0f, 8.0f)});
        CHECK(calls == 0); CHECK(element.v3 == Salix::Vector3(3.0f, 4.0f, 5.0f));
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("Point property rejects Rect variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("point", Salix::PropertyType::Point,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->point; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{Salix::Rect(1,2,3,4)});
        CHECK(calls == 0); CHECK((element.point == Salix::Point{6,7}));
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("Color property rejects Vector3 variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("color", Salix::PropertyType::Color,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->color; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{Salix::Vector3(1.0f, 1.0f, 1.0f)});
        CHECK(calls == 0); CHECK(element.color == Salix::Color(0.1f,0.2f,0.3f,0.4f));
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): calls == 0.
    TEST_CASE("Rect property rejects Point variant without invoking setter") {
        Batch1847LiveElement element; int calls = 0;
        auto property = batch1847_live_property("rect", Salix::PropertyType::Rect,
            [](void* p){ return &static_cast<Batch1847LiveElement*>(p)->rect; },
            [&](void*, void*){ ++calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{Salix::Point{1,2}});
        CHECK(calls == 0); CHECK(element.rect == Salix::Rect(8,9,10,11));
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch2347") {
    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch2347 Class property returns default variant and ignores writes") {
        Batch1147LiveElement element; int getter_calls=0,setter_calls=0;
        auto property=batch1147_property("opaque",Salix::PropertyType::Class,
            [&](void*)->void*{++getter_calls; return &element.integer;},
            [&](void*,void*){++setter_calls;});
        Salix::PropertyHandleLive handle(property,&element); const auto value=handle.get_value();
        CHECK(std::holds_alternative<int>(value)); CHECK(std::get<int>(value)==0); CHECK(getter_calls==0);
        handle.set_value(Salix::PropertyValue{42}); CHECK(setter_calls==0);
    }
    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): std::get<int>(handle.get_value())==0.
    TEST_CASE("batch2347 Struct property returns default variant and ignores writes") {
        Batch1147LiveElement element; int getter_calls=0,setter_calls=0;
        auto property=batch1147_property("opaque",Salix::PropertyType::Struct,
            [&](void*)->void*{++getter_calls; return &element.integer;},
            [&](void*,void*){++setter_calls;});
        Salix::PropertyHandleLive handle(property,&element); CHECK(std::get<int>(handle.get_value())==0); CHECK(getter_calls==0);
        handle.set_value(Salix::PropertyValue{17}); CHECK(setter_calls==0);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value())==2.
    TEST_CASE("batch2347 Enum property reads and writes integer representation") {
        Batch1147LiveElement element;
        auto property=batch1147_property("enum",Salix::PropertyType::Enum,
            [](void* p)->void*{return &static_cast<Batch1147LiveElement*>(p)->enum_value;},
            [](void* p,void* v){static_cast<Batch1147LiveElement*>(p)->enum_value=*static_cast<int*>(v);});
        Salix::PropertyHandleLive handle(property,&element); CHECK(std::get<int>(handle.get_value())==2); handle.set_value(Salix::PropertyValue{9}); CHECK(element.enum_value==9); CHECK(std::get<int>(handle.get_value())==9);
    }
    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): std::get<int>(handle.get_value())==3.
    TEST_CASE("batch2347 EnumClass property reads and writes integer representation") {
        Batch1147LiveElement element;
        auto property=batch1147_property("enumclass",Salix::PropertyType::EnumClass,
            [](void* p)->void*{return &static_cast<Batch1147LiveElement*>(p)->enum_class_value;},
            [](void* p,void* v){static_cast<Batch1147LiveElement*>(p)->enum_class_value=*static_cast<int*>(v);});
        Salix::PropertyHandleLive handle(property,&element); CHECK(std::get<int>(handle.get_value())==3); handle.set_value(Salix::PropertyValue{-4}); CHECK(element.enum_class_value==-4);
    }
    // QA-006 teaching: GlmMat4 getter copies the live 4x4 value, while PropertyHandleLive::set_value intentionally has no matrix write path; no GPU matrix upload occurs.
    // Observable (CHECK): before[0][0]==doctest::Approx(1.f).
    TEST_CASE("batch2347 GlmMat4 property is readable but intentionally write protected") {
        Batch1147LiveElement element; int setter_calls=0;
        auto property=batch1147_property("matrix",Salix::PropertyType::GlmMat4,
            [](void* p)->void*{return &static_cast<Batch1147LiveElement*>(p)->matrix;},
            [&](void*,void*){++setter_calls;});
        Salix::PropertyHandleLive handle(property,&element); const auto before=std::get<glm::mat4>(handle.get_value()); CHECK(before[0][0]==doctest::Approx(1.f));
        handle.set_value(Salix::PropertyValue{glm::mat4(3.f)}); CHECK(setter_calls==0); CHECK(std::get<glm::mat4>(handle.get_value())[0][0]==doctest::Approx(1.f));
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): (std::get<Salix::Point>(handle.get_value())==Salix::Point{-8,12}).
    TEST_CASE("batch2347 Point property roundtrips through live setter") {
        Batch1147LiveElement element;
        auto property=batch1147_property("point",Salix::PropertyType::Point,
            [](void* p)->void*{return &static_cast<Batch1147LiveElement*>(p)->point;},
            [](void* p,void* v){static_cast<Batch1147LiveElement*>(p)->point=*static_cast<Salix::Point*>(v);});
        Salix::PropertyHandleLive handle(property,&element); handle.set_value(Salix::PropertyValue{Salix::Point{-8,12}}); CHECK((std::get<Salix::Point>(handle.get_value())==Salix::Point{-8,12}));
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Color>(handle.get_value())==expected.
    TEST_CASE("batch2347 Color property roundtrips through live setter") {
        Batch1147LiveElement element;
        auto property=batch1147_property("color",Salix::PropertyType::Color,
            [](void* p)->void*{return &static_cast<Batch1147LiveElement*>(p)->color;},
            [](void* p,void* v){static_cast<Batch1147LiveElement*>(p)->color=*static_cast<Salix::Color*>(v);});
        Salix::PropertyHandleLive handle(property,&element); const Salix::Color expected(0.9f,0.8f,0.7f,0.6f); handle.set_value(Salix::PropertyValue{expected}); CHECK(std::get<Salix::Color>(handle.get_value())==expected);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Rect>(handle.get_value())==expected.
    TEST_CASE("batch2347 Rect property roundtrips through live setter") {
        Batch1147LiveElement element;
        auto property=batch1147_property("rect",Salix::PropertyType::Rect,
            [](void* p)->void*{return &static_cast<Batch1147LiveElement*>(p)->rect;},
            [](void* p,void* v){static_cast<Batch1147LiveElement*>(p)->rect=*static_cast<Salix::Rect*>(v);});
        Salix::PropertyHandleLive handle(property,&element); const Salix::Rect expected(-4,5,60,70); handle.set_value(Salix::PropertyValue{expected}); CHECK(std::get<Salix::Rect>(handle.get_value())==expected);
    }
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::get<int>(handle.get_value())==0.
    TEST_CASE("batch2347 missing getter returns default without invoking available setter") {
        Batch1147LiveElement element; int setter_calls=0; Salix::Property property; property.name="integer"; property.type=Salix::PropertyType::Int; property.set_data=[&](void*,void*){++setter_calls;};
        Salix::PropertyHandleLive handle(property,&element); CHECK(std::get<int>(handle.get_value())==0); CHECK(setter_calls==0);
    }
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::get<int>(handle.get_value())==4.
    TEST_CASE("batch2347 missing setter preserves live value while getter remains functional") {
        Batch1147LiveElement element; Salix::Property property; property.name="integer"; property.type=Salix::PropertyType::Int; property.get_data=[](void* p)->void*{return &static_cast<Batch1147LiveElement*>(p)->integer;};
        Salix::PropertyHandleLive handle(property,&element); CHECK(std::get<int>(handle.get_value())==4); handle.set_value(Salix::PropertyValue{99}); CHECK(element.integer==4); CHECK(std::get<int>(handle.get_value())==4);
    }
}

namespace {
class Batch2647LiveElement final : public Salix::Element {
public:
    int integer=1;
    std::uint64_t u64=2;
    int enum_value=3;
    int enum_class_value=4;
    float scalar=5.5f;
    bool flag=false;
    std::string text="old";
    Salix::Vector2 v2{1.f,2.f};
    Salix::Vector3 v3{3.f,4.f,5.f};
    glm::mat4 matrix{1.f};
    const char* get_class_name() const override { return "Batch2647LiveElement"; }
};
Salix::Property batch2647_live_property(const char* name, Salix::PropertyType type,
    Salix::getter_func getter, Salix::setter_func setter) {
    Salix::Property property;
    property.name=name; property.type=type; property.get_data=std::move(getter); property.set_data=std::move(setter);
    return property;
}
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch2647") {
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(h.get_value())==1.
    TEST_CASE("batch2647 Int handle reads and writes live storage") {
        Batch2647LiveElement e; auto p=batch2647_live_property("i",Salix::PropertyType::Int,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->integer;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->integer=*static_cast<int*>(v);});
        Salix::PropertyHandleLive h(p,&e); CHECK(std::get<int>(h.get_value())==1); h.set_value(Salix::PropertyValue{42}); CHECK(e.integer==42);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<std::uint64_t>(h.get_value())==value.
    TEST_CASE("batch2647 UInt64 handle preserves high bits through setter") {
        Batch2647LiveElement e; auto p=batch2647_live_property("u",Salix::PropertyType::UInt64,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->u64;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->u64=*static_cast<std::uint64_t*>(v);});
        Salix::PropertyHandleLive h(p,&e); const std::uint64_t value=(std::uint64_t{1}<<60)+2647ULL; h.set_value(Salix::PropertyValue{value});
        CHECK(std::get<std::uint64_t>(h.get_value())==value); CHECK(e.u64==value);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(h.get_value())==3.
    TEST_CASE("batch2647 Enum handle uses integer transport in both directions") {
        Batch2647LiveElement e; auto p=batch2647_live_property("enum",Salix::PropertyType::Enum,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->enum_value;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->enum_value=*static_cast<int*>(v);});
        Salix::PropertyHandleLive h(p,&e); CHECK(std::get<int>(h.get_value())==3); h.set_value(Salix::PropertyValue{17}); CHECK(e.enum_value==17);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(h.get_value())==4.
    TEST_CASE("batch2647 EnumClass handle uses integer transport in both directions") {
        Batch2647LiveElement e; auto p=batch2647_live_property("enumclass",Salix::PropertyType::EnumClass,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->enum_class_value;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->enum_class_value=*static_cast<int*>(v);});
        Salix::PropertyHandleLive h(p,&e); CHECK(std::get<int>(h.get_value())==4); h.set_value(Salix::PropertyValue{-9}); CHECK(e.enum_class_value==-9);
    }
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): e.scalar==doctest::Approx(12.25f).
    TEST_CASE("batch2647 Float handle accepts exact float alternative") {
        Batch2647LiveElement e; auto p=batch2647_live_property("float",Salix::PropertyType::Float,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->scalar;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->scalar=*static_cast<float*>(v);});
        Salix::PropertyHandleLive h(p,&e); h.set_value(Salix::PropertyValue{12.25f}); CHECK(e.scalar==doctest::Approx(12.25f)); CHECK(std::get<float>(h.get_value())==doctest::Approx(12.25f));
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK_FALSE): std::get<bool>(h.get_value()).
    TEST_CASE("batch2647 Bool handle toggles exact live flag") {
        Batch2647LiveElement e; auto p=batch2647_live_property("bool",Salix::PropertyType::Bool,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->flag;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->flag=*static_cast<bool*>(v);});
        Salix::PropertyHandleLive h(p,&e); CHECK_FALSE(std::get<bool>(h.get_value())); h.set_value(Salix::PropertyValue{true}); CHECK(e.flag); CHECK(std::get<bool>(h.get_value()));
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): e.text==" Batch 2647 ".
    TEST_CASE("batch2647 String handle replaces complete live string including whitespace") {
        Batch2647LiveElement e; auto p=batch2647_live_property("string",Salix::PropertyType::String,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->text;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->text=*static_cast<std::string*>(v);});
        Salix::PropertyHandleLive h(p,&e); h.set_value(Salix::PropertyValue{std::string("  Batch 2647  ")}); CHECK(e.text=="  Batch 2647  "); CHECK(std::get<std::string>(h.get_value())==e.text);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): e.v2==Salix::Vector2(-2.f,6.f).
    TEST_CASE("batch2647 Vector2 handle replaces both coordinates") {
        Batch2647LiveElement e; auto p=batch2647_live_property("v2",Salix::PropertyType::Vector2,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->v2;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->v2=*static_cast<Salix::Vector2*>(v);});
        Salix::PropertyHandleLive h(p,&e); h.set_value(Salix::PropertyValue{Salix::Vector2(-2.f,6.f)}); CHECK(e.v2==Salix::Vector2(-2.f,6.f)); CHECK(std::get<Salix::Vector2>(h.get_value())==e.v2);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): e.v3==Salix::Vector3(7.f,-8.f,9.f).
    TEST_CASE("batch2647 Vector3 handle replaces all three coordinates") {
        Batch2647LiveElement e; auto p=batch2647_live_property("v3",Salix::PropertyType::Vector3,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->v3;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->v3=*static_cast<Salix::Vector3*>(v);});
        Salix::PropertyHandleLive h(p,&e); h.set_value(Salix::PropertyValue{Salix::Vector3(7.f,-8.f,9.f)}); CHECK(e.v3==Salix::Vector3(7.f,-8.f,9.f)); CHECK(std::get<Salix::Vector3>(h.get_value())==e.v3);
    }
    // QA-006 teaching: GlmMat4 getter copies the live 4x4 value, while PropertyHandleLive::set_value intentionally has no matrix write path; no GPU matrix upload occurs.
    // Observable (CHECK): before[2][1]==doctest::Approx(6.25f).
    TEST_CASE("batch2647 GlmMat4 handle remains intentionally read only despite setter callback") {
        Batch2647LiveElement e; int setter_calls=0; e.matrix[2][1]=6.25f;
        auto p=batch2647_live_property("matrix",Salix::PropertyType::GlmMat4,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->matrix;},
            [&](void*,void*){++setter_calls;});
        Salix::PropertyHandleLive h(p,&e); auto before=std::get<glm::mat4>(h.get_value()); CHECK(before[2][1]==doctest::Approx(6.25f));
        h.set_value(Salix::PropertyValue{glm::mat4(3.f)}); CHECK(setter_calls==0); CHECK(e.matrix[2][1]==doctest::Approx(6.25f));
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch2947") {
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch2947 null live instance read returns default property variant") {
        auto p=batch2647_live_property("i",Salix::PropertyType::Int,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->integer;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->integer=*static_cast<int*>(v);});
        Salix::PropertyHandleLive handle(p,nullptr); const auto value=handle.get_value();
        CHECK(std::holds_alternative<int>(value)); CHECK(std::get<int>(value)==0);
    }
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): setter_calls==0.
    TEST_CASE("batch2947 null live instance write never invokes setter callback") {
        int setter_calls=0; auto p=batch2647_live_property("i",Salix::PropertyType::Int,
            [](void*)->void*{return nullptr;},[&](void*,void*){++setter_calls;});
        Salix::PropertyHandleLive handle(p,nullptr); handle.set_value(Salix::PropertyValue{42}); CHECK(setter_calls==0);
    }
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::get<int>(handle.get_value())==0.
    TEST_CASE("batch2947 missing getter still allows valid setter to update live storage") {
        Batch2647LiveElement e; Salix::Property p; p.name="i"; p.type=Salix::PropertyType::Int;
        p.set_data=[](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->integer=*static_cast<int*>(v);};
        Salix::PropertyHandleLive handle(p,&e); CHECK(std::get<int>(handle.get_value())==0); handle.set_value(Salix::PropertyValue{2947}); CHECK(e.integer==2947);
    }
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::get<int>(handle.get_value())==1.
    TEST_CASE("batch2947 missing setter still exposes current live value") {
        Batch2647LiveElement e; Salix::Property p; p.name="i"; p.type=Salix::PropertyType::Int;
        p.get_data=[](void* x)->void*{return &static_cast<Batch2647LiveElement*>(x)->integer;};
        Salix::PropertyHandleLive handle(p,&e); CHECK(std::get<int>(handle.get_value())==1); handle.set_value(Salix::PropertyValue{99}); CHECK(e.integer==1);
    }
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): e.integer==1.
    TEST_CASE("batch2947 int setter ignores mismatched string variant") {
        Batch2647LiveElement e; auto p=batch2647_live_property("i",Salix::PropertyType::Int,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->integer;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->integer=*static_cast<int*>(v);});
        Salix::PropertyHandleLive handle(p,&e); handle.set_value(Salix::PropertyValue{std::string("wrong")}); CHECK(e.integer==1);
    }
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): e.u64==2.
    TEST_CASE("batch2947 uint64 setter ignores mismatched signed integer variant") {
        Batch2647LiveElement e; auto p=batch2647_live_property("u",Salix::PropertyType::UInt64,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->u64;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->u64=*static_cast<std::uint64_t*>(v);});
        Salix::PropertyHandleLive handle(p,&e); handle.set_value(Salix::PropertyValue{7}); CHECK(e.u64==2);
    }
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): e.enum_value==3.
    TEST_CASE("batch2947 enum setter ignores mismatched float variant") {
        Batch2647LiveElement e; auto p=batch2647_live_property("enum",Salix::PropertyType::Enum,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->enum_value;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->enum_value=*static_cast<int*>(v);});
        Salix::PropertyHandleLive handle(p,&e); handle.set_value(Salix::PropertyValue{3.5f}); CHECK(e.enum_value==3);
    }
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): e.scalar==doctest::Approx(5.5f).
    TEST_CASE("batch2947 float setter ignores mismatched integer variant") {
        Batch2647LiveElement e; auto p=batch2647_live_property("float",Salix::PropertyType::Float,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->scalar;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->scalar=*static_cast<float*>(v);});
        Salix::PropertyHandleLive handle(p,&e); handle.set_value(Salix::PropertyValue{12}); CHECK(e.scalar==doctest::Approx(5.5f));
    }
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK_FALSE): e.flag.
    TEST_CASE("batch2947 bool setter ignores mismatched integer variant") {
        Batch2647LiveElement e; auto p=batch2647_live_property("bool",Salix::PropertyType::Bool,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->flag;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->flag=*static_cast<bool*>(v);});
        Salix::PropertyHandleLive handle(p,&e); handle.set_value(Salix::PropertyValue{1}); CHECK_FALSE(e.flag);
    }
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): e.text=="old".
    TEST_CASE("batch2947 string setter ignores mismatched boolean variant") {
        Batch2647LiveElement e; auto p=batch2647_live_property("string",Salix::PropertyType::String,
            [](void* x){return &static_cast<Batch2647LiveElement*>(x)->text;},
            [](void* x,void* v){static_cast<Batch2647LiveElement*>(x)->text=*static_cast<std::string*>(v);});
        Salix::PropertyHandleLive handle(p,&e); handle.set_value(Salix::PropertyValue{true}); CHECK(e.text=="old");
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch3347") {
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): e.integer==-3347.
    TEST_CASE("batch3347 repeated integer writes always expose latest live value") {
        Batch1147LiveElement e; auto p=batch1147_property("integer",Salix::PropertyType::Int,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->integer;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->integer=*static_cast<int*>(v);}); Salix::PropertyHandleLive h(p,&e);
        h.set_value(Salix::PropertyValue{1}); h.set_value(Salix::PropertyValue{-3347}); CHECK(e.integer==-3347); CHECK(std::get<int>(h.get_value())==-3347);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<std::uint64_t>(h.get_value())==value.
    TEST_CASE("batch3347 uint64 handle preserves maximum value") {
        Batch1147LiveElement e; auto p=batch1147_property("identifier",Salix::PropertyType::UInt64,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->identifier;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->identifier=*static_cast<std::uint64_t*>(v);}); Salix::PropertyHandleLive h(p,&e);
        const std::uint64_t value=(std::numeric_limits<std::uint64_t>::max)(); h.set_value(Salix::PropertyValue{value}); CHECK(std::get<std::uint64_t>(h.get_value())==value);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): e.scalar==doctest::Approx(-33.47f).
    TEST_CASE("batch3347 float handle preserves negative fractional value") {
        Batch1147LiveElement e; auto p=batch1147_property("scalar",Salix::PropertyType::Float,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->scalar;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->scalar=*static_cast<float*>(v);}); Salix::PropertyHandleLive h(p,&e);
        h.set_value(Salix::PropertyValue{-33.47f}); CHECK(e.scalar==doctest::Approx(-33.47f)); CHECK(std::get<float>(h.get_value())==doctest::Approx(-33.47f));
    }
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): e.text==value.
    TEST_CASE("batch3347 string handle preserves embedded null bytes") {
        Batch1147LiveElement e; auto p=batch1147_property("text",Salix::PropertyType::String,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->text;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->text=*static_cast<std::string*>(v);}); Salix::PropertyHandleLive h(p,&e);
        const std::string value("A\0B3347",7); h.set_value(Salix::PropertyValue{value}); CHECK(e.text==value); CHECK(std::get<std::string>(h.get_value()).size()==value.size());
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Vector2>(h.get_value())==value.
    TEST_CASE("batch3347 Vector2 handle preserves signed fractional coordinates") {
        Batch1147LiveElement e; auto p=batch1147_property("vector2",Salix::PropertyType::Vector2,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->vector2;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->vector2=*static_cast<Salix::Vector2*>(v);}); Salix::PropertyHandleLive h(p,&e);
        const Salix::Vector2 value(-3.347f,99.25f); h.set_value(Salix::PropertyValue{value}); CHECK(std::get<Salix::Vector2>(h.get_value())==value);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Vector3>(h.get_value())==value.
    TEST_CASE("batch3347 Vector3 handle preserves all independently signed coordinates") {
        Batch1147LiveElement e; auto p=batch1147_property("vector3",Salix::PropertyType::Vector3,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->vector3;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->vector3=*static_cast<Salix::Vector3*>(v);}); Salix::PropertyHandleLive h(p,&e);
        const Salix::Vector3 value(-1.f,2.5f,-3.75f); h.set_value(Salix::PropertyValue{value}); CHECK(std::get<Salix::Vector3>(h.get_value())==value);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Point>(h.get_value())==value.
    TEST_CASE("batch3347 Point handle replaces both integer coordinates") {
        Batch1147LiveElement e; auto p=batch1147_property("point",Salix::PropertyType::Point,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->point;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->point=*static_cast<Salix::Point*>(v);}); Salix::PropertyHandleLive h(p,&e);
        const Salix::Point value{-33,47}; h.set_value(Salix::PropertyValue{value}); CHECK(std::get<Salix::Point>(h.get_value())==value);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Color>(h.get_value())==value.
    TEST_CASE("batch3347 Color handle preserves alpha independently of RGB") {
        Batch1147LiveElement e; auto p=batch1147_property("color",Salix::PropertyType::Color,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->color;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->color=*static_cast<Salix::Color*>(v);}); Salix::PropertyHandleLive h(p,&e);
        const Salix::Color value(.9f,.1f,.4f,.3347f); h.set_value(Salix::PropertyValue{value}); CHECK(std::get<Salix::Color>(h.get_value())==value);
    }
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Rect>(h.get_value())==value.
    TEST_CASE("batch3347 Rect handle preserves all four integer channels") {
        Batch1147LiveElement e; auto p=batch1147_property("rect",Salix::PropertyType::Rect,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->rect;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->rect=*static_cast<Salix::Rect*>(v);}); Salix::PropertyHandleLive h(p,&e);
        const Salix::Rect value(-3,4,33,47); h.set_value(Salix::PropertyValue{value}); CHECK(std::get<Salix::Rect>(h.get_value())==value);
    }
    // QA-006 teaching: GlmMat4 getter copies the live 4x4 value, while PropertyHandleLive::set_value intentionally has no matrix write path; no GPU matrix upload occurs.
    // Observable (CHECK): std::get<glm::mat4>(h.get_value())[0][0]==doctest::Approx(3.347f).
    TEST_CASE("batch3347 matrix handle reads latest live storage mutation while remaining write protected") {
        Batch1147LiveElement e; auto p=batch1147_property("matrix",Salix::PropertyType::GlmMat4,[](void* i){return &static_cast<Batch1147LiveElement*>(i)->matrix;},[](void* i,void* v){static_cast<Batch1147LiveElement*>(i)->matrix=*static_cast<glm::mat4*>(v);}); Salix::PropertyHandleLive h(p,&e);
        e.matrix[0][0]=3.347f; CHECK(std::get<glm::mat4>(h.get_value())[0][0]==doctest::Approx(3.347f)); h.set_value(Salix::PropertyValue{glm::mat4(9.f)}); CHECK(e.matrix[0][0]==doctest::Approx(3.347f));
    }
}
TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch3747") {
    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch3747 null integer getter result returns default variant without dereference") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "NullInt3747", Salix::PropertyType::Int,
            [](void*) -> void* { return nullptr; },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch3747 null Vector3 getter result returns default variant without dereference") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "NullVector3747", Salix::PropertyType::Vector3,
            [](void*) -> void* { return nullptr; },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value()) == element.enum_class_value.
    TEST_CASE("batch3747 successful EnumClass getter is invoked exactly once per read") {
        Batch1147LiveElement element;
        int calls = 0;
        auto property = batch1147_property(
            "EnumClass3747", Salix::PropertyType::EnumClass,
            [&](void* instance) -> void* {
                ++calls;
                return &static_cast<Batch1147LiveElement*>(instance)->enum_class_value;
            },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        CHECK(std::get<int>(handle.get_value()) == element.enum_class_value);
        CHECK(calls == 1);
        CHECK(std::get<int>(handle.get_value()) == element.enum_class_value);
        CHECK(calls == 2);
    }

    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): std::get<int>(value) == 0.
    TEST_CASE("batch3747 unsupported Class type returns default without invoking getter") {
        Batch1147LiveElement element;
        int calls = 0;
        auto property = batch1147_property(
            "Class3747", Salix::PropertyType::Class,
            [&](void*) -> void* { ++calls; return &element.integer; },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK(std::get<int>(value) == 0);
        CHECK(calls == 0);
    }

    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): std::get<int>(handle.get_value()) == 0.
    TEST_CASE("batch3747 unsupported Struct type returns default without invoking getter") {
        Batch1147LiveElement element;
        int calls = 0;
        auto property = batch1147_property(
            "Struct3747", Salix::PropertyType::Struct,
            [&](void*) -> void* { ++calls; return &element.integer; },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        CHECK(std::get<int>(handle.get_value()) == 0);
        CHECK(calls == 0);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): value == 0.0f.
    TEST_CASE("batch3747 float handle preserves negative zero sign bit") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "Float3747", Salix::PropertyType::Float,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->scalar; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->scalar = *static_cast<float*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{-0.0f});
        const float value = std::get<float>(handle.get_value());
        CHECK(value == 0.0f);
        CHECK(std::signbit(value));
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::get<std::string>(handle.get_value()) == value.
    TEST_CASE("batch3747 string handle preserves multiline text with embedded null bytes") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "String3747", Salix::PropertyType::String,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->text; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->text = *static_cast<std::string*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const std::string value("line1\0line2\n3747", 16);
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<std::string>(handle.get_value()) == value);
        CHECK(element.text.size() == value.size());
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Point>(handle.get_value()) == value.
    TEST_CASE("batch3747 Point handle preserves signed integer limits") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "Point3747", Salix::PropertyType::Point,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->point; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->point = *static_cast<Salix::Point*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Point value{(std::numeric_limits<int>::min)(), (std::numeric_limits<int>::max)()};
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Point>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Rect>(handle.get_value()) == value.
    TEST_CASE("batch3747 Rect handle preserves signed integer boundary channels") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "Rect3747", Salix::PropertyType::Rect,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->rect; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->rect = *static_cast<Salix::Rect*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Rect value((std::numeric_limits<int>::min)(), -1, 0, (std::numeric_limits<int>::max)());
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Rect>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): roundtrip.b == doctest::Approx(0.5f).
    TEST_CASE("batch3747 Color handle transports nonfinite diagnostic channels without normalization") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "Color3747", Salix::PropertyType::Color,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->color; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->color = *static_cast<Salix::Color*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Color value(
            std::numeric_limits<float>::infinity(),
            -std::numeric_limits<float>::infinity(),
            0.5f,
            -0.0f);
        handle.set_value(Salix::PropertyValue{value});
        const auto roundtrip = std::get<Salix::Color>(handle.get_value());
        CHECK(std::isinf(roundtrip.r));
        CHECK(roundtrip.r > 0.0f);
        CHECK(std::isinf(roundtrip.g));
        CHECK(roundtrip.g < 0.0f);
        CHECK(roundtrip.b == doctest::Approx(0.5f));
        CHECK(std::signbit(roundtrip.a));
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch4147") {
    // QA-006 teaching: PropertyHandle retains the supplied descriptor by value; subsequent get/set operates on the borrowed instance and does not replace metadata.
    // Observable (CHECK): handle.get_contained_type_info() == &contained.
    TEST_CASE("batch4147 contained type metadata pointer is preserved exactly") {
        Batch1147LiveElement element;
        Salix::TypeInfo contained;
        contained.name = "Contained4147";
        auto property = batch1147_property(
            "integer4147", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        property.contained_type_info = &contained;
        Salix::PropertyHandleLive handle(property, &element);
        CHECK(handle.get_contained_type_info() == &contained);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value()) == -4147.
    TEST_CASE("batch4147 existing handle observes external integer storage mutation") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "integer4147external", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        element.integer = -4147;
        CHECK(std::get<int>(handle.get_value()) == -4147);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK_FALSE): std::get<bool>(handle.get_value()).
    TEST_CASE("batch4147 boolean handle supports repeated false true false transitions") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "flag4147", Salix::PropertyType::Bool,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->flag; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->flag = *static_cast<bool*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{false});
        handle.set_value(Salix::PropertyValue{true});
        handle.set_value(Salix::PropertyValue{false});
        CHECK_FALSE(std::get<bool>(handle.get_value()));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): element.enum_class_value == -4147.
    TEST_CASE("batch4147 EnumClass handle roundtrips signed integer storage") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "enumclass4147", Salix::PropertyType::EnumClass,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_class_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_class_value = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{-4147});
        CHECK(element.enum_class_value == -4147);
        CHECK(std::get<int>(handle.get_value()) == -4147);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): element.vector2 == before.
    TEST_CASE("batch4147 Vector2 handle rejects mismatched string write") {
        Batch1147LiveElement element;
        const auto before = element.vector2;
        auto property = batch1147_property(
            "vector24147", Salix::PropertyType::Vector2,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->vector2; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->vector2 = *static_cast<Salix::Vector2*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{std::string("wrong")});
        CHECK(element.vector2 == before);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<std::string>(handle.get_value()) == element.text.
    TEST_CASE("batch4147 string handle observes external multiline replacement") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "text4147", Salix::PropertyType::String,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->text; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->text = *static_cast<std::string*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        element.text = "line one\nline two 4147";
        CHECK(std::get<std::string>(handle.get_value()) == element.text);
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): element.integer == before.
    TEST_CASE("batch4147 missing setter leaves live integer untouched") {
        Batch1147LiveElement element;
        Salix::Property property;
        property.name = "readonly4147";
        property.type = Salix::PropertyType::Int;
        property.get_data = [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; };
        Salix::PropertyHandleLive handle(property, &element);
        const int before = element.integer;
        handle.set_value(Salix::PropertyValue{4147});
        CHECK(element.integer == before);
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch4147 null Color getter safely returns default variant") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "nullcolor4147", Salix::PropertyType::Color,
            [](void*) -> void* { return nullptr; },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: GlmMat4 getter copies the live 4x4 value, while PropertyHandleLive::set_value intentionally has no matrix write path; no GPU matrix upload occurs.
    // Observable (CHECK): std::get<glm::mat4>(handle.get_value())[2][1] == doctest::Approx(41.47f).
    TEST_CASE("batch4147 matrix reads external mutation while matrix setter remains intentionally ignored") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "matrix4147", Salix::PropertyType::GlmMat4,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->matrix; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->matrix = *static_cast<glm::mat4*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        element.matrix[2][1] = 41.47f;
        CHECK(std::get<glm::mat4>(handle.get_value())[2][1] == doctest::Approx(41.47f));
        handle.set_value(Salix::PropertyValue{glm::mat4(9.0f)});
        CHECK(element.matrix[2][1] == doctest::Approx(41.47f));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(integer.get_value()) == 4147.
    TEST_CASE("batch4147 two handles over same instance update independent properties") {
        Batch1147LiveElement element;
        auto int_property = batch1147_property(
            "i4147", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        auto float_property = batch1147_property(
            "f4147", Salix::PropertyType::Float,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->scalar; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->scalar = *static_cast<float*>(value); });
        Salix::PropertyHandleLive integer(int_property, &element);
        Salix::PropertyHandleLive scalar(float_property, &element);
        integer.set_value(Salix::PropertyValue{4147});
        scalar.set_value(Salix::PropertyValue{-4.147f});
        CHECK(std::get<int>(integer.get_value()) == 4147);
        CHECK(std::get<float>(scalar.get_value()) == doctest::Approx(-4.147f));
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch4547") {
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value()) == (std::numeric_limits<int>::min)().
    TEST_CASE("batch4547 integer handle preserves signed minimum and maximum assignments") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "integer4547", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{(std::numeric_limits<int>::min)()});
        CHECK(std::get<int>(handle.get_value()) == (std::numeric_limits<int>::min)());
        handle.set_value(Salix::PropertyValue{(std::numeric_limits<int>::max)()});
        CHECK(std::get<int>(handle.get_value()) == (std::numeric_limits<int>::max)());
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<std::uint64_t>(handle.get_value()) == value.
    TEST_CASE("batch4547 uint64 handle preserves maximum unsigned assignment") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "id4547", Salix::PropertyType::UInt64,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->identifier; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->identifier = *static_cast<std::uint64_t*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = (std::numeric_limits<std::uint64_t>::max)();
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<std::uint64_t>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::isinf(value).
    TEST_CASE("batch4547 float handle transports positive infinity unchanged") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "float4547", Salix::PropertyType::Float,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->scalar; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->scalar = *static_cast<float*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{std::numeric_limits<float>::infinity()});
        const float value = std::get<float>(handle.get_value());
        CHECK(std::isinf(value));
        CHECK(value > 0.0f);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): element.vector3 == value.
    TEST_CASE("batch4547 Vector3 handle copies complete replacement value") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "vector34547", Salix::PropertyType::Vector3,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->vector3; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->vector3 = *static_cast<Salix::Vector3*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Vector3 value(-45.0f, 4.0f, 7.0f);
        handle.set_value(Salix::PropertyValue{value});
        CHECK(element.vector3 == value);
        CHECK(std::get<Salix::Vector3>(handle.get_value()) == value);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): element.color == before.
    TEST_CASE("batch4547 Color handle rejects mismatched Vector2 write") {
        Batch1147LiveElement element;
        const auto before = element.color;
        auto property = batch1147_property(
            "color4547", Salix::PropertyType::Color,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->color; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->color = *static_cast<Salix::Color*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{Salix::Vector2(4.0f, 7.0f)});
        CHECK(element.color == before);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): element.enum_value == -4547.
    TEST_CASE("batch4547 Enum handle roundtrips negative integer storage") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "enum4547", Salix::PropertyType::Enum,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_value = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{-4547});
        CHECK(element.enum_value == -4547);
        CHECK(std::get<int>(handle.get_value()) == -4547);
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch4547 null getter result returns default variant without mutating live state") {
        Batch1147LiveElement element;
        const int before = element.integer;
        auto property = batch1147_property(
            "null4547", Salix::PropertyType::Int,
            [](void*) -> void* { return nullptr; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
        CHECK(element.integer == before);
    }

    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): setter_calls == 0.
    TEST_CASE("batch4547 unsupported Struct setter never invokes supplied setter callback") {
        Batch1147LiveElement element;
        int setter_calls = 0;
        auto property = batch1147_property(
            "struct4547", Salix::PropertyType::Struct,
            {},
            [&](void*, void*) { ++setter_calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{4547});
        CHECK(setter_calls == 0);
    }

    // QA-006 teaching: GlmMat4 getter copies the live 4x4 value, while PropertyHandleLive::set_value intentionally has no matrix write path; no GPU matrix upload occurs.
    // Observable (CHECK): setter_calls == 0.
    TEST_CASE("batch4547 matrix setter remains intentionally disabled even when callback exists") {
        Batch1147LiveElement element;
        int setter_calls = 0;
        auto property = batch1147_property(
            "matrix4547", Salix::PropertyType::GlmMat4,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->matrix; },
            [&](void*, void*) { ++setter_calls; });
        Salix::PropertyHandleLive handle(property, &element);
        const auto before = element.matrix;
        handle.set_value(Salix::PropertyValue{glm::mat4(4.0f)});
        CHECK(setter_calls == 0);
        CHECK(element.matrix == before);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(first_handle.get_value()) == 45.
    TEST_CASE("batch4547 handles bound to separate instances never cross mutate storage") {
        Batch1147LiveElement first;
        Batch1147LiveElement second;
        auto property = batch1147_property(
            "integer4547independent", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive first_handle(property, &first);
        Salix::PropertyHandleLive second_handle(property, &second);
        first_handle.set_value(Salix::PropertyValue{45});
        second_handle.set_value(Salix::PropertyValue{47});
        CHECK(std::get<int>(first_handle.get_value()) == 45);
        CHECK(std::get<int>(second_handle.get_value()) == 47);
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch4747") {
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK_FALSE): std::get<bool>(handle.get_value()).
    TEST_CASE("batch4747 bool handle roundtrips both logical states") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "flag4747", Salix::PropertyType::Bool,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->flag; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->flag = *static_cast<bool*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{true});
        CHECK(std::get<bool>(handle.get_value()));
        handle.set_value(Salix::PropertyValue{false});
        CHECK_FALSE(std::get<bool>(handle.get_value()));
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): restored == value.
    TEST_CASE("batch4747 string handle preserves embedded null bytes") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "text4747", Salix::PropertyType::String,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->text; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->text = *static_cast<std::string*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const std::string value("live\0text4747", 13);
        handle.set_value(Salix::PropertyValue{value});
        const auto restored = std::get<std::string>(handle.get_value());
        CHECK(restored == value);
        CHECK(restored.size() == value.size());
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Vector2>(handle.get_value()) == Salix::Vector2(-47.47f, 74.74f).
    TEST_CASE("batch4747 Vector2 handle copies signed replacement without aliasing caller") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "vector24747", Salix::PropertyType::Vector2,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->vector2; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->vector2 = *static_cast<Salix::Vector2*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        Salix::Vector2 value(-47.47f, 74.74f);
        handle.set_value(Salix::PropertyValue{value});
        value = Salix::Vector2();
        CHECK(std::get<Salix::Vector2>(handle.get_value()) == Salix::Vector2(-47.47f, 74.74f));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Point>(handle.get_value()) == value.
    TEST_CASE("batch4747 Point handle preserves ordinary signed coordinates") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "point4747", Salix::PropertyType::Point,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->point; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->point = *static_cast<Salix::Point*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Point value{-4747, 7474};
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Point>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Rect>(handle.get_value()) == value.
    TEST_CASE("batch4747 Rect handle preserves signed extents exactly") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "rect4747", Salix::PropertyType::Rect,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->rect; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->rect = *static_cast<Salix::Rect*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Rect value{-47, 74, -4747, 7474};
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Rect>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Color>(handle.get_value()) == value.
    TEST_CASE("batch4747 Color handle preserves out of range diagnostic channels") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "color4747", Salix::PropertyType::Color,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->color; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->color = *static_cast<Salix::Color*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Color value(-1.0f, 2.0f, -3.0f, 4.0f);
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Color>(handle.get_value()) == value);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): element.identifier == before.
    TEST_CASE("batch4747 UInt64 handle ignores mismatched signed integer write") {
        Batch1147LiveElement element;
        const auto before = element.identifier;
        auto property = batch1147_property(
            "id4747", Salix::PropertyType::UInt64,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->identifier; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->identifier = *static_cast<std::uint64_t*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{4747});
        CHECK(element.identifier == before);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): element.enum_class_value == before.
    TEST_CASE("batch4747 EnumClass handle ignores mismatched string write") {
        Batch1147LiveElement element;
        const int before = element.enum_class_value;
        auto property = batch1147_property(
            "enumclass4747", Salix::PropertyType::EnumClass,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_class_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_class_value = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{std::string("wrong4747")});
        CHECK(element.enum_class_value == before);
    }

    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): getter_calls == 0.
    TEST_CASE("batch4747 unsupported Class read never invokes supplied getter") {
        Batch1147LiveElement element;
        int getter_calls = 0;
        auto property = batch1147_property(
            "class4747", Salix::PropertyType::Class,
            [&](void*) -> void* { ++getter_calls; return &element.integer; },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK(getter_calls == 0);
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): setter_calls == 0.
    TEST_CASE("batch4747 unsupported Class write never invokes supplied setter") {
        Batch1147LiveElement element;
        int setter_calls = 0;
        auto property = batch1147_property(
            "classwrite4747", Salix::PropertyType::Class,
            {},
            [&](void*, void*) { ++setter_calls; });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{4747});
        CHECK(setter_calls == 0);
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch5247") {
    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): element.integer == 4.
    TEST_CASE("batch5247 integer handle ignores mismatched floating write") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "integer5247", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{5.247f});
        CHECK(element.integer == 4);
    }

    // QA-006 teaching: The bridge tests std::holds_alternative for the declared PropertyType before invoking set_data. A wrong variant is ignored, not coerced into a different type or passed to a void* callback.
    // Observable (CHECK): element.scalar == doctest::Approx(1.5f).
    TEST_CASE("batch5247 float handle ignores mismatched integer write") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "scalar5247", Salix::PropertyType::Float,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->scalar; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->scalar = *static_cast<float*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{5247});
        CHECK(element.scalar == doctest::Approx(1.5f));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK_FALSE): std::get<bool>(handle.get_value()).
    TEST_CASE("batch5247 bool handle supports false true false sequence") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "flag5247", Salix::PropertyType::Bool,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->flag; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->flag = *static_cast<bool*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{true});
        REQUIRE(std::get<bool>(handle.get_value()));
        handle.set_value(Salix::PropertyValue{false});
        CHECK_FALSE(std::get<bool>(handle.get_value()));
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<std::string>(handle.get_value()) == value.
    TEST_CASE("batch5247 string handle preserves multiline whitespace rich value") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "text5247", Salix::PropertyType::String,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->text; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->text = *static_cast<std::string*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const std::string value = "  Batch5247\nLine2\t ";
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<std::string>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Vector3>(handle.get_value()) == value.
    TEST_CASE("batch5247 Vector3 handle preserves signed components exactly") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "vector35247", Salix::PropertyType::Vector3,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->vector3; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->vector3 = *static_cast<Salix::Vector3*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Vector3 value(-5.247f, 14.0f, -7.0f);
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Vector3>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value()) == -5247.
    TEST_CASE("batch5247 enum handle stores signed integer value through generic bridge") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "enum5247", Salix::PropertyType::Enum,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_value = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{-5247});
        CHECK(std::get<int>(handle.get_value()) == -5247);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value()) == 5247.
    TEST_CASE("batch5247 enum class handle stores signed integer value through generic bridge") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "enumclass5247", Salix::PropertyType::EnumClass,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_class_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_class_value = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{5247});
        CHECK(std::get<int>(handle.get_value()) == 5247);
    }

    // QA-006 teaching: GlmMat4 getter copies the live 4x4 value, while PropertyHandleLive::set_value intentionally has no matrix write path; no GPU matrix upload occurs.
    // Observable (CHECK): before[3][0] == doctest::Approx(5.247f).
    TEST_CASE("batch5247 matrix handle reads live matrix but intentionally ignores writes") {
        Batch1147LiveElement element;
        element.matrix[3][0] = 5.247f;
        int setter_calls = 0;
        auto property = batch1147_property(
            "matrix5247", Salix::PropertyType::GlmMat4,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->matrix; },
            [&](void*, void*) { ++setter_calls; });
        Salix::PropertyHandleLive handle(property, &element);
        const auto before = std::get<glm::mat4>(handle.get_value());
        CHECK(before[3][0] == doctest::Approx(5.247f));
        handle.set_value(Salix::PropertyValue{glm::mat4(2.0f)});
        CHECK(setter_calls == 0);
        CHECK(std::get<glm::mat4>(handle.get_value())[3][0] == doctest::Approx(5.247f));
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch5247 null getter result returns default variant without invoking setter") {
        Batch1147LiveElement element;
        int setter_calls = 0;
        auto property = batch1147_property(
            "nullgetter5247", Salix::PropertyType::Int,
            [](void*) -> void* { return nullptr; },
            [&](void*, void*) { ++setter_calls; });
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
        CHECK(setter_calls == 0);
    }

    // QA-006 teaching: PropertyHandle retains the supplied descriptor by value; subsequent get/set operates on the borrowed instance and does not replace metadata.
    // Observable (CHECK): handle.get_name() == "metadata5247".
    TEST_CASE("batch5247 handle metadata remains immutable after live value mutations") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "metadata5247", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        property.hint = Salix::UIHint::ColorEdit;
        property.display_order = 5247;
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{47});
        CHECK(handle.get_name() == "metadata5247");
        CHECK(handle.get_type() == Salix::PropertyType::Int);
        CHECK(handle.get_hint() == Salix::UIHint::ColorEdit);
        CHECK(handle.get_display_order() == 5247);
        CHECK(std::get<int>(handle.get_value()) == 47);
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch5747") {
    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value()) == value.
    TEST_CASE("batch5747 integer handle roundtrips minimum signed value") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "integer5747", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const int value = (std::numeric_limits<int>::min)();
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<int>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<std::uint64_t>(handle.get_value()) == value.
    TEST_CASE("batch5747 uint64 handle roundtrips maximum value") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "id5747", Salix::PropertyType::UInt64,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->identifier; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->identifier = *static_cast<std::uint64_t*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = (std::numeric_limits<std::uint64_t>::max)();
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<std::uint64_t>(handle.get_value()) == value);
    }

    // QA-006 teaching: Null instance or absent callback yields neutral read or ignored write; no borrowed pointer may be dereferenced without the getter result.
    // Observable (CHECK): std::get<std::string>(handle.get_value()) == value.
    TEST_CASE("batch5747 string handle preserves embedded null bytes") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "text5747", Salix::PropertyType::String,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->text; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->text = *static_cast<std::string*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const std::string value("Live\0Batch5747", 14);
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<std::string>(handle.get_value()) == value);
        CHECK(std::get<std::string>(handle.get_value()).size() == value.size());
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Vector2>(handle.get_value()) == value.
    TEST_CASE("batch5747 Vector2 handle preserves signed finite components") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "vector25747", Salix::PropertyType::Vector2,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->vector2; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->vector2 = *static_cast<Salix::Vector2*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Vector2 value(-57.47f, 5.747f);
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Vector2>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): result.x == -57.
    TEST_CASE("batch5747 Point handle preserves signed integer coordinates") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "point5747", Salix::PropertyType::Point,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->point; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->point = *static_cast<Salix::Point*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Point value{-57, 47};
        handle.set_value(Salix::PropertyValue{value});
        const auto result = std::get<Salix::Point>(handle.get_value());
        CHECK(result.x == -57);
        CHECK(result.y == 47);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Color>(handle.get_value()) == value.
    TEST_CASE("batch5747 Color handle preserves all channels") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "color5747", Salix::PropertyType::Color,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->color; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->color = *static_cast<Salix::Color*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Color value(0.57f, 0.47f, 0.25f, 0.75f);
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Color>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<Salix::Rect>(handle.get_value()) == value.
    TEST_CASE("batch5747 Rect handle preserves signed geometry") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "rect5747", Salix::PropertyType::Rect,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->rect; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->rect = *static_cast<Salix::Rect*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        const Salix::Rect value{-57, 47, 574, 7};
        handle.set_value(Salix::PropertyValue{value});
        CHECK(std::get<Salix::Rect>(handle.get_value()) == value);
    }

    // QA-006 teaching: The getter casts the reflected void* only according to declared type, returns a PropertyValue copy, and matching setter passes a temporary typed copy synchronously. Enum and EnumClass use integer alternatives.
    // Observable (CHECK): std::get<int>(handle.get_value()) == -5747.
    TEST_CASE("batch5747 enum class bridge preserves negative integer value") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "enumclass5747", Salix::PropertyType::EnumClass,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->enum_class_value; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->enum_class_value = *static_cast<int*>(value); });
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{-5747});
        CHECK(std::get<int>(handle.get_value()) == -5747);
    }

    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): getter_calls == 0.
    TEST_CASE("batch5747 unsupported Struct access never invokes callbacks") {
        Batch1147LiveElement element;
        int getter_calls = 0;
        int setter_calls = 0;
        auto property = batch1147_property(
            "struct5747", Salix::PropertyType::Struct,
            [&](void*) -> void* { ++getter_calls; return &element.integer; },
            [&](void*, void*) { ++setter_calls; });
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        handle.set_value(Salix::PropertyValue{5747});
        CHECK(getter_calls == 0);
        CHECK(setter_calls == 0);
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: PropertyHandle retains the supplied descriptor by value; subsequent get/set operates on the borrowed instance and does not replace metadata.
    // Observable (CHECK): handle.get_name() == "metadata5747".
    TEST_CASE("batch5747 metadata remains stable after repeated value writes") {
        Batch1147LiveElement element;
        auto property = batch1147_property(
            "metadata5747", Salix::PropertyType::Int,
            [](void* instance) { return &static_cast<Batch1147LiveElement*>(instance)->integer; },
            [](void* instance, void* value) { static_cast<Batch1147LiveElement*>(instance)->integer = *static_cast<int*>(value); });
        property.hint = Salix::UIHint::MultilineText;
        property.display_order = 5747;
        Salix::PropertyHandleLive handle(property, &element);
        handle.set_value(Salix::PropertyValue{57});
        handle.set_value(Salix::PropertyValue{47});
        CHECK(handle.get_name() == "metadata5747");
        CHECK(handle.get_type() == Salix::PropertyType::Int);
        CHECK(handle.get_hint() == Salix::UIHint::MultilineText);
        CHECK(handle.get_display_order() == 5747);
        CHECK(std::get<int>(handle.get_value()) == 47);
    }
}


TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch8478") {
    // QA-006 teaching: Unsupported PropertyType is rejected before invoking a getter; the test-only bypass exercises the final neutral fallback. No setter is installed by the handle for unsupported types.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch8478 invalid property type read reaches live fallback before getter") {
        Batch1147LiveElement element;
        bool getter_called = false;
        auto property = batch1147_property(
            "Invalid8478",
            static_cast<Salix::PropertyType>(8478),
            [&](void*) -> void* {
                getter_called = true;
                return &element.integer;
            },
            {});
        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();
        CHECK_FALSE(getter_called);
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }
}

TEST_SUITE("Salix::reflection::PropertyHandleLiveBatch9378") {
    // QA-006 teaching: The test-only bypass allows an unsupported declared type to reach the getter exactly once, then exercises the final neutral variant fallback; normal unsupported reads reject before callback invocation.
    // Observable (CHECK): getter_calls == 1.
    TEST_CASE("batch9378 bypassed unsupported type guard reaches final getter fallback") {
        Batch1147LiveElement element;
        int getter_calls = 0;
        auto property = batch1147_property(
            "class9378",
            Salix::PropertyType::Class,
            [&](void*) -> void* {
                ++getter_calls;
                return &element.integer;
            },
            {});

        Salix::PropertyHandleLive::set_bypass_type_guard_for_testing(true);
        struct Reset {
            ~Reset() { Salix::PropertyHandleLive::set_bypass_type_guard_for_testing(false); }
        } reset;

        Salix::PropertyHandleLive handle(property, &element);
        const auto value = handle.get_value();

        CHECK(getter_calls == 1);
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }
}
