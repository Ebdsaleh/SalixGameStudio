// QA-006 teaching: PropertyHandleFactory creates typed editing handles over reflected YAML nodes in owned archetypes.
// QA-006 fixture: register_types() installs the shared reflection catalog; a handle borrows its archetype/YAML storage and must not outlive it.
// QA-006 regression risk: Unknown or absent reflected properties must never be fabricated, and editing one node must not mutate unrelated fields.
// Tests for Editor/reflection/PropertyHandleFactory.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/reflection/PropertyHandleFactory.h>

namespace {
using namespace EditorCri;
using Handles=std::vector<std::unique_ptr<PropertyHandle>>;
PropertyHandle* find(Handles& h,const std::string& name) { for(auto& v:h) if(v->get_name()==name) return v.get(); return nullptr; }
Handles handles(ElementArchetype& e) { register_types(); return PropertyHandleFactory::create_handles_for_element_archetype(&e); }
}
TEST_SUITE("EditorCRI001_PropertyHandleFactory") {
    // QA-006 teaching: A null EntityArchetype has no property graph, so the factory must return an empty owned handle vector.
    TEST_CASE("CRI001 PropertyHandleFactory: null entity yields no handles") {
        CHECK(PropertyHandleFactory::create_handles_for_archetype(nullptr).empty());
    }

    // QA-006 teaching: A null ElementArchetype is also an empty input, not a request to dereference missing YAML.
    TEST_CASE("CRI001 PropertyHandleFactory: null element yields no handles") {
        CHECK(PropertyHandleFactory::create_handles_for_element_archetype(nullptr).empty());
    }

    // QA-006 teaching: Unknown element type must be ignored even when its YAML looks plausible; no unsafe fallback reflection should occur.
    TEST_CASE("CRI001 PropertyHandleFactory: unknown type ignored even with property YAML") {
        auto e=element("CRI001_Missing"); CHECK(handles(e).empty());
    }

    // QA-006 teaching: A registered Transform with an empty YAML map yields no editable fields, not invented default properties.
    TEST_CASE("CRI001 PropertyHandleFactory: registered type with empty map yields no handles") {
        auto e=element("Transform",20001,"{}"); CHECK(handles(e).empty());
    }

    // QA-006 teaching: Only properties both registered in reflection and actually present in YAML become handles; unknown keys remain untouched.
    TEST_CASE("CRI001 PropertyHandleFactory: only reflected present properties exposed") {
        auto e=element("Transform",20001,"{name: T, imaginary: 5}"); auto h=handles(e); REQUIRE(h.size()==1); CHECK(h[0]->get_name()=="name"); CHECK(h[0]->get_type()==PropertyType::String);
    }

    // QA-006 teaching: A string PropertyHandle reads a YAML-backed value and writes updates through to the original node.
    TEST_CASE("CRI001 PropertyHandleFactory: string handle reads and writes its YAML node") {
        auto e=element(); auto h=handles(e); auto* p=find(h,"name"); REQUIRE(p); CHECK(std::get<std::string>(p->get_value())=="Transform"); p->set_value(PropertyValue{std::string("Changed")}); CHECK(e.data["name"].as<std::string>()=="Changed");
    }

    // QA-006 teaching: Vector3 reflected properties are converted from YAML into the typed PropertyValue variant without dropping coordinates.
    TEST_CASE("CRI001 PropertyHandleFactory: vector handle exposes typed value") {
        auto e=element("Transform",20001,"{position: {x: 1,y: 2,z: 3}}"); auto h=handles(e); auto* p=find(h,"position"); REQUIRE(p); CHECK(p->get_type()==PropertyType::Vector3); auto v=std::get<Vector3>(p->get_value()); CHECK(v.x==1); CHECK(v.y==2); CHECK(v.z==3);
    }

    // QA-006 teaching: A bool edit must update its one YAML node and preserve unrelated sibling fields.
    TEST_CASE("CRI001 PropertyHandleFactory: bool handle mutation preserves unrelated fields") {
        auto e=element("Transform",20001,"{visible: true, name: Local}"); auto h=handles(e); auto* p=find(h,"visible"); REQUIRE(p); CHECK(std::get<bool>(p->get_value())); p->set_value(PropertyValue{false}); CHECK_FALSE(e.data["visible"].as<bool>()); CHECK(e.data["name"].as<std::string>()=="Local");
    }

    // QA-006 teaching: Entity-level traversal can skip an unknown element while exposing handles from other known elements in storage order; updates target the correct owner.
    TEST_CASE("CRI001 PropertyHandleFactory: entity handles skip unknown elements and include both known nodes") {
        register_types(); auto a=entity(); a.elements={element("Transform",20001,"{name: First}"),element("CRI001_Missing",20002,"{name: Unknown}"),element("Transform",20003,"{name: Second}")}; auto h=PropertyHandleFactory::create_handles_for_archetype(&a); REQUIRE(h.size()==2); CHECK(std::get<std::string>(h[0]->get_value())=="First"); CHECK(std::get<std::string>(h[1]->get_value())=="Second"); h[1]->set_value(PropertyValue{std::string("Edit")}); CHECK(a.elements[2].data["name"].as<std::string>()=="Edit"); CHECK(a.elements[0].data["name"].as<std::string>()=="First");
    }

    // QA-006 teaching: An entity with no elements has no reflected component handles and returns an empty vector.
    TEST_CASE("CRI001 PropertyHandleFactory: entity with no elements returns no handles") {
        auto a=entity(); CHECK(PropertyHandleFactory::create_handles_for_archetype(&a).empty());
    }
}
