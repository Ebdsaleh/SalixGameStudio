// QA-006: PropertyHandle is an abstract reflected-property facade; MockPropertyHandle stores an injected PropertyValue without writing a live ECS component or YAML document.
// The handle copies Property metadata at construction. Its TypeInfo* is borrowed and must outlive any use of that pointer; the fake counts get/set virtual calls separately.
#include <doctest.h>
#include <Salix/reflection/PropertyHandle.h>
#include <Tests/SalixEngine/mocking/reflection/MockPropertyHandle.h>
#include <memory>
#include <string>

TEST_SUITE("Salix::reflection::PropertyHandleBatch1547") {
    // QA-006 teaching: PropertyHandle exposes the copied reflected name and PropertyType so a UI client can select a typed editor.
    TEST_CASE("property handle exposes reflected property name and type") {
        Salix::Property property;
        property.name = "health";
        property.type = Salix::PropertyType::Int;
        MockPropertyHandle handle(property, 100);
        CHECK(handle.get_name() == "health");
        CHECK(handle.get_type() == Salix::PropertyType::Int);
    }

    // QA-006 teaching: Contained TypeInfo identity is a borrowed pointer into the caller's metadata; the handle does not clone or own its pointee.
    TEST_CASE("property handle exposes contained type metadata pointer exactly") {
        Salix::TypeInfo contained;
        contained.name = "Nested";
        Salix::Property property;
        property.name = "nested";
        property.type = Salix::PropertyType::Struct;
        property.contained_type_info = &contained;
        MockPropertyHandle handle(property);
        CHECK(handle.get_contained_type_info() == &contained);
        CHECK(handle.get_contained_type_info()->name == "Nested");
    }

    // QA-006 teaching: A scalar property with no contained type must explicitly return nullptr, not an invalid metadata object.
    TEST_CASE("property handle defaults contained type pointer to null") {
        Salix::Property property;
        property.name = "value";
        property.type = Salix::PropertyType::Float;
        MockPropertyHandle handle(property, 1.0f);
        CHECK(handle.get_contained_type_info() == nullptr);
    }

    // QA-006 teaching: UIHint value is copied with Property metadata so an image-file hint survives handle construction.
    TEST_CASE("property handle exposes UI hint from copied metadata") {
        Salix::Property property;
        property.name = "texture";
        property.type = Salix::PropertyType::String;
        property.hint = Salix::UIHint::ImageFile;
        MockPropertyHandle handle(property, std::string("sprite.png"));
        CHECK(handle.get_hint() == Salix::UIHint::ImageFile);
    }

    // QA-006 teaching: Read-only property flag is public metadata; the isolated fake does not exercise production write enforcement.
    TEST_CASE("property handle read only flag is transported from property metadata") {
        Salix::Property property;
        property.name = "matrix";
        property.type = Salix::PropertyType::GlmMat4;
        property.is_read_only = true;
        MockPropertyHandle handle(property, glm::mat4(1.0f));
        CHECK(handle.is_read_only());
    }

    // QA-006 teaching: Display-order priority, including negative values, is forwarded exactly for deterministic UI sorting.
    TEST_CASE("property handle display order preserves custom priority") {
        Salix::Property property;
        property.name = "position";
        property.type = Salix::PropertyType::Vector3;
        property.display_order = -25;
        MockPropertyHandle handle(property, Salix::Vector3{});
        CHECK(handle.get_display_order() == -25);
    }

    // QA-006 teaching: get_value virtual dispatch returns the stored typed variant and records the access count.
    TEST_CASE("property handle value getter returns stored variant and records access") {
        Salix::Property property;
        property.name = "enabled";
        property.type = Salix::PropertyType::Bool;
        MockPropertyHandle handle(property, true);
        const Salix::PropertyValue value = handle.get_value();
        CHECK(std::holds_alternative<bool>(value));
        CHECK(std::get<bool>(value));
        CHECK(handle.get_calls == 1);
    }

    // QA-006 teaching: set_value on the fake replaces stored variant and increments setter accounting; no live property is altered.
    TEST_CASE("property handle setter replaces variant type and value") {
        Salix::Property property;
        property.name = "dynamic";
        property.type = Salix::PropertyType::String;
        MockPropertyHandle handle(property, std::string("before"));
        handle.set_value(std::string("after"));
        const auto value = handle.get_value();
        CHECK(handle.set_calls == 1);
        CHECK(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value) == "after");
    }

    // QA-006 teaching: Metadata is held as an immutable copy: later mutations of the original Property descriptor must not change name, type, hint or order.
    TEST_CASE("property handle copies property metadata at construction") {
        Salix::Property property;
        property.name = "original";
        property.type = Salix::PropertyType::Int;
        property.hint = Salix::UIHint::None;
        property.display_order = 10;
        MockPropertyHandle handle(property, 7);

        property.name = "mutated source";
        property.type = Salix::PropertyType::Float;
        property.hint = Salix::UIHint::ColorEdit;
        property.display_order = 99;

        CHECK(handle.get_name() == "original");
        CHECK(handle.get_type() == Salix::PropertyType::Int);
        CHECK(handle.get_hint() == Salix::UIHint::None);
        CHECK(handle.get_display_order() == 10);
    }

    // QA-006 teaching: A unique_ptr<PropertyHandle> must virtually destroy the concrete fake and keep metadata accessible while alive.
    TEST_CASE("property handle supports polymorphic destruction through base ownership") {
        Salix::Property property;
        property.name = "owned";
        property.type = Salix::PropertyType::UInt64;
        std::unique_ptr<Salix::PropertyHandle> handle =
            std::make_unique<MockPropertyHandle>(property, uint64_t{42});
        REQUIRE(handle != nullptr);
        CHECK(handle->get_name() == "owned");
        CHECK(std::get<uint64_t>(handle->get_value()) == 42u);
    }
}
