// QA-006 suite contract: ByteMirror owns process-wide type/constructor metadata. Flattened property lists visit derived fields before ancestor fields. Factory results are newly allocated Elements; live handles borrow Element, YAML handles borrow the node; neither owns the target. Tests of custom reflection and canonical built-ins are registry/typed property contracts, not gameplay or scripting acceptance.
#include <doctest.h>
#include <Salix/reflection/ByteMirror.h>
#include <Salix/reflection/PropertyHandle.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/BoxCollider.h>
#include <Salix/ecs/CppScript.h>
#include <Salix/math/Point.h>
#include <Salix/math/Rect.h>
#include <yaml-cpp/yaml.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include <optional>

namespace {
class Batch1147UnregisteredElement : public Salix::Element {
public:
    const char* get_class_name() const override { return "Batch1147UnregisteredElement"; }
};

bool batch1147_has_property(const std::vector<Salix::Property>& properties, const std::string& name) {
    return std::any_of(properties.begin(), properties.end(), [&](const Salix::Property& property) {
        return property.name == name;
    });
}
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch1147") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): element->name == "Element".
    TEST_CASE("register all types exposes canonical base and concrete reflection records") {
        Salix::ByteMirror::register_all_types();
        const auto* element = Salix::ByteMirror::get_type_info(typeid(Salix::Element));
        const auto* transform = Salix::ByteMirror::get_type_info(typeid(Salix::Transform));
        const auto* sprite = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        const auto* camera = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        REQUIRE(element != nullptr);
        REQUIRE(transform != nullptr);
        REQUIRE(sprite != nullptr);
        REQUIRE(camera != nullptr);
        CHECK(element->name == "Element");
        CHECK(transform->name == "Transform");
        CHECK(sprite->name == "Sprite2D");
        CHECK(camera->name == "Camera");
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("") == nullptr.
    TEST_CASE("name lookup rejects empty and unknown names while finding registered types") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info_by_name("") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("Batch1147MissingType") == nullptr);
        const auto* transform = Salix::ByteMirror::get_type_info_by_name("Transform");
        REQUIRE(transform != nullptr);
        CHECK(transform->type_index.has_value());
        CHECK(*transform->type_index == std::type_index(typeid(Salix::Transform)));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): properties.front().name == "position".
    TEST_CASE("transform reflection inherits Element properties after its own transform fields") {
        Salix::ByteMirror::register_all_types();
        const auto* transform = Salix::ByteMirror::get_type_info(typeid(Salix::Transform));
        REQUIRE(transform != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(transform);
        CHECK(batch1147_has_property(properties, "position"));
        CHECK(batch1147_has_property(properties, "rotation"));
        CHECK(batch1147_has_property(properties, "scale"));
        CHECK(batch1147_has_property(properties, "id"));
        CHECK(batch1147_has_property(properties, "name"));
        CHECK(batch1147_has_property(properties, "visible"));
        REQUIRE(properties.size() >= 6);
        CHECK(properties.front().name == "position");
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): std::find(sprite->derived_properties.begin(), sprite->derived_properties.end(), "width") != sprite->derived_properties.end().
    TEST_CASE("sprite reflection advertises derived dimensions and inherited element identity") {
        Salix::ByteMirror::register_all_types();
        const auto* sprite = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        REQUIRE(sprite != nullptr);
        CHECK(std::find(sprite->derived_properties.begin(), sprite->derived_properties.end(), "width") != sprite->derived_properties.end());
        CHECK(std::find(sprite->derived_properties.begin(), sprite->derived_properties.end(), "height") != sprite->derived_properties.end());
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(sprite);
        CHECK(batch1147_has_property(properties, "texture_path"));
        CHECK(batch1147_has_property(properties, "width"));
        CHECK(batch1147_has_property(properties, "height"));
        CHECK(batch1147_has_property(properties, "name"));
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::Transform*>(transform.get()) != nullptr.
    TEST_CASE("registered element constructors create the requested concrete runtime types") {
        Salix::ByteMirror::register_all_types();
        std::unique_ptr<Salix::Element> transform(Salix::ByteMirror::create_element_by_name("Transform"));
        std::unique_ptr<Salix::Element> sprite(Salix::ByteMirror::create_element_by_name("Sprite2D"));
        std::unique_ptr<Salix::Element> camera(Salix::ByteMirror::create_element_by_name("Camera"));
        std::unique_ptr<Salix::Element> collider(Salix::ByteMirror::create_element_by_name("BoxCollider"));
        std::unique_ptr<Salix::Element> script(Salix::ByteMirror::create_element_by_name("CppScript"));
        CHECK(dynamic_cast<Salix::Transform*>(transform.get()) != nullptr);
        CHECK(dynamic_cast<Salix::Sprite2D*>(sprite.get()) != nullptr);
        CHECK(dynamic_cast<Salix::Camera*>(camera.get()) != nullptr);
        CHECK(dynamic_cast<Salix::BoxCollider*>(collider.get()) != nullptr);
        CHECK(dynamic_cast<Salix::CppScript*>(script.get()) != nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): Salix::ByteMirror::create_element_by_name("Batch1147UnknownConstructor") == nullptr.
    TEST_CASE("constructor registry returns null for unknown names and supports custom constructors") {
        CHECK(Salix::ByteMirror::create_element_by_name("Batch1147UnknownConstructor") == nullptr);
        Salix::ByteMirror::register_constructor(
            "Batch1147Custom",
            []() -> Salix::Element* { return new Batch1147UnregisteredElement(); });
        std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name("Batch1147Custom"));
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Batch1147UnregisteredElement*>(created.get()) != nullptr);
        CHECK(std::string(created->get_class_name()) == "Batch1147UnregisteredElement");
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): Salix::ByteMirror::create_handles_for(nullptr).empty().
    TEST_CASE("live handle creation rejects null and unregistered dynamic element types") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::create_handles_for(nullptr).empty());
        Batch1147UnregisteredElement unregistered;
        CHECK(Salix::ByteMirror::create_handles_for(&unregistered).empty());
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::find(names.begin(), names.end(), "position") != names.end().
    TEST_CASE("live handle creation for Transform includes own and inherited property handles") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        auto handles = Salix::ByteMirror::create_handles_for(&transform);
        REQUIRE(handles.size() >= 6);
        std::vector<std::string> names;
        for (const auto& handle : handles) {
            REQUIRE(handle != nullptr);
            names.push_back(handle->get_name());
        }
        CHECK(std::find(names.begin(), names.end(), "position") != names.end());
        CHECK(std::find(names.begin(), names.end(), "rotation") != names.end());
        CHECK(std::find(names.begin(), names.end(), "scale") != names.end());
        CHECK(std::find(names.begin(), names.end(), "id") != names.end());
        CHECK(std::find(names.begin(), names.end(), "name") != names.end());
        CHECK(std::find(names.begin(), names.end(), "visible") != names.end());
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK_FALSE): std::get<bool>(visible).
    TEST_CASE("property value lookup reads inherited Element identity name and visibility") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        transform.set_name("PlayerTransform");
        transform.set_visibility(false);
        const auto name = Salix::ByteMirror::get_property_value(&transform, "name");
        const auto visible = Salix::ByteMirror::get_property_value(&transform, "visible");
        const auto identifier = Salix::ByteMirror::get_property_value(&transform, "id");
        CHECK(std::get<std::string>(name) == "PlayerTransform");
        CHECK_FALSE(std::get<bool>(visible));
        CHECK(std::get<std::uint64_t>(identifier) == transform.get_id().get_value());
        CHECK(std::get<int>(Salix::ByteMirror::get_property_value(nullptr, "name")) == 0);
        CHECK(std::get<int>(Salix::ByteMirror::get_property_value(&transform, "missing")) == 0);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (REQUIRE_MESSAGE): element != nullptr, "Factory failed to create ", name.
    TEST_CASE("factory class names match their canonical reflection registration keys") {
        Salix::ByteMirror::register_all_types();
        const char* names[] = {"Transform", "Sprite2D", "Camera", "BoxCollider", "CppScript"};

        for (const char* name : names) {
            std::unique_ptr<Salix::Element> element(Salix::ByteMirror::create_element_by_name(name));
            REQUIRE_MESSAGE(element != nullptr, "Factory failed to create ", name);
            CHECK(std::string(element->get_class_name()) == name);
        }
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): transform->ancestor->name == "Element".
    TEST_CASE("Transform TypeInfo explicitly links Element as its reflection ancestor") {
        Salix::ByteMirror::register_all_types();
        const Salix::TypeInfo* transform = Salix::ByteMirror::get_type_info_by_name("Transform");
        REQUIRE(transform != nullptr);
        REQUIRE(transform->ancestor != nullptr);
        CHECK(transform->ancestor->name == "Element");
        REQUIRE(transform->ancestor->type_index.has_value());
        CHECK(*transform->ancestor->type_index == std::type_index(typeid(Salix::Element)));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): position.x == doctest::Approx(10.0f).
    TEST_CASE("Transform reflected position returns the current Vector3 value") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        transform.set_position({10.0f, 20.0f, 30.0f});

        const Salix::PropertyValue value =
            Salix::ByteMirror::get_property_value(&transform, "position");

        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        const Salix::Vector3 position = std::get<Salix::Vector3>(value);
        CHECK(position.x == doctest::Approx(10.0f));
        CHECK(position.y == doctest::Approx(20.0f));
        CHECK(position.z == doctest::Approx(30.0f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Vector3>(value) == Salix::Vector3(4.0f, 5.0f, 6.0f).
    TEST_CASE("Transform position live handle exposes the current Vector3 through type erasure") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        transform.set_position({4.0f, 5.0f, 6.0f});
        auto handles = Salix::ByteMirror::create_handles_for(&transform);

        auto it = std::find_if(handles.begin(), handles.end(), [](const auto& handle) {
            return handle && handle->get_name() == "position";
        });

        REQUIRE(it != handles.end());
        const Salix::PropertyValue value = (*it)->get_value();
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        CHECK(std::get<Salix::Vector3>(value) == Salix::Vector3(4.0f, 5.0f, 6.0f));
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): it->type == Salix::PropertyType::EnumClass.
    TEST_CASE("Camera projection mode reflection carries EnumClass metadata for ProjectionMode") {
        Salix::ByteMirror::register_all_types();
        const Salix::TypeInfo* camera = Salix::ByteMirror::get_type_info_by_name("Camera");
        REQUIRE(camera != nullptr);

        const auto properties = Salix::ByteMirror::get_all_properties_for_type(camera);
        const auto it = std::find_if(properties.begin(), properties.end(), [](const Salix::Property& property) {
            return property.name == "projection_mode";
        });

        REQUIRE(it != properties.end());
        CHECK(it->type == Salix::PropertyType::EnumClass);
        REQUIRE(it->contained_type_info != nullptr);
        CHECK(it->contained_type_info->name == "Salix::ProjectionMode");
        REQUIRE(it->contained_type_info->type_index.has_value());
        CHECK(*it->contained_type_info->type_index == std::type_index(typeid(Salix::ProjectionMode)));
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): it->type == Salix::PropertyType::String.
    TEST_CASE("Sprite2D texture path reflection carries the ImageFile UI hint") {
        Salix::ByteMirror::register_all_types();
        const Salix::TypeInfo* sprite = Salix::ByteMirror::get_type_info_by_name("Sprite2D");
        REQUIRE(sprite != nullptr);

        const auto properties = Salix::ByteMirror::get_all_properties_for_type(sprite);
        const auto it = std::find_if(properties.begin(), properties.end(), [](const Salix::Property& property) {
            return property.name == "texture_path";
        });

        REQUIRE(it != properties.end());
        CHECK(it->type == Salix::PropertyType::String);
        CHECK(it->hint == Salix::UIHint::ImageFile);
        CHECK_FALSE(it->is_read_only);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<int>((*it)->get_value()) == 0.
    TEST_CASE("Sprite2D derived width is read only and ignores attempted handle writes") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        REQUIRE(sprite.get_texture_width() == 0);

        auto handles = Salix::ByteMirror::create_handles_for(&sprite);
        auto it = std::find_if(handles.begin(), handles.end(), [](const auto& handle) {
            return handle && handle->get_name() == "width";
        });

        REQUIRE(it != handles.end());
        CHECK((*it)->is_read_only());
        CHECK(std::get<int>((*it)->get_value()) == 0);
        (*it)->set_value(Salix::PropertyValue{999});
        CHECK(sprite.get_texture_width() == 0);
        CHECK(std::get<int>(Salix::ByteMirror::get_property_value(&sprite, "width")) == 0);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): before[0][0] == doctest::Approx(1.0f).
    TEST_CASE("Camera view matrix live handle ignores writes to the read only reflected matrix") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;

        auto handles = Salix::ByteMirror::create_handles_for(&camera);
        auto it = std::find_if(handles.begin(), handles.end(), [](const auto& handle) {
            return handle && handle->get_name() == "view_matrix";
        });

        REQUIRE(it != handles.end());
        const auto before = std::get<glm::mat4>((*it)->get_value());
        CHECK(before[0][0] == doctest::Approx(1.0f));

        (*it)->set_value(Salix::PropertyValue{glm::mat4(2.0f)});

        const auto after =
            std::get<glm::mat4>(Salix::ByteMirror::get_property_value(&camera, "view_matrix"));
        CHECK(after[0][0] == doctest::Approx(1.0f));
        CHECK(after[1][1] == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): camera.get_projection_mode() == Salix::ProjectionMode::Orthographic.
    TEST_CASE("Camera projection mode live handle writes the reflected Orthographic enum value") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        auto handles = Salix::ByteMirror::create_handles_for(&camera);

        auto it = std::find_if(handles.begin(), handles.end(), [](const auto& handle) {
            return handle && handle->get_name() == "projection_mode";
        });

        REQUIRE(it != handles.end());
        const int orthographic = static_cast<int>(Salix::ProjectionMode::Orthographic);
        (*it)->set_value(Salix::PropertyValue{orthographic});
        CHECK(camera.get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(std::get<int>((*it)->get_value()) == orthographic);
    }

    // QA-006 teaching: YAML handle construction looks up registered property metadata and existing authored keys; unknown type/absent key must not invent reflected fields. Handles borrow the node.
    // Observable (CHECK): std::find(names.begin(), names.end(), "name") != names.end().
    TEST_CASE("YAML handle creation selects known present properties and skips unknown elements") {
        Salix::ByteMirror::register_all_types();
        YAML::Node entity;
        YAML::Node transform_properties;
        transform_properties["name"] = "YamlTransform";
        transform_properties["visible"] = true;
        YAML::Node position;
        position["x"] = 1.0f;
        position["y"] = 2.0f;
        position["z"] = 3.0f;
        transform_properties["position"] = position;
        YAML::Node transform_wrapper;
        transform_wrapper["Transform"] = transform_properties;
        entity["elements"].push_back(transform_wrapper);

        YAML::Node unknown_properties;
        unknown_properties["anything"] = 1;
        YAML::Node unknown_wrapper;
        unknown_wrapper["Batch1147Unknown"] = unknown_properties;
        entity["elements"].push_back(unknown_wrapper);

        auto handles = Salix::ByteMirror::create_handles_for_yaml(&entity);
        REQUIRE(handles.size() == 3);
        std::vector<std::string> names;
        for (const auto& handle : handles) {
            REQUIRE(handle != nullptr);
            names.push_back(handle->get_name());
        }
        CHECK(std::find(names.begin(), names.end(), "name") != names.end());
        CHECK(std::find(names.begin(), names.end(), "visible") != names.end());
        CHECK(std::find(names.begin(), names.end(), "position") != names.end());

        YAML::Node empty_entity;
        CHECK(Salix::ByteMirror::create_handles_for_yaml(nullptr).empty());
        CHECK(Salix::ByteMirror::create_handles_for_yaml(&empty_entity).empty());
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch2347") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (REQUIRE): Salix::ByteMirror::get_type_info_by_name("Transform")!=nullptr.
    TEST_CASE("batch2347 repeated register all types remains idempotently queryable") {
        Salix::ByteMirror::register_all_types(); Salix::ByteMirror::register_all_types();
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Transform")!=nullptr);
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Sprite2D")!=nullptr);
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Camera")!=nullptr);
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("BoxCollider")!=nullptr);
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("CppScript")!=nullptr);
    }
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): info->ancestor->name=="Element".
    TEST_CASE("batch2347 BoxCollider reflection links Element ancestor and size property") {
        Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info_by_name("BoxCollider"); REQUIRE(info!=nullptr); REQUIRE(info->ancestor!=nullptr); CHECK(info->ancestor->name=="Element");
        const auto props=Salix::ByteMirror::get_all_properties_for_type(info); CHECK(batch1147_has_property(props,"size")); CHECK(batch1147_has_property(props,"id")); CHECK(batch1147_has_property(props,"name")); CHECK(batch1147_has_property(props,"visible"));
    }
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info!=nullptr.
    TEST_CASE("batch2347 CppScript reflection includes script name and inherited element properties") {
        Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info_by_name("CppScript"); REQUIRE(info!=nullptr);
        const auto props=Salix::ByteMirror::get_all_properties_for_type(info); CHECK(batch1147_has_property(props,"script_name")); CHECK(batch1147_has_property(props,"name")); CHECK(batch1147_has_property(props,"visible")); CHECK(batch1147_has_property(props,"id"));
    }
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): Salix::ByteMirror::get_all_properties_for_type(nullptr).empty().
    TEST_CASE("batch2347 null TypeInfo produces an empty flattened property list") {
        CHECK(Salix::ByteMirror::get_all_properties_for_type(nullptr).empty());
    }
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::find(names.begin(),names.end(),"size")!=names.end().
    TEST_CASE("batch2347 BoxCollider live handles expose size and inherited metadata") {
        Salix::ByteMirror::register_all_types(); Salix::BoxCollider collider; auto handles=Salix::ByteMirror::create_handles_for(&collider); std::vector<std::string> names;
        for(const auto& h:handles){REQUIRE(h!=nullptr); names.push_back(h->get_name());}
        CHECK(std::find(names.begin(),names.end(),"size")!=names.end()); CHECK(std::find(names.begin(),names.end(),"name")!=names.end()); CHECK(std::find(names.begin(),names.end(),"visible")!=names.end());
    }
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Vector3>(value)==Salix::Vector3(2.f,4.f,8.f).
    TEST_CASE("batch2347 BoxCollider reflected size follows live object mutation") {
        Salix::ByteMirror::register_all_types(); Salix::BoxCollider collider; collider.set_size(Salix::Vector3(2.f,4.f,8.f));
        const auto value=Salix::ByteMirror::get_property_value(&collider,"size"); REQUIRE(std::holds_alternative<Salix::Vector3>(value)); CHECK(std::get<Salix::Vector3>(value)==Salix::Vector3(2.f,4.f,8.f));
    }
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): script.get_script_name()=="Batch2347Script".
    TEST_CASE("batch2347 CppScript script name can be changed through reflected live handle") {
        Salix::ByteMirror::register_all_types(); Salix::CppScript script; auto handles=Salix::ByteMirror::create_handles_for(&script);
        auto it=std::find_if(handles.begin(),handles.end(),[](const auto& h){return h&&h->get_name()=="script_name";}); REQUIRE(it!=handles.end());
        (*it)->set_value(Salix::PropertyValue{std::string("Batch2347Script")}); CHECK(script.get_script_name()=="Batch2347Script"); CHECK(std::get<std::string>((*it)->get_value())=="Batch2347Script");
    }
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<int>(value)==static_cast<int>(Salix::ProjectionMode::Orthographic).
    TEST_CASE("batch2347 Camera projection mode property value reflects latest enum selection") {
        Salix::ByteMirror::register_all_types(); Salix::Camera camera; camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto value=Salix::ByteMirror::get_property_value(&camera,"projection_mode"); REQUIRE(std::holds_alternative<int>(value)); CHECK(std::get<int>(value)==static_cast<int>(Salix::ProjectionMode::Orthographic));
    }
    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): Salix::ByteMirror::create_element_by_name("")==nullptr.
    TEST_CASE("batch2347 empty and unknown constructor names return null") {
        Salix::ByteMirror::register_all_types(); CHECK(Salix::ByteMirror::create_element_by_name("")==nullptr); CHECK(Salix::ByteMirror::create_element_by_name("Batch2347Missing")==nullptr);
    }
    // QA-006 teaching: YAML handle construction looks up registered property metadata and existing authored keys; unknown type/absent key must not invent reflected fields. Handles borrow the node.
    // Observable (CHECK): std::find(names.begin(),names.end(),"name")!=names.end().
    TEST_CASE("batch2347 YAML BoxCollider handles include only properties present in node") {
        Salix::ByteMirror::register_all_types(); YAML::Node entity,properties; properties["name"]="YamlCollider"; properties["size"]["x"]=1.f; properties["size"]["y"]=2.f; properties["size"]["z"]=3.f; YAML::Node wrapper; wrapper["BoxCollider"]=properties; entity["elements"].push_back(wrapper);
        auto handles=Salix::ByteMirror::create_handles_for_yaml(&entity); std::vector<std::string> names; for(const auto& h:handles){REQUIRE(h!=nullptr); names.push_back(h->get_name());}
        CHECK(std::find(names.begin(),names.end(),"name")!=names.end()); CHECK(std::find(names.begin(),names.end(),"size")!=names.end()); CHECK(std::find(names.begin(),names.end(),"visible")==names.end());
    }
}

namespace {
class Batch2647UnregisteredElement final : public Salix::Element {
public:
    const char* get_class_name() const override { return "Batch2647UnregisteredElement"; }
};
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch2647") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): info->name=="Element".
    TEST_CASE("batch2647 registered Element type is retrievable directly by type index") {
        Salix::ByteMirror::register_all_types();
        const auto* info=Salix::ByteMirror::get_type_info(typeid(Salix::Element));
        REQUIRE(info!=nullptr); CHECK(info->name=="Element"); CHECK(info->ancestor==nullptr);
    }
    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): Salix::ByteMirror::get_type_info(typeid(int))==nullptr.
    TEST_CASE("batch2647 unknown native type has no reflection metadata") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info(typeid(int))==nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Batch2647UnregisteredElement))==nullptr);
    }
    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("transform")==nullptr.
    TEST_CASE("batch2647 type name lookup is exact and case sensitive") {
        Salix::ByteMirror::register_all_types();
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Transform")!=nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("transform")==nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name(" Transform ")==nullptr);
    }
    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): std::string(created->get_class_name())=="Transform".
    TEST_CASE("batch2647 custom constructor registration creates requested concrete element") {
        Salix::ByteMirror::register_constructor("Batch2647Custom",[]()->Salix::Element*{return new Salix::Transform();});
        std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name("Batch2647Custom"));
        REQUIRE(created!=nullptr); CHECK(std::string(created->get_class_name())=="Transform");
    }
    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): std::string(first->get_class_name())=="Transform".
    TEST_CASE("batch2647 constructor registration replacement affects future objects only") {
        Salix::ByteMirror::register_constructor("Batch2647Replace",[]()->Salix::Element*{return new Salix::Transform();});
        std::unique_ptr<Salix::Element> first(Salix::ByteMirror::create_element_by_name("Batch2647Replace")); REQUIRE(first!=nullptr);
        Salix::ByteMirror::register_constructor("Batch2647Replace",[]()->Salix::Element*{return new Salix::BoxCollider();});
        std::unique_ptr<Salix::Element> second(Salix::ByteMirror::create_element_by_name("Batch2647Replace")); REQUIRE(second!=nullptr);
        CHECK(std::string(first->get_class_name())=="Transform"); CHECK(std::string(second->get_class_name())=="BoxCollider");
    }
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): Salix::ByteMirror::create_handles_for(nullptr).empty().
    TEST_CASE("batch2647 live handle creation rejects null and unregistered instances") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::create_handles_for(nullptr).empty());
        Batch2647UnregisteredElement custom;
        CHECK(Salix::ByteMirror::create_handles_for(&custom).empty());
    }
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): props[0].name=="position".
    TEST_CASE("batch2647 flattened Transform properties include own fields before inherited fields") {
        Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info_by_name("Transform"); REQUIRE(info!=nullptr);
        const auto props=Salix::ByteMirror::get_all_properties_for_type(info); REQUIRE(props.size()>=6);
        CHECK(props[0].name=="position"); CHECK(props[1].name=="rotation"); CHECK(props[2].name=="scale");
        CHECK(batch1147_has_property(props,"id")); CHECK(batch1147_has_property(props,"name")); CHECK(batch1147_has_property(props,"visible"));
    }
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<float>(Salix::ByteMirror::get_property_value(&sprite,"local_rotation"))==doctest::Approx(73.5f).
    TEST_CASE("batch2647 reflected Sprite2D scalar values track latest live mutations") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D sprite;
        sprite.set_local_rotation(73.5f); sprite.set_sorting_layer(-2647); sprite.set_flip_h(true);
        CHECK(std::get<float>(Salix::ByteMirror::get_property_value(&sprite,"local_rotation"))==doctest::Approx(73.5f));
        CHECK(std::get<int>(Salix::ByteMirror::get_property_value(&sprite,"sorting_layer"))==-2647);
        CHECK(std::get<bool>(Salix::ByteMirror::get_property_value(&sprite,"flip_h")));
    }
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK_FALSE): std::get<bool>(Salix::ByteMirror::get_property_value(&sprite,"visible")).
    TEST_CASE("batch2647 reflected inherited Element values remain visible on Sprite2D") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D sprite; sprite.set_name("Sprite2647"); sprite.set_visibility(false);
        CHECK(std::get<std::string>(Salix::ByteMirror::get_property_value(&sprite,"name"))=="Sprite2647");
        CHECK_FALSE(std::get<bool>(Salix::ByteMirror::get_property_value(&sprite,"visible")));
        CHECK(std::get<std::uint64_t>(Salix::ByteMirror::get_property_value(&sprite,"id"))==sprite.get_id().get_value());
    }
    // QA-006 teaching: YAML handle construction looks up registered property metadata and existing authored keys; unknown type/absent key must not invent reflected fields. Handles borrow the node.
    // Observable (CHECK): handles[0]->get_name()=="name".
    TEST_CASE("batch2647 YAML handle creation skips registered properties absent from node") {
        Salix::ByteMirror::register_all_types(); YAML::Node entity,properties,wrapper;
        properties["name"]="OnlyName2647"; wrapper["Transform"]=properties; entity["elements"].push_back(wrapper);
        auto handles=Salix::ByteMirror::create_handles_for_yaml(&entity); REQUIRE(handles.size()==1); REQUIRE(handles[0]!=nullptr); CHECK(handles[0]->get_name()=="name");
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch2947") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("Transform")!=nullptr.
    TEST_CASE("batch2947 repeated register all types remains idempotently queryable") {
        Salix::ByteMirror::register_all_types(); Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info_by_name("Transform")!=nullptr); CHECK(Salix::ByteMirror::get_type_info_by_name("Sprite2D")!=nullptr);
    }
    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::Transform*>(created.get())!=nullptr.
    TEST_CASE("batch2947 registered Transform constructor creates concrete transform") {
        Salix::ByteMirror::register_all_types(); std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name("Transform"));
        REQUIRE(created!=nullptr); CHECK(dynamic_cast<Salix::Transform*>(created.get())!=nullptr);
    }
    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::BoxCollider*>(created.get())!=nullptr.
    TEST_CASE("batch2947 registered BoxCollider constructor creates concrete collider") {
        Salix::ByteMirror::register_all_types(); std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name("BoxCollider"));
        REQUIRE(created!=nullptr); CHECK(dynamic_cast<Salix::BoxCollider*>(created.get())!=nullptr);
    }
    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::Sprite2D*>(created.get())!=nullptr.
    TEST_CASE("batch2947 registered Sprite2D constructor creates concrete sprite") {
        Salix::ByteMirror::register_all_types(); std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name("Sprite2D"));
        REQUIRE(created!=nullptr); CHECK(dynamic_cast<Salix::Sprite2D*>(created.get())!=nullptr);
    }
    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::CppScript*>(created.get())!=nullptr.
    TEST_CASE("batch2947 registered CppScript constructor creates concrete script") {
        Salix::ByteMirror::register_all_types(); std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name("CppScript"));
        REQUIRE(created!=nullptr); CHECK(dynamic_cast<Salix::CppScript*>(created.get())!=nullptr);
    }
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info!=nullptr.
    TEST_CASE("batch2947 Element flattened properties expose id name and visible") {
        Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info_by_name("Element"); REQUIRE(info!=nullptr);
        const auto props=Salix::ByteMirror::get_all_properties_for_type(info); CHECK(batch1147_has_property(props,"id")); CHECK(batch1147_has_property(props,"name")); CHECK(batch1147_has_property(props,"visible"));
    }
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info!=nullptr.
    TEST_CASE("batch2947 Transform flattened properties include local transform and inherited metadata") {
        Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info_by_name("Transform"); REQUIRE(info!=nullptr);
        const auto props=Salix::ByteMirror::get_all_properties_for_type(info); CHECK(batch1147_has_property(props,"position")); CHECK(batch1147_has_property(props,"rotation")); CHECK(batch1147_has_property(props,"scale")); CHECK(batch1147_has_property(props,"name"));
    }
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::find(names.begin(),names.end(),"position")!=names.end().
    TEST_CASE("batch2947 live Transform handles contain each editable local transform property") {
        Salix::ByteMirror::register_all_types(); Salix::Transform transform; const auto handles=Salix::ByteMirror::create_handles_for(&transform); std::vector<std::string> names;
        for(const auto& handle:handles){REQUIRE(handle!=nullptr); names.push_back(handle->get_name());}
        CHECK(std::find(names.begin(),names.end(),"position")!=names.end()); CHECK(std::find(names.begin(),names.end(),"rotation")!=names.end()); CHECK(std::find(names.begin(),names.end(),"scale")!=names.end());
    }
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Vector3>(value)==Salix::Vector3(29.f,47.f,-3.f).
    TEST_CASE("batch2947 reflected Transform position follows latest live mutation") {
        Salix::ByteMirror::register_all_types(); Salix::Transform transform; transform.set_position(Salix::Vector3(29.f,47.f,-3.f));
        const auto value=Salix::ByteMirror::get_property_value(&transform,"position"); REQUIRE(std::holds_alternative<Salix::Vector3>(value)); CHECK(std::get<Salix::Vector3>(value)==Salix::Vector3(29.f,47.f,-3.f));
    }
    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): by_type==by_name.
    TEST_CASE("batch2947 exact type lookup and name lookup point to same Transform metadata") {
        Salix::ByteMirror::register_all_types(); const auto* by_type=Salix::ByteMirror::get_type_info(typeid(Salix::Transform)); const auto* by_name=Salix::ByteMirror::get_type_info_by_name("Transform");
        REQUIRE(by_type!=nullptr); REQUIRE(by_name!=nullptr); CHECK(by_type==by_name);
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch3247") {
 // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
 // Observable (CHECK): info->name=="Salix::ProjectionMode".
 TEST_CASE("batch3247 ProjectionMode reflection record is registered without ancestor") { Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info(typeid(Salix::ProjectionMode)); REQUIRE(info); CHECK(info->name=="Salix::ProjectionMode"); CHECK(info->ancestor==nullptr); CHECK(info->properties.empty()); }
 // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
 // Observable (CHECK): info->ancestor->name=="Element".
 TEST_CASE("batch3247 Camera reflection record links Element ancestor") { Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info_by_name("Camera"); REQUIRE(info); REQUIRE(info->ancestor); CHECK(info->ancestor->name=="Element"); }
 // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
 // Observable (CHECK): batch1147_has_property(props,"projection_mode").
 TEST_CASE("batch3247 Camera flattened properties expose projection and inherited metadata") { Salix::ByteMirror::register_all_types(); const auto* info=Salix::ByteMirror::get_type_info_by_name("Camera"); REQUIRE(info); const auto props=Salix::ByteMirror::get_all_properties_for_type(info); CHECK(batch1147_has_property(props,"projection_mode")); CHECK(batch1147_has_property(props,"field_of_view")); CHECK(batch1147_has_property(props,"name")); CHECK(batch1147_has_property(props,"visible")); }
 // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
 // Observable (CHECK): a==b.
 TEST_CASE("batch3247 CppScript type lookup by type and name shares metadata address") { Salix::ByteMirror::register_all_types(); const auto* a=Salix::ByteMirror::get_type_info(typeid(Salix::CppScript)); const auto* b=Salix::ByteMirror::get_type_info_by_name("CppScript"); REQUIRE(a); REQUIRE(b); CHECK(a==b); }
 // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
 // Observable (CHECK): a==b.
 TEST_CASE("batch3247 BoxCollider type lookup by type and name shares metadata address") { Salix::ByteMirror::register_all_types(); const auto* a=Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider)); const auto* b=Salix::ByteMirror::get_type_info_by_name("BoxCollider"); REQUIRE(a); REQUIRE(b); CHECK(a==b); }
 // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
 // Observable (CHECK): s.get_script_name()=="Runtime3247".
 TEST_CASE("batch3247 live CppScript handles expose runtime script name") { Salix::ByteMirror::register_all_types(); Salix::CppScript s; auto handles=Salix::ByteMirror::create_handles_for(&s); auto it=std::find_if(handles.begin(),handles.end(),[](const auto& h){return h&&h->get_name()=="script_name";}); REQUIRE(it!=handles.end()); (*it)->set_value(Salix::PropertyValue{std::string("Runtime3247")}); CHECK(s.get_script_name()=="Runtime3247"); }
 // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
 // Observable (CHECK): std::get<float>(v)==doctest::Approx(73.25f).
 TEST_CASE("batch3247 reflected Camera field of view tracks latest live mutation") { Salix::ByteMirror::register_all_types(); Salix::Camera c; c.set_field_of_view(73.25f); const auto v=Salix::ByteMirror::get_property_value(&c,"field_of_view"); REQUIRE(std::holds_alternative<float>(v)); CHECK(std::get<float>(v)==doctest::Approx(73.25f)); }
 // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
 // Observable (CHECK_FALSE): std::get<bool>(v).
 TEST_CASE("batch3247 reflected Element visibility tracks latest live mutation") { Salix::ByteMirror::register_all_types(); Salix::BoxCollider c; c.set_visibility(false); auto v=Salix::ByteMirror::get_property_value(&c,"visible"); REQUIRE(std::holds_alternative<bool>(v)); CHECK_FALSE(std::get<bool>(v)); c.set_visibility(true); v=Salix::ByteMirror::get_property_value(&c,"visible"); CHECK(std::get<bool>(v)); }
 // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
 // Observable (CHECK): Salix::ByteMirror::create_element_by_name("Batch3247Null")==nullptr.
 TEST_CASE("batch3247 custom constructor may intentionally return null") { Salix::ByteMirror::register_constructor("Batch3247Null",[]()->Salix::Element*{return nullptr;}); CHECK(Salix::ByteMirror::create_element_by_name("Batch3247Null")==nullptr); }
 // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
 // Observable (CHECK): handles[0]->get_name()=="position".
 TEST_CASE("batch3247 YAML unknown element is skipped while known element property survives") { Salix::ByteMirror::register_all_types(); YAML::Node entity,known,unknown; known["Transform"]["position"]["x"]=1.f; known["Transform"]["position"]["y"]=2.f; known["Transform"]["position"]["z"]=3.f; unknown["Batch3247Unknown"]["name"]="Ignored"; entity["elements"].push_back(unknown); entity["elements"].push_back(known); const auto handles=Salix::ByteMirror::create_handles_for_yaml(&entity); REQUIRE(handles.size()==1); REQUIRE(handles[0]); CHECK(handles[0]->get_name()=="position"); }
}
#include <Salix/ecs/RenderableElement.h>
#include <Salix/ecs/RenderableElement2D.h>
#include <Salix/ecs/ScriptElement.h>

TEST_SUITE("Salix::reflection::ByteMirrorBatch3647") {
    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): info->name == "RenderableElement".
    TEST_CASE("batch3647 RenderableElement metadata links directly to Element with no local properties") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::RenderableElement));
        REQUIRE(info != nullptr);
        CHECK(info->name == "RenderableElement");
        REQUIRE(info->ancestor != nullptr);
        CHECK(info->ancestor->name == "Element");
        CHECK(info->properties.empty());
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): info->name == "RenderableElement2D".
    TEST_CASE("batch3647 RenderableElement2D metadata links to RenderableElement") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::RenderableElement2D));
        REQUIRE(info != nullptr);
        CHECK(info->name == "RenderableElement2D");
        REQUIRE(info->ancestor != nullptr);
        CHECK(info->ancestor->name == "RenderableElement");
        CHECK(info->properties.empty());
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): info->name == "ScriptElement".
    TEST_CASE("batch3647 ScriptElement metadata links directly to Element") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::ScriptElement));
        REQUIRE(info != nullptr);
        CHECK(info->name == "ScriptElement");
        REQUIRE(info->ancestor != nullptr);
        CHECK(info->ancestor->name == "Element");
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): info->ancestor->name == "ScriptElement".
    TEST_CASE("batch3647 CppScript metadata links ScriptElement and exposes string script name") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::CppScript));
        REQUIRE(info != nullptr);
        REQUIRE(info->ancestor != nullptr);
        CHECK(info->ancestor->name == "ScriptElement");
        const auto it = std::find_if(info->properties.begin(), info->properties.end(),
            [](const Salix::Property& property) { return property.name == "script_name"; });
        REQUIRE(it != info->properties.end());
        CHECK(it->type == Salix::PropertyType::String);
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): sprite->ancestor->name == "RenderableElement2D".
    TEST_CASE("batch3647 Sprite2D metadata preserves complete renderable ancestor chain") {
        Salix::ByteMirror::register_all_types();
        const auto* sprite = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        REQUIRE(sprite != nullptr);
        REQUIRE(sprite->ancestor != nullptr);
        CHECK(sprite->ancestor->name == "RenderableElement2D");
        REQUIRE(sprite->ancestor->ancestor != nullptr);
        CHECK(sprite->ancestor->ancestor->name == "RenderableElement");
        REQUIRE(sprite->ancestor->ancestor->ancestor != nullptr);
        CHECK(sprite->ancestor->ancestor->ancestor->name == "Element");
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): info->derived_properties[0] == "width".
    TEST_CASE("batch3647 Sprite2D derived property list is exactly width then height") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        REQUIRE(info != nullptr);
        REQUIRE(info->derived_properties.size() == 2);
        CHECK(info->derived_properties[0] == "width");
        CHECK(info->derived_properties[1] == "height");
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): it->type == Salix::PropertyType::String.
    TEST_CASE("batch3647 Sprite2D texture path property carries image file UI hint") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        REQUIRE(info != nullptr);
        const auto it = std::find_if(info->properties.begin(), info->properties.end(),
            [](const Salix::Property& property) { return property.name == "texture_path"; });
        REQUIRE(it != info->properties.end());
        CHECK(it->type == Salix::PropertyType::String);
        CHECK(it->hint == Salix::UIHint::ImageFile);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): it->type == Salix::PropertyType::Int.
    TEST_CASE("batch3647 Sprite2D width and height metadata are integer read only properties") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        REQUIRE(info != nullptr);
        for (const std::string name : {"width", "height"}) {
            const auto it = std::find_if(info->properties.begin(), info->properties.end(),
                [&](const Salix::Property& property) { return property.name == name; });
            REQUIRE(it != info->properties.end());
            CHECK(it->type == Salix::PropertyType::Int);
            CHECK(it->is_read_only);
        }
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): it->type == Salix::PropertyType::EnumClass.
    TEST_CASE("batch3647 Camera projection mode metadata points to registered ProjectionMode type") {
        Salix::ByteMirror::register_all_types();
        const auto* camera = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        const auto* projection = Salix::ByteMirror::get_type_info(typeid(Salix::ProjectionMode));
        REQUIRE(camera != nullptr); REQUIRE(projection != nullptr);
        const auto it = std::find_if(camera->properties.begin(), camera->properties.end(),
            [](const Salix::Property& property) { return property.name == "projection_mode"; });
        REQUIRE(it != camera->properties.end());
        CHECK(it->type == Salix::PropertyType::EnumClass);
        CHECK(it->contained_type_info == projection);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): it->type == Salix::PropertyType::GlmMat4.
    TEST_CASE("batch3647 Camera view and projection matrices are advertised as read only GLM matrices") {
        Salix::ByteMirror::register_all_types();
        const auto* camera = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        REQUIRE(camera != nullptr);
        for (const std::string name : {"view_matrix", "projection_matrix"}) {
            const auto it = std::find_if(camera->properties.begin(), camera->properties.end(),
                [&](const Salix::Property& property) { return property.name == name; });
            REQUIRE(it != camera->properties.end());
            CHECK(it->type == Salix::PropertyType::GlmMat4);
            CHECK(it->is_read_only);
        }
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch4047") {
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): Salix::ByteMirror::get_all_properties_for_type(nullptr).empty().
    TEST_CASE("batch4047 null type metadata flattens to an empty property list") {
        CHECK(Salix::ByteMirror::get_all_properties_for_type(nullptr).empty());
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::create_handles_for(nullptr).empty().
    TEST_CASE("batch4047 null live element creates no property handles") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::create_handles_for(nullptr).empty());
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::create_handles_for(&element).empty().
    TEST_CASE("batch4047 unregistered live element creates no property handles") {
        Salix::ByteMirror::register_all_types();
        Batch1147UnregisteredElement element;
        CHECK(Salix::ByteMirror::create_handles_for(&element).empty());
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("") == nullptr.
    TEST_CASE("batch4047 empty and unknown type names remain safe misses") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info_by_name("") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("Batch4047MissingType") == nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): Salix::ByteMirror::create_element_by_name("Batch4047MissingConstructor") == nullptr.
    TEST_CASE("batch4047 unknown element constructor lookup remains null") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::create_element_by_name("Batch4047MissingConstructor") == nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::BoxCollider*>(created.get()) != nullptr.
    TEST_CASE("batch4047 custom constructor can create a concrete collider") {
        Salix::ByteMirror::register_constructor("Batch4047Collider",
            []() -> Salix::Element* { return new Salix::BoxCollider(); });
        std::unique_ptr<Salix::Element> created(
            Salix::ByteMirror::create_element_by_name("Batch4047Collider"));
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Salix::BoxCollider*>(created.get()) != nullptr);
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): properties.size() == 3.
    TEST_CASE("batch4047 Element metadata flattens to exactly its three local properties") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Element));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(properties.size() == 3);
        CHECK(batch1147_has_property(properties, "id"));
        CHECK(batch1147_has_property(properties, "name"));
        CHECK(batch1147_has_property(properties, "visible"));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info != nullptr.
    TEST_CASE("batch4047 BoxCollider flattened metadata contains size plus inherited identity") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(batch1147_has_property(properties, "size"));
        CHECK(batch1147_has_property(properties, "id"));
        CHECK(batch1147_has_property(properties, "name"));
        CHECK(batch1147_has_property(properties, "visible"));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): std::find(names.begin(), names.end(), "size") != names.end().
    TEST_CASE("batch4047 live collider handles expose local and inherited properties together") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        const auto handles = Salix::ByteMirror::create_handles_for(&collider);
        std::vector<std::string> names;
        for (const auto& handle : handles) {
            REQUIRE(handle != nullptr);
            names.push_back(handle->get_name());
        }
        CHECK(std::find(names.begin(), names.end(), "size") != names.end());
        CHECK(std::find(names.begin(), names.end(), "id") != names.end());
        CHECK(std::find(names.begin(), names.end(), "name") != names.end());
        CHECK(std::find(names.begin(), names.end(), "visible") != names.end());
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Vector3>(value) == Salix::Vector3(4.0f, -0.5f, 40.47f).
    TEST_CASE("batch4047 reflected collider size follows latest live mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_size({4.0f, -0.5f, 40.47f});
        const auto value = Salix::ByteMirror::get_property_value(&collider, "size");
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        CHECK(std::get<Salix::Vector3>(value) == Salix::Vector3(4.0f, -0.5f, 40.47f));
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch4347") {
    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): second->name == "Transform".
    TEST_CASE("batch4347 repeated registration keeps canonical Transform metadata discoverable") {
        Salix::ByteMirror::register_all_types();
        const auto* first = Salix::ByteMirror::get_type_info_by_name("Transform");
        REQUIRE(first != nullptr);
        Salix::ByteMirror::register_all_types();
        const auto* second = Salix::ByteMirror::get_type_info_by_name("Transform");
        REQUIRE(second != nullptr);
        CHECK(second->name == "Transform");
        CHECK(second->type_index.has_value());
        CHECK(*second->type_index == std::type_index(typeid(Salix::Transform)));
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("Camera") != nullptr.
    TEST_CASE("batch4347 type name lookup remains case sensitive") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info_by_name("Camera") != nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("camera") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("CAMERA") == nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): std::string(element->get_class_name()) == name.
    TEST_CASE("batch4347 registered constructors preserve requested concrete class identities") {
        Salix::ByteMirror::register_all_types();
        for (const std::string name : {"Transform", "Sprite2D", "Camera", "BoxCollider", "CppScript"}) {
            std::unique_ptr<Salix::Element> element(Salix::ByteMirror::create_element_by_name(name));
            REQUIRE(element != nullptr);
            CHECK(std::string(element->get_class_name()) == name);
        }
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::BoxCollider*>(first.get()) != nullptr.
    TEST_CASE("batch4347 custom constructor replacement uses latest registered function") {
        Salix::ByteMirror::register_constructor("Batch4347Replace",
            []() -> Salix::Element* { return new Salix::BoxCollider(); });
        {
            std::unique_ptr<Salix::Element> first(Salix::ByteMirror::create_element_by_name("Batch4347Replace"));
            REQUIRE(first != nullptr);
            CHECK(dynamic_cast<Salix::BoxCollider*>(first.get()) != nullptr);
        }
        Salix::ByteMirror::register_constructor("Batch4347Replace",
            []() -> Salix::Element* { return new Salix::CppScript(); });
        std::unique_ptr<Salix::Element> second(Salix::ByteMirror::create_element_by_name("Batch4347Replace"));
        REQUIRE(second != nullptr);
        CHECK(dynamic_cast<Salix::CppScript*>(second.get()) != nullptr);
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): properties[0].name == "size".
    TEST_CASE("batch4347 BoxCollider flattened property order begins local then inherited identity") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        REQUIRE(properties.size() >= 4);
        CHECK(properties[0].name == "size");
        CHECK(batch1147_has_property(properties, "id"));
        CHECK(batch1147_has_property(properties, "name"));
        CHECK(batch1147_has_property(properties, "visible"));
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): id->display_order == 999.
    TEST_CASE("batch4347 Element metadata preserves editor display ordering contract") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Element));
        REQUIRE(info != nullptr);
        const auto properties = info->properties;
        auto by_name = [&](const std::string& name) {
            return std::find_if(properties.begin(), properties.end(),
                [&](const Salix::Property& property) { return property.name == name; });
        };
        const auto id = by_name("id");
        const auto name = by_name("name");
        const auto visible = by_name("visible");
        REQUIRE(id != properties.end()); REQUIRE(name != properties.end()); REQUIRE(visible != properties.end());
        CHECK(id->display_order == 999);
        CHECK(name->display_order == 0);
        CHECK(visible->display_order == 1);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (REQUIRE): view != nullptr.
    TEST_CASE("batch4347 live camera handles include read only matrices and editable clip values") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        const auto handles = Salix::ByteMirror::create_handles_for(&camera);
        auto find_handle = [&](const std::string& name) -> Salix::PropertyHandle* {
            const auto it = std::find_if(handles.begin(), handles.end(),
                [&](const auto& handle) { return handle && handle->get_name() == name; });
            return it == handles.end() ? nullptr : it->get();
        };
        auto* view = find_handle("view_matrix");
        auto* projection = find_handle("projection_matrix");
        auto* near_clip = find_handle("near_clip");
        REQUIRE(view != nullptr); REQUIRE(projection != nullptr); REQUIRE(near_clip != nullptr);
        CHECK(view->is_read_only());
        CHECK(projection->is_read_only());
        CHECK_FALSE(near_clip->is_read_only());
    }

    // QA-006 teaching: YAML handle construction looks up registered property metadata and existing authored keys; unknown type/absent key must not invent reflected fields. Handles borrow the node.
    // Observable (CHECK): Salix::ByteMirror::create_handles_for_yaml(nullptr).empty().
    TEST_CASE("batch4347 null YAML entity creates no handles") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::create_handles_for_yaml(nullptr).empty());
    }

    // QA-006 teaching: YAML handle construction looks up registered property metadata and existing authored keys; unknown type/absent key must not invent reflected fields. Handles borrow the node.
    // Observable (CHECK): Salix::ByteMirror::create_handles_for_yaml(&entity).empty().
    TEST_CASE("batch4347 YAML entity without elements creates no handles") {
        Salix::ByteMirror::register_all_types();
        YAML::Node entity;
        entity["name"] = "NoElements4347";
        CHECK(Salix::ByteMirror::create_handles_for_yaml(&entity).empty());
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::find(names.begin(), names.end(), "name") != names.end().
    TEST_CASE("batch4347 YAML collider node exposes only properties actually present in node") {
        Salix::ByteMirror::register_all_types();
        YAML::Node entity;
        YAML::Node collider;
        collider["BoxCollider"]["name"] = "Collider4347";
        collider["BoxCollider"]["size"]["x"] = 1.0f;
        collider["BoxCollider"]["size"]["y"] = 2.0f;
        collider["BoxCollider"]["size"]["z"] = 3.0f;
        entity["elements"].push_back(collider);
        const auto handles = Salix::ByteMirror::create_handles_for_yaml(&entity);
        std::vector<std::string> names;
        for (const auto& handle : handles) {
            REQUIRE(handle != nullptr);
            names.push_back(handle->get_name());
        }
        CHECK(std::find(names.begin(), names.end(), "name") != names.end());
        CHECK(std::find(names.begin(), names.end(), "size") != names.end());
        CHECK(std::find(names.begin(), names.end(), "visible") == names.end());
        CHECK(std::find(names.begin(), names.end(), "id") == names.end());
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch4847") {
    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): Salix::ByteMirror::get_all_properties_for_type(nullptr).empty().
    TEST_CASE("batch4847 flattening null type info returns empty property vector") {
        CHECK(Salix::ByteMirror::get_all_properties_for_type(nullptr).empty());
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("") == nullptr.
    TEST_CASE("batch4847 empty type name remains an invalid reflection lookup after registration") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info_by_name("") == nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): Salix::ByteMirror::create_element_by_name("__Batch4847NeverRegisteredConstructor__") == nullptr.
    TEST_CASE("batch4847 unique never registered constructor key returns null") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::create_element_by_name("__Batch4847NeverRegisteredConstructor__") == nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::BoxCollider*>(created.get()) != nullptr.
    TEST_CASE("batch4847 constructor key containing spaces remains exact and creatable") {
        const std::string key = "Batch4847 Constructor With Spaces";
        Salix::ByteMirror::register_constructor(key, []() -> Salix::Element* { return new Salix::BoxCollider(); });
        std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name(key));
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Salix::BoxCollider*>(created.get()) != nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): Salix::ByteMirror::create_element_by_name("Batch4847NullConstructor") == nullptr.
    TEST_CASE("batch4847 constructor returning null remains callable and safely returns null") {
        Salix::ByteMirror::register_constructor("Batch4847NullConstructor",
            []() -> Salix::Element* { return nullptr; });
        CHECK(Salix::ByteMirror::create_element_by_name("Batch4847NullConstructor") == nullptr);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Vector3>(Salix::ByteMirror::get_property_value(&collider, "size")) == Salix::Vector3(1.0f, 2.0f, 3.0f).
    TEST_CASE("batch4847 reflected BoxCollider size follows a second live mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_size({1.0f, 2.0f, 3.0f});
        CHECK(std::get<Salix::Vector3>(Salix::ByteMirror::get_property_value(&collider, "size")) ==
              Salix::Vector3(1.0f, 2.0f, 3.0f));
        collider.set_size({-4.0f, 8.0f, 47.0f});
        CHECK(std::get<Salix::Vector3>(Salix::ByteMirror::get_property_value(&collider, "size")) ==
              Salix::Vector3(-4.0f, 8.0f, 47.0f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<std::string>(Salix::ByteMirror::get_property_value(&collider, "name")) == "ColliderBefore4847".
    TEST_CASE("batch4847 inherited reflected element name observes latest live mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_name("ColliderBefore4847");
        CHECK(std::get<std::string>(Salix::ByteMirror::get_property_value(&collider, "name")) == "ColliderBefore4847");
        collider.set_name("ColliderAfter4847");
        CHECK(std::get<std::string>(Salix::ByteMirror::get_property_value(&collider, "name")) == "ColliderAfter4847");
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch4847 missing reflected property on registered element returns default variant") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        const auto value = Salix::ByteMirror::get_property_value(&collider, "DefinitelyMissing4847");
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: YAML handle construction looks up registered property metadata and existing authored keys; unknown type/absent key must not invent reflected fields. Handles borrow the node.
    // Observable (CHECK): std::find(names.begin(), names.end(), "name") != names.end().
    TEST_CASE("batch4847 YAML unknown element is skipped while following known collider still produces handles") {
        Salix::ByteMirror::register_all_types();
        YAML::Node entity;
        YAML::Node unknown;
        unknown["Unknown4847"]["name"] = "skip";
        YAML::Node collider;
        collider["BoxCollider"]["name"] = "Known4847";
        collider["BoxCollider"]["size"]["x"] = 4.0f;
        collider["BoxCollider"]["size"]["y"] = 8.0f;
        collider["BoxCollider"]["size"]["z"] = 47.0f;
        entity["elements"].push_back(unknown);
        entity["elements"].push_back(collider);
        const auto handles = Salix::ByteMirror::create_handles_for_yaml(&entity);
        std::vector<std::string> names;
        for (const auto& handle : handles) {
            REQUIRE(handle != nullptr);
            names.push_back(handle->get_name());
        }
        CHECK(std::find(names.begin(), names.end(), "name") != names.end());
        CHECK(std::find(names.begin(), names.end(), "size") != names.end());
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::Camera*>(camera.get()) != nullptr.
    TEST_CASE("batch4847 repeated all type registration preserves canonical constructor creation") {
        Salix::ByteMirror::register_all_types();
        Salix::ByteMirror::register_all_types();
        std::unique_ptr<Salix::Element> camera(Salix::ByteMirror::create_element_by_name("Camera"));
        std::unique_ptr<Salix::Element> script(Salix::ByteMirror::create_element_by_name("CppScript"));
        REQUIRE(camera != nullptr);
        REQUIRE(script != nullptr);
        CHECK(dynamic_cast<Salix::Camera*>(camera.get()) != nullptr);
        CHECK(dynamic_cast<Salix::CppScript*>(script.get()) != nullptr);
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch5147") {
    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): info->name == "Salix::ProjectionMode".
    TEST_CASE("batch5147 canonical registration exposes projection mode reflection record") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::ProjectionMode));
        REQUIRE(info != nullptr);
        CHECK(info->name == "Salix::ProjectionMode");
        CHECK(info->properties.empty());
        CHECK(info->ancestor == nullptr);
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("camera") == nullptr.
    TEST_CASE("batch5147 type name lookup remains case sensitive") {
        Salix::ByteMirror::register_all_types();
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Camera") != nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("camera") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("CAMERA") == nullptr);
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): Salix::ByteMirror::get_all_properties_for_type(nullptr).empty().
    TEST_CASE("batch5147 flattening null reflection record remains empty") {
        CHECK(Salix::ByteMirror::get_all_properties_for_type(nullptr).empty());
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info != nullptr.
    TEST_CASE("batch5147 BoxCollider flattened properties include own geometry and inherited identity") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(batch1147_has_property(properties, "size"));
        CHECK(batch1147_has_property(properties, "id"));
        CHECK(batch1147_has_property(properties, "name"));
        CHECK(batch1147_has_property(properties, "visible"));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::find(names.begin(), names.end(), "size") != names.end().
    TEST_CASE("batch5147 BoxCollider live handles include geometry and inherited display name") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        const auto handles = Salix::ByteMirror::create_handles_for(&collider);
        std::vector<std::string> names;
        for (const auto& handle : handles) {
            REQUIRE(handle != nullptr);
            names.push_back(handle->get_name());
        }
        CHECK(std::find(names.begin(), names.end(), "size") != names.end());
        CHECK(std::find(names.begin(), names.end(), "name") != names.end());
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<Salix::Vector3>(value) == Salix::Vector3(5.0f, 14.0f, 7.0f).
    TEST_CASE("batch5147 reflected BoxCollider size reads latest live value") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_size({5.0f, 14.0f, 7.0f});
        const auto value = Salix::ByteMirror::get_property_value(&collider, "size");
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        CHECK(std::get<Salix::Vector3>(value) == Salix::Vector3(5.0f, 14.0f, 7.0f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<std::string>(value) == "Collider5147".
    TEST_CASE("batch5147 reflected inherited name reads latest live mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_name("Collider5147");
        const auto value = Salix::ByteMirror::get_property_value(&collider, "name");
        REQUIRE(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value) == "Collider5147");
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch5147 null live element property lookup returns default variant") {
        const auto value = Salix::ByteMirror::get_property_value(nullptr, "name");
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::BoxCollider*>(first.get()) != nullptr.
    TEST_CASE("batch5147 registering same constructor key replaces previous factory") {
        const std::string key = "Batch5147ReplaceConstructor";
        Salix::ByteMirror::register_constructor(key, []() -> Salix::Element* { return new Salix::BoxCollider(); });
        {
            std::unique_ptr<Salix::Element> first(Salix::ByteMirror::create_element_by_name(key));
            REQUIRE(first != nullptr);
            CHECK(dynamic_cast<Salix::BoxCollider*>(first.get()) != nullptr);
        }
        Salix::ByteMirror::register_constructor(key, []() -> Salix::Element* { return new Salix::Camera(); });
        std::unique_ptr<Salix::Element> second(Salix::ByteMirror::create_element_by_name(key));
        REQUIRE(second != nullptr);
        CHECK(dynamic_cast<Salix::Camera*>(second.get()) != nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): Salix::ByteMirror::create_element_by_name("Batch5147NullConstructor") == nullptr.
    TEST_CASE("batch5147 null custom constructor and unrelated missing key both return null safely") {
        Salix::ByteMirror::register_constructor(
            "Batch5147NullConstructor", []() -> Salix::Element* { return nullptr; });
        CHECK(Salix::ByteMirror::create_element_by_name("Batch5147NullConstructor") == nullptr);
        CHECK(Salix::ByteMirror::create_element_by_name("Batch5147DefinitelyMissing") == nullptr);
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch5547") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): Salix::ByteMirror::get_type_info(typeid(Salix::Transform)) != nullptr.
    TEST_CASE("batch5547 canonical registration exposes all primary concrete element records") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::Transform)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::Camera)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::CppScript)) != nullptr);
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name(" Camera") == nullptr.
    TEST_CASE("batch5547 canonical type name lookup rejects whitespace decorated names") {
        Salix::ByteMirror::register_all_types();
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Camera") != nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name(" Camera") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("Camera ") == nullptr);
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info != nullptr.
    TEST_CASE("batch5547 Camera flattened properties include projection and inherited identity") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(batch1147_has_property(properties, "projection_mode"));
        CHECK(batch1147_has_property(properties, "field_of_view"));
        CHECK(batch1147_has_property(properties, "id"));
        CHECK(batch1147_has_property(properties, "name"));
        CHECK(batch1147_has_property(properties, "visible"));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info != nullptr.
    TEST_CASE("batch5547 Sprite2D flattened properties include visual state and inherited identity") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(batch1147_has_property(properties, "color"));
        CHECK(batch1147_has_property(properties, "pivot"));
        CHECK(batch1147_has_property(properties, "texture_path"));
        CHECK(batch1147_has_property(properties, "name"));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<float>(value) == doctest::Approx(55.47f).
    TEST_CASE("batch5547 reflected Camera field of view reads latest value") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        camera.set_field_of_view(55.47f);
        const auto value = Salix::ByteMirror::get_property_value(&camera, "field_of_view");
        REQUIRE(std::holds_alternative<float>(value));
        CHECK(std::get<float>(value) == doctest::Approx(55.47f));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<int>(value) == -5547.
    TEST_CASE("batch5547 reflected Sprite2D sorting layer reads latest value") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        sprite.set_sorting_layer(-5547);
        const auto value = Salix::ByteMirror::get_property_value(&sprite, "sorting_layer");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == -5547);
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch5547 missing property on registered element returns default variant") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        const auto value = Salix::ByteMirror::get_property_value(&camera, "DefinitelyMissing5547");
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::BoxCollider*>(collider.get()) != nullptr.
    TEST_CASE("batch5547 canonical factory creation returns expected dynamic types") {
        Salix::ByteMirror::register_all_types();
        std::unique_ptr<Salix::Element> collider(Salix::ByteMirror::create_element_by_name("BoxCollider"));
        std::unique_ptr<Salix::Element> sprite(Salix::ByteMirror::create_element_by_name("Sprite2D"));
        REQUIRE(collider != nullptr);
        REQUIRE(sprite != nullptr);
        CHECK(dynamic_cast<Salix::BoxCollider*>(collider.get()) != nullptr);
        CHECK(dynamic_cast<Salix::Sprite2D*>(sprite.get()) != nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): dynamic_cast<Salix::Camera*>(created.get()) != nullptr.
    TEST_CASE("batch5547 custom constructor key is case sensitive") {
        const std::string key = "Batch5547Factory";
        Salix::ByteMirror::register_constructor(key, []() -> Salix::Element* { return new Salix::Camera(); });
        std::unique_ptr<Salix::Element> created(Salix::ByteMirror::create_element_by_name(key));
        REQUIRE(created != nullptr);
        CHECK(dynamic_cast<Salix::Camera*>(created.get()) != nullptr);
        CHECK(Salix::ByteMirror::create_element_by_name("batch5547factory") == nullptr);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): first.get() != second.get().
    TEST_CASE("batch5547 repeated canonical registration remains factory stable") {
        Salix::ByteMirror::register_all_types();
        Salix::ByteMirror::register_all_types();
        std::unique_ptr<Salix::Element> first(Salix::ByteMirror::create_element_by_name("Camera"));
        std::unique_ptr<Salix::Element> second(Salix::ByteMirror::create_element_by_name("Camera"));
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
        CHECK(dynamic_cast<Salix::Camera*>(first.get()) != nullptr);
        CHECK(dynamic_cast<Salix::Camera*>(second.get()) != nullptr);
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch5947") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): Salix::ByteMirror::get_type_info(typeid(Salix::Transform)) != nullptr.
    TEST_CASE("batch5947 canonical registration exposes primary concrete element records") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::Transform)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::Camera)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider)) != nullptr);
        CHECK(Salix::ByteMirror::get_type_info(typeid(Salix::CppScript)) != nullptr);
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("camera") == nullptr.
    TEST_CASE("batch5947 canonical type name lookup remains case and whitespace sensitive") {
        Salix::ByteMirror::register_all_types();
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Camera") != nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("camera") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name(" Camera") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("Camera ") == nullptr);
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): Salix::ByteMirror::get_all_properties_for_type(nullptr).empty().
    TEST_CASE("batch5947 flattening null reflection record remains empty") {
        CHECK(Salix::ByteMirror::get_all_properties_for_type(nullptr).empty());
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info != nullptr.
    TEST_CASE("batch5947 BoxCollider flattened properties include own and inherited fields") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(batch1147_has_property(properties, "size"));
        CHECK(batch1147_has_property(properties, "id"));
        CHECK(batch1147_has_property(properties, "name"));
        CHECK(batch1147_has_property(properties, "visible"));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info != nullptr.
    TEST_CASE("batch5947 Camera flattened properties include projection and inherited identity") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(batch1147_has_property(properties, "projection_mode"));
        CHECK(batch1147_has_property(properties, "field_of_view"));
        CHECK(batch1147_has_property(properties, "near_clip"));
        CHECK(batch1147_has_property(properties, "name"));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<Salix::Vector3>(value) == Salix::Vector3(5.0f, 9.0f, 47.0f).
    TEST_CASE("batch5947 reflected BoxCollider size reads latest live value") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_size({5.0f, 9.0f, 47.0f});
        const auto value = Salix::ByteMirror::get_property_value(&collider, "size");
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        CHECK(std::get<Salix::Vector3>(value) == Salix::Vector3(5.0f, 9.0f, 47.0f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<float>(value) == doctest::Approx(59.47f).
    TEST_CASE("batch5947 reflected Camera field of view observes latest mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        camera.set_field_of_view(59.47f);
        const auto value = Salix::ByteMirror::get_property_value(&camera, "field_of_view");
        REQUIRE(std::holds_alternative<float>(value));
        CHECK(std::get<float>(value) == doctest::Approx(59.47f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<std::string>(value) == "assets/reflected5947.png".
    TEST_CASE("batch5947 reflected Sprite2D texture path observes latest mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        sprite.set_texture_path("assets/reflected5947.png");
        const auto value = Salix::ByteMirror::get_property_value(&sprite, "texture_path");
        REQUIRE(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value) == "assets/reflected5947.png");
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch5947 missing reflected property returns default integer variant") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        const auto value = Salix::ByteMirror::get_property_value(&camera, "DefinitelyMissing5947");
        CHECK(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): first.get() != second.get().
    TEST_CASE("batch5947 repeated canonical registration keeps constructor factory stable") {
        Salix::ByteMirror::register_all_types();
        Salix::ByteMirror::register_all_types();
        std::unique_ptr<Salix::Element> first(Salix::ByteMirror::create_element_by_name("Camera"));
        std::unique_ptr<Salix::Element> second(Salix::ByteMirror::create_element_by_name("Camera"));
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
        CHECK(dynamic_cast<Salix::Camera*>(first.get()) != nullptr);
        CHECK(dynamic_cast<Salix::Camera*>(second.get()) != nullptr);
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch6047") {
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<std::string>(value) == "Reflected6047".
    TEST_CASE("batch6047 reflected inherited name observes latest BoxCollider mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_name("Reflected6047");
        const auto value = Salix::ByteMirror::get_property_value(&collider, "name");
        REQUIRE(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value) == "Reflected6047");
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK_FALSE): std::get<bool>(value).
    TEST_CASE("batch6047 reflected inherited visibility observes both live states") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_visibility(false);
        auto value = Salix::ByteMirror::get_property_value(&collider, "visible");
        REQUIRE(std::holds_alternative<bool>(value));
        CHECK_FALSE(std::get<bool>(value));
        collider.set_visibility(true);
        value = Salix::ByteMirror::get_property_value(&collider, "visible");
        CHECK(std::get<bool>(value));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): std::get<std::uint64_t>(value) == 6047007ULL.
    TEST_CASE("batch6047 reflected inherited identifier exposes exact underlying value") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_id(Salix::SimpleGuid::from_value(6047007ULL));
        const auto value = Salix::ByteMirror::get_property_value(&collider, "id");
        REQUIRE(std::holds_alternative<std::uint64_t>(value));
        CHECK(std::get<std::uint64_t>(value) == 6047007ULL);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK_FALSE): std::get<bool>(value).
    TEST_CASE("batch6047 reflected Sprite2D flip flag follows latest mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        sprite.set_flip_h(true);
        auto value = Salix::ByteMirror::get_property_value(&sprite, "flip_h");
        REQUIRE(std::holds_alternative<bool>(value));
        CHECK(std::get<bool>(value));
        sprite.set_flip_h(false);
        value = Salix::ByteMirror::get_property_value(&sprite, "flip_h");
        CHECK_FALSE(std::get<bool>(value));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<float>(rotation) == doctest::Approx(-60.47f).
    TEST_CASE("batch6047 reflected Sprite2D scalar properties remain independently typed") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        sprite.set_local_rotation(-60.47f);
        sprite.set_sorting_layer(6047);
        const auto rotation = Salix::ByteMirror::get_property_value(&sprite, "local_rotation");
        const auto layer = Salix::ByteMirror::get_property_value(&sprite, "sorting_layer");
        REQUIRE(std::holds_alternative<float>(rotation));
        REQUIRE(std::holds_alternative<int>(layer));
        CHECK(std::get<float>(rotation) == doctest::Approx(-60.47f));
        CHECK(std::get<int>(layer) == 6047);
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): std::get<int>(value) == static_cast<int>(Salix::ProjectionMode::Orthographic).
    TEST_CASE("batch6047 reflected Camera projection mode exposes current enum integer") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        camera.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto value = Salix::ByteMirror::get_property_value(&camera, "projection_mode");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == static_cast<int>(Salix::ProjectionMode::Orthographic));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Vector3>(value) == Salix::Vector3(-6.047f, 0.0f, 47.06f).
    TEST_CASE("batch6047 reflected Transform position follows complete signed mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        transform.set_position(Salix::Vector3(-6.047f, 0.0f, 47.06f));
        const auto value = Salix::ByteMirror::get_property_value(&transform, "position");
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        CHECK(std::get<Salix::Vector3>(value) == Salix::Vector3(-6.047f, 0.0f, 47.06f));
    }

    // QA-006 teaching: Constructor registry maps exact class name to a factory. Unknown name returns null; a valid result is a newly allocated Element, whose caller must manage ownership.
    // Observable (CHECK): Salix::ByteMirror::create_element_by_name("") == nullptr.
    TEST_CASE("batch6047 empty and unknown factory keys remain safely null") {
        Salix::ByteMirror::register_all_types();
        CHECK(Salix::ByteMirror::create_element_by_name("") == nullptr);
        CHECK(Salix::ByteMirror::create_element_by_name("DefinitelyMissing6047") == nullptr);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): dynamic_cast<Salix::Transform*>(transform.get()) != nullptr.
    TEST_CASE("batch6047 canonical factories create expected Transform and CppScript dynamic types") {
        Salix::ByteMirror::register_all_types();
        std::unique_ptr<Salix::Element> transform(Salix::ByteMirror::create_element_by_name("Transform"));
        std::unique_ptr<Salix::Element> script(Salix::ByteMirror::create_element_by_name("CppScript"));
        REQUIRE(transform != nullptr);
        REQUIRE(script != nullptr);
        CHECK(dynamic_cast<Salix::Transform*>(transform.get()) != nullptr);
        CHECK(dynamic_cast<Salix::CppScript*>(script.get()) != nullptr);
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): by_type == by_name.
    TEST_CASE("batch6047 type and canonical name lookup resolve same Camera metadata") {
        Salix::ByteMirror::register_all_types();
        const auto* by_type = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        const auto* by_name = Salix::ByteMirror::get_type_info_by_name("Camera");
        REQUIRE(by_type != nullptr);
        REQUIRE(by_name != nullptr);
        CHECK(by_type == by_name);
    }
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch6147") {
    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): by_type == by_name.
    TEST_CASE("batch6147 BoxCollider type and canonical name lookup resolve same metadata") {
        Salix::ByteMirror::register_all_types();
        const auto* by_type = Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider));
        const auto* by_name = Salix::ByteMirror::get_type_info_by_name("BoxCollider");
        REQUIRE(by_type != nullptr);
        REQUIRE(by_name != nullptr);
        CHECK(by_type == by_name);
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): by_type == by_name.
    TEST_CASE("batch6147 Sprite2D type and canonical name lookup resolve same metadata") {
        Salix::ByteMirror::register_all_types();
        const auto* by_type = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        const auto* by_name = Salix::ByteMirror::get_type_info_by_name("Sprite2D");
        REQUIRE(by_type != nullptr);
        REQUIRE(by_name != nullptr);
        CHECK(by_type == by_name);
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): Salix::ByteMirror::get_type_info_by_name("camera") == nullptr.
    TEST_CASE("batch6147 canonical name lookup remains case sensitive") {
        Salix::ByteMirror::register_all_types();
        REQUIRE(Salix::ByteMirror::get_type_info_by_name("Camera") != nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("camera") == nullptr);
        CHECK(Salix::ByteMirror::get_type_info_by_name("CAMERA") == nullptr);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<Salix::Vector3>(value) == Salix::Vector3(6.0f, 14.0f, 7.0f).
    TEST_CASE("batch6147 reflected collider size follows second live replacement") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        collider.set_size({1.0f, 2.0f, 3.0f});
        collider.set_size({6.0f, 14.0f, 7.0f});
        const auto value = Salix::ByteMirror::get_property_value(&collider, "size");
        REQUIRE(std::holds_alternative<Salix::Vector3>(value));
        CHECK(std::get<Salix::Vector3>(value) == Salix::Vector3(6.0f, 14.0f, 7.0f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<float>(value) == doctest::Approx(61.47f).
    TEST_CASE("batch6147 reflected camera field of view follows second mutation") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        camera.set_field_of_view(45.0f);
        camera.set_field_of_view(61.47f);
        const auto value = Salix::ByteMirror::get_property_value(&camera, "field_of_view");
        REQUIRE(std::holds_alternative<float>(value));
        CHECK(std::get<float>(value) == doctest::Approx(61.47f));
    }

    // QA-006 teaching: Descriptor type, UIHint and contained TypeInfo are reflection data used by typed editors, independent of whether a runtime asset or ImGui widget is loaded.
    // Observable (CHECK): std::get<std::string>(value).empty().
    TEST_CASE("batch6147 reflected Sprite2D empty texture path observes latest clear") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        sprite.set_texture_path("assets/temporary6147.png");
        sprite.set_texture_path("");
        const auto value = Salix::ByteMirror::get_property_value(&sprite, "texture_path");
        REQUIRE(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value).empty());
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<float>(value) == 0.0f.
    TEST_CASE("batch6147 reflected Sprite2D local rotation observes reset to zero") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        sprite.set_local_rotation(61.47f);
        sprite.set_local_rotation(0.0f);
        const auto value = Salix::ByteMirror::get_property_value(&sprite, "local_rotation");
        REQUIRE(std::holds_alternative<float>(value));
        CHECK(std::get<float>(value) == 0.0f);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<int>(value) == -6147.
    TEST_CASE("batch6147 reflected Sprite2D sorting layer preserves negative value") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        sprite.set_sorting_layer(-6147);
        const auto value = Salix::ByteMirror::get_property_value(&sprite, "sorting_layer");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == -6147);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): dynamic_cast<Salix::BoxCollider*>(collider.get()) != nullptr.
    TEST_CASE("batch6147 canonical factories create distinct BoxCollider and Camera types") {
        Salix::ByteMirror::register_all_types();
        std::unique_ptr<Salix::Element> collider(Salix::ByteMirror::create_element_by_name("BoxCollider"));
        std::unique_ptr<Salix::Element> camera(Salix::ByteMirror::create_element_by_name("Camera"));
        REQUIRE(collider != nullptr);
        REQUIRE(camera != nullptr);
        CHECK(dynamic_cast<Salix::BoxCollider*>(collider.get()) != nullptr);
        CHECK(dynamic_cast<Salix::Camera*>(camera.get()) != nullptr);
        CHECK(collider.get() != camera.get());
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (REQUIRE): info != nullptr.
    TEST_CASE("batch6147 flattened Sprite2D properties include portable path and inherited name") {
        Salix::ByteMirror::register_all_types();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        CHECK(batch1147_has_property(properties, "texture_path"));
        CHECK(batch1147_has_property(properties, "sorting_layer"));
        CHECK(batch1147_has_property(properties, "flip_h"));
        CHECK(batch1147_has_property(properties, "name"));
    }
}

namespace {
std::optional<Salix::Property> batch6947_property(const Salix::TypeInfo* info, const std::string& name) {
    if (!info) return std::nullopt;
    const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
    const auto it = std::find_if(properties.begin(), properties.end(), [&](const Salix::Property& property) {
        return property.name == name;
    });
    if (it == properties.end()) return std::nullopt;
    return *it;
}
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch6947") {
    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): transform.get_id() == before.
    TEST_CASE("batch6947 reflected Element id setter is a deliberate no op") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        const auto before = transform.get_id();
        auto property = batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Element)), "id");
        REQUIRE(property.has_value());
        std::uint64_t replacement = 6947;
        property->set_data(&transform, &replacement);
        CHECK(transform.get_id() == before);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): transform.get_name() == "Mirror6947".
    TEST_CASE("batch6947 reflected Element name setter writes live element") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        auto property = batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Element)), "name");
        REQUIRE(property.has_value());
        std::string replacement = "Mirror6947";
        property->set_data(&transform, &replacement);
        CHECK(transform.get_name() == "Mirror6947");
        CHECK(*static_cast<std::string*>(property->get_data(&transform)) == "Mirror6947");
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK_FALSE): transform.is_visible().
    TEST_CASE("batch6947 reflected Element visibility setter writes live element") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        auto property = batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Element)), "visible");
        REQUIRE(property.has_value());
        bool hidden = false;
        property->set_data(&transform, &hidden);
        CHECK_FALSE(transform.is_visible());
        CHECK_FALSE(*static_cast<bool*>(property->get_data(&transform)));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): collider.get_size() == size.
    TEST_CASE("batch6947 reflected BoxCollider size setter and getter share live geometry") {
        Salix::ByteMirror::register_all_types();
        Salix::BoxCollider collider;
        auto property = batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::BoxCollider)), "size");
        REQUIRE(property.has_value());
        Salix::Vector3 size(-6.0f, 9.0f, 47.0f);
        property->set_data(&collider, &size);
        CHECK(collider.get_size() == size);
        CHECK(*static_cast<Salix::Vector3*>(property->get_data(&collider)) == size);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): transform.get_position() == p.
    TEST_CASE("batch6947 reflected Transform position rotation and scale setters execute live lambdas") {
        Salix::ByteMirror::register_all_types();
        Salix::Transform transform;
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Transform));
        auto position = batch6947_property(info, "position");
        auto rotation = batch6947_property(info, "rotation");
        auto scale = batch6947_property(info, "scale");
        REQUIRE(position.has_value());
        REQUIRE(rotation.has_value());
        REQUIRE(scale.has_value());
        Salix::Vector3 p(6.0f, 9.0f, 47.0f), r(-6.0f, 94.0f, 7.0f), s(2.0f, 3.0f, 4.0f);
        position->set_data(&transform, &p);
        rotation->set_data(&transform, &r);
        scale->set_data(&transform, &s);
        CHECK(transform.get_position() == p);
        CHECK(transform.get_rotation() == r);
        CHECK(transform.get_scale() == s);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): sprite.get_color() == c.
    TEST_CASE("batch6947 reflected Sprite2D color offset and pivot setters execute live lambdas") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        auto color = batch6947_property(info, "color");
        auto offset = batch6947_property(info, "offset");
        auto pivot = batch6947_property(info, "pivot");
        REQUIRE(color.has_value());
        REQUIRE(offset.has_value());
        REQUIRE(pivot.has_value());
        Salix::Color c(0.69f, 0.47f, 0.25f, 0.75f);
        Salix::Vector2 o(-6.0f, 9.0f), p(0.25f, 0.75f);
        color->set_data(&sprite, &c);
        offset->set_data(&sprite, &o);
        pivot->set_data(&sprite, &p);
        CHECK(sprite.get_color() == c);
        CHECK(sprite.get_offset() == o);
        CHECK(sprite.get_pivot() == p);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): sprite.get_use_entity_rotation().
    TEST_CASE("batch6947 reflected Sprite2D boolean and rotation setters execute live lambdas") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        auto use_rotation = batch6947_property(info, "use_entity_rotation");
        auto local_rotation = batch6947_property(info, "local_rotation");
        auto flip_h = batch6947_property(info, "flip_h");
        auto flip_v = batch6947_property(info, "flip_v");
        REQUIRE(use_rotation.has_value());
        REQUIRE(local_rotation.has_value());
        REQUIRE(flip_h.has_value());
        REQUIRE(flip_v.has_value());
        bool yes = true;
        float rotation = -69.47f;
        use_rotation->set_data(&sprite, &yes);
        local_rotation->set_data(&sprite, &rotation);
        flip_h->set_data(&sprite, &yes);
        flip_v->set_data(&sprite, &yes);
        CHECK(sprite.get_use_entity_rotation());
        CHECK(sprite.get_local_rotation() == doctest::Approx(-69.47f));
        CHECK(sprite.get_flip_h());
        CHECK(sprite.get_flip_v());
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): sprite.get_sorting_layer() == -6947.
    TEST_CASE("batch6947 reflected Sprite2D sorting path and height getter execute remaining lambdas") {
        Salix::ByteMirror::register_all_types();
        Salix::Sprite2D sprite;
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D));
        auto sorting = batch6947_property(info, "sorting_layer");
        auto path = batch6947_property(info, "texture_path");
        auto height = batch6947_property(info, "height");
        REQUIRE(sorting.has_value());
        REQUIRE(path.has_value());
        REQUIRE(height.has_value());
        int layer = -6947;
        std::string texture = "Assets/Images/Batch6947.png";
        sorting->set_data(&sprite, &layer);
        path->set_data(&sprite, &texture);
        CHECK(sprite.get_sorting_layer() == -6947);
        CHECK(sprite.get_texture_path() == texture);
        CHECK(*static_cast<int*>(height->get_data(&sprite)) == 0);
        int ignored = 99;
        height->set_data(&sprite, &ignored);
        CHECK(sprite.get_texture_height() == 0);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): camera.get_is_active().
    TEST_CASE("batch6947 reflected Camera mutable setters execute active and scalar lambdas") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        auto active = batch6947_property(info, "active");
        auto fov = batch6947_property(info, "field_of_view");
        auto ortho = batch6947_property(info, "orthographic_size");
        auto near_clip = batch6947_property(info, "near_clip");
        auto far_clip = batch6947_property(info, "far_clip");
        REQUIRE(active.has_value());
        REQUIRE(fov.has_value());
        REQUIRE(ortho.has_value());
        REQUIRE(near_clip.has_value());
        REQUIRE(far_clip.has_value());
        bool on = true;
        float fv = 69.47f, os = 47.69f, nc = 0.6947f, fc = 6947.0f;
        active->set_data(&camera, &on);
        fov->set_data(&camera, &fv);
        ortho->set_data(&camera, &os);
        near_clip->set_data(&camera, &nc);
        far_clip->set_data(&camera, &fc);
        CHECK(camera.get_is_active());
        CHECK(camera.get_field_of_view() == doctest::Approx(fv));
        CHECK(camera.get_orthographic_size() == doctest::Approx(os));
        CHECK(camera.get_near_clip() == doctest::Approx(nc));
        CHECK(camera.get_far_clip() == doctest::Approx(fc));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): *static_cast<glm::mat4*>(view->get_data(&camera)) == before_view.
    TEST_CASE("batch6947 reflected Camera read only matrix setters remain no ops while getters execute") {
        Salix::ByteMirror::register_all_types();
        Salix::Camera camera;
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        auto view = batch6947_property(info, "view_matrix");
        auto projection = batch6947_property(info, "projection_matrix");
        REQUIRE(view.has_value());
        REQUIRE(projection.has_value());
        const glm::mat4 before_view = *static_cast<glm::mat4*>(view->get_data(&camera));
        const glm::mat4 before_projection = *static_cast<glm::mat4*>(projection->get_data(&camera));
        glm::mat4 replacement(9.0f);
        view->set_data(&camera, &replacement);
        projection->set_data(&camera, &replacement);
        CHECK(*static_cast<glm::mat4*>(view->get_data(&camera)) == before_view);
        CHECK(*static_cast<glm::mat4*>(projection->get_data(&camera)) == before_projection);
    }
}

namespace {
class Batch7047UnregisteredElement : public Salix::Element {
public:
    const char* get_class_name() const override { return "Batch7047UnregisteredElement"; }
};
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch7047") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<Salix::Vector3*>(p->get_data(&t))==Salix::Vector3(7,0,47).
    TEST_CASE("batch7047 reflected Transform rotation getter returns live vector") {
        Salix::ByteMirror::register_all_types(); Salix::Transform t; t.set_rotation(Salix::Vector3(7,0,47));
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Transform)),"rotation");
        REQUIRE(p.has_value());
        CHECK(*static_cast<Salix::Vector3*>(p->get_data(&t))==Salix::Vector3(7,0,47));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<Salix::Vector3*>(p->get_data(&t))==Salix::Vector3(7,4,7).
    TEST_CASE("batch7047 reflected Transform scale getter returns live vector") {
        Salix::ByteMirror::register_all_types(); Salix::Transform t; t.set_scale(Salix::Vector3(7,4,7));
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Transform)),"scale");
        REQUIRE(p.has_value());
        CHECK(*static_cast<Salix::Vector3*>(p->get_data(&t))==Salix::Vector3(7,4,7));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<Salix::Color*>(p->get_data(&s))==s.get_color().
    TEST_CASE("batch7047 reflected Sprite color getter returns mutable live color") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s; s.set_color(Salix::Color(0.7f,0.0f,0.4f,0.7f));
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D)),"color");
        REQUIRE(p.has_value());
        CHECK(*static_cast<Salix::Color*>(p->get_data(&s))==s.get_color());
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<Salix::Vector2*>(p->get_data(&s))==Salix::Vector2(70,47).
    TEST_CASE("batch7047 reflected Sprite offset getter returns live Vector2") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s; s.set_offset(Salix::Vector2(70,47));
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D)),"offset");
        REQUIRE(p.has_value());
        CHECK(*static_cast<Salix::Vector2*>(p->get_data(&s))==Salix::Vector2(70,47));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<bool*>(p->get_data(&s)).
    TEST_CASE("batch7047 reflected Sprite use rotation getter returns live bool") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s; s.set_use_entity_rotation(true);
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D)),"use_entity_rotation");
        REQUIRE(p.has_value());
        CHECK(*static_cast<bool*>(p->get_data(&s)));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<Salix::Vector2*>(p->get_data(&s))==Salix::Vector2(.7f,.47f).
    TEST_CASE("batch7047 reflected Sprite pivot getter returns live Vector2") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s; s.set_pivot(Salix::Vector2(.7f,.47f));
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D)),"pivot");
        REQUIRE(p.has_value());
        CHECK(*static_cast<Salix::Vector2*>(p->get_data(&s))==Salix::Vector2(.7f,.47f));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<bool*>(p->get_data(&s)).
    TEST_CASE("batch7047 reflected Sprite vertical flip getter returns live bool") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s; s.set_flip_v(true);
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Sprite2D)),"flip_v");
        REQUIRE(p.has_value());
        CHECK(*static_cast<bool*>(p->get_data(&s)));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<bool*>(p->get_data(&c)).
    TEST_CASE("batch7047 reflected Camera active getter returns current state") {
        Salix::ByteMirror::register_all_types(); Salix::Camera c; c.activate();
        auto p=batch6947_property(Salix::ByteMirror::get_type_info(typeid(Salix::Camera)),"active");
        REQUIRE(p.has_value());
        CHECK(*static_cast<bool*>(p->get_data(&c)));
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): *static_cast<float*>(o->get_data(&c))==doctest::Approx(70.47f).
    TEST_CASE("batch7047 reflected Camera scalar getters return current values") {
        Salix::ByteMirror::register_all_types(); Salix::Camera c;
        c.set_orthographic_size(70.47f); c.set_near_clip(.7047f); c.set_far_clip(7047.f);
        const auto* info=Salix::ByteMirror::get_type_info(typeid(Salix::Camera));
        auto o=batch6947_property(info,"orthographic_size"); auto n=batch6947_property(info,"near_clip"); auto f=batch6947_property(info,"far_clip");
        REQUIRE(o.has_value()); REQUIRE(n.has_value()); REQUIRE(f.has_value());
        CHECK(*static_cast<float*>(o->get_data(&c))==doctest::Approx(70.47f));
        CHECK(*static_cast<float*>(n->get_data(&c))==doctest::Approx(.7047f));
        CHECK(*static_cast<float*>(f->get_data(&c))==doctest::Approx(7047.f));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch7047 get property value returns default for unregistered element type") {
        Salix::ByteMirror::register_all_types(); Batch7047UnregisteredElement e;
        const auto value=Salix::ByteMirror::get_property_value(&e,"name");
        CHECK(std::holds_alternative<int>(value)); CHECK(std::get<int>(value)==0);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::holds_alternative<int>(value).
    TEST_CASE("batch7047 get property value returns default for missing property name") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s;
        const auto value=Salix::ByteMirror::get_property_value(&s,"__Missing7047__");
        CHECK(std::holds_alternative<int>(value)); CHECK(std::get<int>(value)==0);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Vector2>(value)==Salix::Vector2(7,47).
    TEST_CASE("batch7047 get property value converts Sprite offset to Vector2 variant") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s; s.set_offset(Salix::Vector2(7,47));
        const auto value=Salix::ByteMirror::get_property_value(&s,"offset");
        REQUIRE(std::holds_alternative<Salix::Vector2>(value));
        CHECK(std::get<Salix::Vector2>(value)==Salix::Vector2(7,47));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Color>(value)==s.get_color().
    TEST_CASE("batch7047 get property value converts Sprite color to Color variant") {
        Salix::ByteMirror::register_all_types(); Salix::Sprite2D s; s.set_color(Salix::Color(.7f,0,.4f,.7f));
        const auto value=Salix::ByteMirror::get_property_value(&s,"color");
        REQUIRE(std::holds_alternative<Salix::Color>(value));
        CHECK(std::get<Salix::Color>(value)==s.get_color());
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<int>(value)==static_cast<int>(Salix::ProjectionMode::Orthographic).
    TEST_CASE("batch7047 get property value converts Camera projection mode enum class to integer") {
        Salix::ByteMirror::register_all_types(); Salix::Camera c; c.set_projection_mode(Salix::ProjectionMode::Orthographic);
        const auto value=Salix::ByteMirror::get_property_value(&c,"projection_mode");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value)==static_cast<int>(Salix::ProjectionMode::Orthographic));
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<bool>(active).
    TEST_CASE("batch7047 get property value converts Camera active and field of view primitives") {
        Salix::ByteMirror::register_all_types(); Salix::Camera c; c.activate(); c.set_field_of_view(70.47f);
        const auto active=Salix::ByteMirror::get_property_value(&c,"active");
        const auto fov=Salix::ByteMirror::get_property_value(&c,"field_of_view");
        REQUIRE(std::holds_alternative<bool>(active)); REQUIRE(std::holds_alternative<float>(fov));
        CHECK(std::get<bool>(active)); CHECK(std::get<float>(fov)==doctest::Approx(70.47f));
    }
}


class Batch7247ValueElement : public Salix::Element {
public:
    const char* get_class_name() const override { return "Batch7247ValueElement"; }

    Salix::Point point{72, 47};
    Salix::Rect rect{7, 2, 4, 7};
    int enum_value = 7247;
    int unsupported_value = 247;
};

namespace Salix {
template<>
void ByteMirror::register_type<::Batch7247ValueElement>() {
    TypeInfo type_info;
    type_info.name = "Batch7247ValueElement";
    type_info.ancestor = get_type_info(typeid(Element));
    type_info.type_index = typeid(::Batch7247ValueElement);
    type_info.properties = {
        {
            "point7247", PropertyType::Point, nullptr,
            [](void* instance) -> void* { return &static_cast<::Batch7247ValueElement*>(instance)->point; },
            [](void* instance, void* data) { static_cast<::Batch7247ValueElement*>(instance)->point = *static_cast<Point*>(data); }
        },
        {
            "rect7247", PropertyType::Rect, nullptr,
            [](void* instance) -> void* { return &static_cast<::Batch7247ValueElement*>(instance)->rect; },
            [](void* instance, void* data) { static_cast<::Batch7247ValueElement*>(instance)->rect = *static_cast<Rect*>(data); }
        },
        {
            "enum7247", PropertyType::Enum, nullptr,
            [](void* instance) -> void* { return &static_cast<::Batch7247ValueElement*>(instance)->enum_value; },
            [](void* instance, void* data) { static_cast<::Batch7247ValueElement*>(instance)->enum_value = *static_cast<int*>(data); }
        },
        {
            "null7247", PropertyType::Int, nullptr,
            [](void*) -> void* { return nullptr; },
            [](void*, void*) {}
        },
        {
            "unsupported7247", PropertyType::Struct, nullptr,
            [](void* instance) -> void* { return &static_cast<::Batch7247ValueElement*>(instance)->unsupported_value; },
            [](void*, void*) {}
        }
    };
    type_registry[typeid(::Batch7247ValueElement)] = type_info;
}
} // namespace Salix

namespace {
void batch7247_register_value_element() {
    Salix::ByteMirror::register_all_types();
    Salix::ByteMirror::register_type<Batch7247ValueElement>();
}

std::optional<Salix::Property> batch7247_value_property(const std::string& name) {
    const auto* info = Salix::ByteMirror::get_type_info(typeid(Batch7247ValueElement));
    if (!info) return std::nullopt;
    for (const auto& property : info->properties) {
        if (property.name == name) return property;
    }
    return std::nullopt;
}
}

TEST_SUITE("Salix::reflection::ByteMirrorBatch7247") {
    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): info->name == "Batch7247ValueElement".
    TEST_CASE("batch7247 custom reflected value element registers by type") {
        batch7247_register_value_element();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Batch7247ValueElement));
        REQUIRE(info != nullptr);
        CHECK(info->name == "Batch7247ValueElement");
        CHECK(info->type_index.has_value());
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): info->type_index == std::type_index(typeid(Batch7247ValueElement)).
    TEST_CASE("batch7247 custom reflected value element registers by name") {
        batch7247_register_value_element();
        const auto* info = Salix::ByteMirror::get_type_info_by_name("Batch7247ValueElement");
        REQUIRE(info != nullptr);
        CHECK(info->type_index == std::type_index(typeid(Batch7247ValueElement)));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): info->ancestor->name == "Element".
    TEST_CASE("batch7247 custom reflected value element keeps Element ancestor") {
        batch7247_register_value_element();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Batch7247ValueElement));
        REQUIRE(info != nullptr);
        REQUIRE(info->ancestor != nullptr);
        CHECK(info->ancestor->name == "Element");
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): info->properties.size() == 5.
    TEST_CASE("batch7247 custom reflected value element exposes five own properties") {
        batch7247_register_value_element();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Batch7247ValueElement));
        REQUIRE(info != nullptr);
        CHECK(info->properties.size() == 5);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): point.x == 72.
    TEST_CASE("batch7247 get property value reaches Point variant branch") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        const auto value = Salix::ByteMirror::get_property_value(&element, "point7247");
        REQUIRE(std::holds_alternative<Salix::Point>(value));
        const auto point = std::get<Salix::Point>(value);
        CHECK(point.x == 72);
        CHECK(point.y == 47);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): rect.x == 7.
    TEST_CASE("batch7247 get property value reaches Rect variant branch") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        const auto value = Salix::ByteMirror::get_property_value(&element, "rect7247");
        REQUIRE(std::holds_alternative<Salix::Rect>(value));
        const auto rect = std::get<Salix::Rect>(value);
        CHECK(rect.x == 7);
        CHECK(rect.y == 2);
        CHECK(rect.w == 4);
        CHECK(rect.h == 7);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<int>(value) == 7247.
    TEST_CASE("batch7247 get property value reaches plain Enum integer branch") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        const auto value = Salix::ByteMirror::get_property_value(&element, "enum7247");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 7247);
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): std::get<int>(value) == 0.
    TEST_CASE("batch7247 null reflected getter returns default property variant") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        const auto value = Salix::ByteMirror::get_property_value(&element, "null7247");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<int>(value) == 0.
    TEST_CASE("batch7247 unsupported reflected type reaches default property conversion") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        const auto value = Salix::ByteMirror::get_property_value(&element, "unsupported7247");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): std::get<int>(value) == 0.
    TEST_CASE("batch7247 missing custom property still returns default variant") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        const auto value = Salix::ByteMirror::get_property_value(&element, "missing7247");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): point.x == -72.
    TEST_CASE("batch7247 Point branch preserves negative coordinates") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        element.point.x = -72;
        element.point.y = -47;
        const auto point = std::get<Salix::Point>(
            Salix::ByteMirror::get_property_value(&element, "point7247"));
        CHECK(point.x == -72);
        CHECK(point.y == -47);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): rect.x == -7.
    TEST_CASE("batch7247 Rect branch preserves signed geometry") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        element.rect = Salix::Rect(-7, -2, 40, 70);
        const auto rect = std::get<Salix::Rect>(
            Salix::ByteMirror::get_property_value(&element, "rect7247"));
        CHECK(rect.x == -7);
        CHECK(rect.y == -2);
        CHECK(rect.w == 40);
        CHECK(rect.h == 70);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): std::get<int>(value) == -7247.
    TEST_CASE("batch7247 Enum branch preserves negative integer representation") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        element.enum_value = -7247;
        const auto value = Salix::ByteMirror::get_property_value(&element, "enum7247");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == -7247);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): point.x == -7.
    TEST_CASE("batch7247 reflected Point setter feeds value lookup") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        auto property = batch7247_value_property("point7247");
        REQUIRE(property.has_value());
        Salix::Point replacement{-7, 247};
        property->set_data(&element, &replacement);
        const auto point = std::get<Salix::Point>(
            Salix::ByteMirror::get_property_value(&element, "point7247"));
        CHECK(point.x == -7);
        CHECK(point.y == 247);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): rect == replacement.
    TEST_CASE("batch7247 reflected Rect setter feeds value lookup") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        auto property = batch7247_value_property("rect7247");
        REQUIRE(property.has_value());
        Salix::Rect replacement(72, 47, 24, 7);
        property->set_data(&element, &replacement);
        const auto rect = std::get<Salix::Rect>(
            Salix::ByteMirror::get_property_value(&element, "rect7247"));
        CHECK(rect == replacement);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<int>( Salix::ByteMirror::get_property_value(&element, "enum7247")) == 247.
    TEST_CASE("batch7247 reflected Enum setter feeds value lookup") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        auto property = batch7247_value_property("enum7247");
        REQUIRE(property.has_value());
        int replacement = 247;
        property->set_data(&element, &replacement);
        CHECK(std::get<int>(
            Salix::ByteMirror::get_property_value(&element, "enum7247")) == 247);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): handles.size() == 8.
    TEST_CASE("batch7247 live handles include custom and inherited properties") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        auto handles = Salix::ByteMirror::create_handles_for(&element);
        CHECK(handles.size() == 8);
    }

    // QA-006 teaching: Reflection metadata selects the typed getter/setter for the actual Element. Live handle/value lookup reads the current field, using neutral fallback for missing/unsupported data; writes obey the installed callback, not raw offset guesses.
    // Observable (CHECK): std::get<Salix::Point>(value).x == 72.
    TEST_CASE("batch7247 live handles expose custom Point value") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        auto handles = Salix::ByteMirror::create_handles_for(&element);
        const auto it = std::find_if(handles.begin(), handles.end(), [](const auto& handle) {
            return handle->get_name() == "point7247";
        });
        REQUIRE(it != handles.end());
        const auto value = (*it)->get_value();
        REQUIRE(std::holds_alternative<Salix::Point>(value));
        CHECK(std::get<Salix::Point>(value).x == 72);
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK_FALSE): std::get<bool>(value).
    TEST_CASE("batch7247 inherited visible property converts to Bool") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        element.set_visibility(false);
        const auto value = Salix::ByteMirror::get_property_value(&element, "visible");
        REQUIRE(std::holds_alternative<bool>(value));
        CHECK_FALSE(std::get<bool>(value));
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): std::get<std::string>(value) == "ValueElement7247".
    TEST_CASE("batch7247 inherited name property converts to String") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        element.set_name("ValueElement7247");
        const auto value = Salix::ByteMirror::get_property_value(&element, "name");
        REQUIRE(std::holds_alternative<std::string>(value));
        CHECK(std::get<std::string>(value) == "ValueElement7247");
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): std::holds_alternative<std::uint64_t>(value).
    TEST_CASE("batch7247 inherited id property converts to UInt64") {
        batch7247_register_value_element();
        Batch7247ValueElement element;
        const auto value = Salix::ByteMirror::get_property_value(&element, "id");
        CHECK(std::holds_alternative<std::uint64_t>(value));
    }

    // QA-006 teaching: Registry lookups distinguish absent type/name from registered descriptors; null metadata and unknown dynamic type must not fabricate a valid property handle.
    // Observable (CHECK): std::get<int>(value) == 0.
    TEST_CASE("batch7247 null element property lookup remains default") {
        batch7247_register_value_element();
        const auto value = Salix::ByteMirror::get_property_value(nullptr, "point7247");
        REQUIRE(std::holds_alternative<int>(value));
        CHECK(std::get<int>(value) == 0);
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): info->properties.size() == 5.
    TEST_CASE("batch7247 repeated custom registration remains stable") {
        batch7247_register_value_element();
        Salix::ByteMirror::register_type<Batch7247ValueElement>();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Batch7247ValueElement));
        REQUIRE(info != nullptr);
        CHECK(info->properties.size() == 5);
        CHECK(info->name == "Batch7247ValueElement");
    }

    // QA-006 teaching: TypeInfo links the actual ancestor metadata; flattened properties visit derived descriptors before ancestor fields. The returned list is a copy, preserving inherited Element identity metadata.
    // Observable (CHECK): properties.front().name == "point7247".
    TEST_CASE("batch7247 flattened custom properties precede inherited Element fields") {
        batch7247_register_value_element();
        const auto* info = Salix::ByteMirror::get_type_info(typeid(Batch7247ValueElement));
        REQUIRE(info != nullptr);
        const auto properties = Salix::ByteMirror::get_all_properties_for_type(info);
        REQUIRE(properties.size() == 8);
        CHECK(properties.front().name == "point7247");
        CHECK(properties[5].name == "id");
    }

    // QA-006 teaching: Static ByteMirror registries use canonical type/name keys and replace entries on registration. Built-ins and custom descriptors must remain independently queryable; tests do not execute scripts or alter production ownership.
    // Observable (CHECK): transform->name == "Transform".
    TEST_CASE("batch7247 custom registration leaves canonical Transform reflection intact") {
        batch7247_register_value_element();
        const auto* transform = Salix::ByteMirror::get_type_info(typeid(Salix::Transform));
        REQUIRE(transform != nullptr);
        CHECK(transform->name == "Transform");
        CHECK(batch1147_has_property(Salix::ByteMirror::get_all_properties_for_type(transform), "position"));
    }
}
