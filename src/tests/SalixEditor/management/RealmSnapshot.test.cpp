// QA-006 educational contract: RealmSnapshot fossilizes authored EntityArchetype/ElementArchetype records and typed reflected properties for dirty-state comparison.
// The snapshot must deep-copy YAML, preserve source-path provenance and keep indexes keyed by full SimpleGuid, not by mutable display names.
// RealmLoader/File fixtures are isolated test data; malformed reflected values fall back to a raw YAML baseline without manufacturing typed values.
// Tests for Editor/management/RealmSnapshot.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/management/RealmSnapshot.h>
#include "../fixtures/RealmFixtures.h"

namespace {
namespace coverage_batch_001 {
namespace {
using namespace EditorCri;
auto sample() { register_types(); auto a=entity(); a.elements.push_back(element()); return std::vector<EntityArchetype>{a}; }
auto snap(const std::vector<EntityArchetype>& a) { return RealmSnapshot::load_from_entity_archetype_vector(a); }
}
TEST_SUITE("EditorCRI001_RealmSnapshot") {
    // QA-006 teaching: Empty snapshot starts with no entity/element indexes, not a hidden default authored entity.
    TEST_CASE("CRI001 RealmSnapshot: empty snapshot has no entries") {
        RealmSnapshot s; CHECK(s.get_entity_map().empty()); CHECK(s.get_entity_by_id(id(1))==nullptr); CHECK(s.get_element_by_id(id(2))==nullptr); CHECK(s.validate_snapshot({}));
    }

    // QA-006 teaching: Move construction and assignment transfer stored source-path provenance without reading or creating a new file.
    TEST_CASE("CRI001 RealmSnapshot: source path survives move construction and assignment") {
        RealmSnapshot a; a.set_source_file_path("first.realm"); RealmSnapshot b(std::move(a)); CHECK(b.get_source_file_path()=="first.realm"); RealmSnapshot c; c=std::move(b); CHECK(c.get_source_file_path()=="first.realm");
    }

    // QA-006 teaching: File-backed snapshot factory must retain its actual source path and the authored entities it parsed.
    TEST_CASE("CRI001 RealmSnapshot: file factory keeps source path and entities") {
        TempRealm f; auto p=f.write("Entities: [{name: Root, id: 9}]"); auto s=RealmSnapshot::load_from_file(p); CHECK(s.get_source_file_path()==p); REQUIRE(s.get_entity_by_id(id(9))); CHECK(s.get_entity_by_id(id(9))->name=="Root");
    }

    // QA-006 teaching: Vector factory builds entity and element GUID indexes so later dirty checks can locate the original baseline.
    TEST_CASE("CRI001 RealmSnapshot: vector factory indexes entities and elements") {
        auto a=sample(); auto s=snap(a); REQUIRE(s.get_entity_by_id(a[0].id)); REQUIRE(s.get_element_by_id(a[0].elements[0].id)); CHECK(s.get_entity_by_id(a[0].id)->name=="Player"); CHECK(s.get_element_by_id(a[0].elements[0].id)->owner_id==a[0].id); CHECK(s.validate_snapshot(a));
    }

    // QA-006 teaching: Snapshot YAML must be deeply cloned: editing live authored properties later cannot mutate fossilized baseline values.
    TEST_CASE("CRI001 RealmSnapshot: snapshot YAML remains independent of subsequent live edits") {
        auto a=sample(); auto s=snap(a); auto eid=a[0].elements[0].id; a[0].elements[0].data["name"]="Changed"; REQUIRE(s.get_element_by_id(eid)); CHECK(s.get_element_by_id(eid)->data["name"].as<std::string>()=="Transform"); REQUIRE(s.get_initial_element_data_as_string(eid)); CHECK(YAML::Load(*s.get_initial_element_data_as_string(eid))["name"].as<std::string>()=="Transform");
    }

    // QA-006 teaching: Entity validation rejects missing identities and renamed authored entities, even when vector lengths remain equal.
    TEST_CASE("CRI001 RealmSnapshot: validation rejects missing and renamed entities") {
        auto a=sample(); auto s=snap(a); CHECK_FALSE(s.validate_snapshot({})); a[0].name="Renamed"; CHECK_FALSE(s.validate_snapshot(a));
    }

    // QA-006 teaching: Hierarchy and component YAML edits must make validation fail, not merely count the same entries.
    TEST_CASE("CRI001 RealmSnapshot: validation rejects hierarchy and element data changes") {
        auto a=sample(); auto s=snap(a); a[0].parent_id=id(9); CHECK_FALSE(s.validate_snapshot(a)); a[0].parent_id=SimpleGuid::invalid(); a[0].elements[0].data["name"]="Other"; CHECK_FALSE(s.validate_snapshot(a));
    }

    // QA-006 teaching: Typed fossilized properties must detect edited or removed YAML keys after baseline creation.
    TEST_CASE("CRI001 RealmSnapshot: fossilized property comparisons detect edits and missing keys") {
        auto a=sample(); auto s=snap(a); auto eid=a[0].elements[0].id; REQUIRE(s.get_fossilized_data_for_element(eid)); CHECK_FALSE(s.has_element_property_changed(eid,"name",PropertyValue{std::string("Transform")})); CHECK(s.has_element_property_changed(eid,"name",PropertyValue{std::string("Other")})); CHECK(s.has_element_property_changed(eid,"absent",PropertyValue{1})); CHECK(s.has_element_property_changed(id(9),"name",PropertyValue{1}));
    }

    // QA-006 teaching: If an expected baseline entry is absent, it is modified rather than implicitly equal to an empty object.
    TEST_CASE("CRI001 RealmSnapshot: missing snapshot entries are reported as modified") {
        RealmSnapshot s; auto a=entity(); auto e=element(); CHECK(s.is_entity_modified(a)); CHECK(s.is_element_modified(e)); CHECK(s.get_initial_element_data_as_string(e.id)==nullptr); CHECK(s.get_initial_data_property_value(e.id,"name").empty());
    }

    // QA-006 teaching: Dirty checks use reflected property values to detect actual authored edits after initialization.
    TEST_CASE("CRI001 RealmSnapshot: entity dirty detection tracks reflected value edits") {
        auto a=sample(); auto s=snap(a); CHECK_FALSE(s.is_entity_modified(a[0])); a[0].elements[0].data["name"]="Changed"; CHECK(s.is_entity_modified(a[0]));
    }
}
} // namespace coverage_batch_001
} // namespace

namespace {
namespace coverage_batch_003 {
namespace {
using namespace EditorCri;
std::vector<EntityArchetype> model(){register_types();auto a=entity(11,"Root");a.elements.push_back(element("Transform",201,"{name: Transform, visible: true}"));a.elements[0].owner_id=a.id;return {a};}
}
TEST_SUITE("EditorCRI003_RealmSnapshot") {
    // QA-006 teaching: Replacing an entity with a new ID cannot pass validation just because Realm size is unchanged.
    TEST_CASE("CRI003 RealmSnapshot: same size with replaced entity ID rejected") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);a[0].id=id(99);CHECK_FALSE(s.validate_snapshot(a));
    }

    // QA-006 teaching: Changing ordered child IDs is an authored hierarchy difference, independent of names.
    TEST_CASE("CRI003 RealmSnapshot: child list mismatch rejected") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);a[0].child_ids.push_back(id(12));CHECK_FALSE(s.validate_snapshot(a));
    }

    // QA-006 teaching: Dropping a component changes an entity even if the remaining components are unchanged.
    TEST_CASE("CRI003 RealmSnapshot: element count mismatch rejected") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);a[0].elements.clear();CHECK_FALSE(s.validate_snapshot(a));
    }

    // QA-006 teaching: Component GUID replacement cannot masquerade as identical metadata simply because names or types match.
    TEST_CASE("CRI003 RealmSnapshot: element ID mismatch rejected") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);a[0].elements[0].id=id(202);CHECK_FALSE(s.validate_snapshot(a));
    }

    // QA-006 teaching: Changing component type under a retained ID is a real authored difference.
    TEST_CASE("CRI003 RealmSnapshot: element type mismatch rejected") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);a[0].elements[0].type_name="Other";CHECK_FALSE(s.validate_snapshot(a));
    }

    // QA-006 teaching: New-state UI metadata must mark an entity/element dirty even when other authored fields match the source.
    TEST_CASE("CRI003 RealmSnapshot: new state marks otherwise identical entity and element dirty") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);a[0].state=ArchetypeState::New;CHECK(s.is_entity_modified(a[0]));a[0].state=ArchetypeState::UnModified;a[0].elements[0].state=ArchetypeState::New;CHECK(s.is_element_modified(a[0].elements[0]));
    }

    // QA-006 teaching: Owner ID and duplication permission are independently checked as meaningful component metadata changes.
    TEST_CASE("CRI003 RealmSnapshot: owner and duplication changes independently marked dirty") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);auto& e=a[0].elements[0];e.owner_id=id(99);CHECK(s.is_element_modified(e));e.owner_id=a[0].id;e.allows_duplication=false;CHECK(s.is_element_modified(e));
    }

    // QA-006 teaching: Removing a reflected property reduces the authored value graph and must still register as dirty.
    TEST_CASE("CRI003 RealmSnapshot: same count with deleted property still detects change") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);auto& e=a[0].elements[0];e.data.remove("visible");e.data["unreflected"]=true;CHECK(s.is_element_modified(e));
    }

    // QA-006 teaching: Fossilized string property value must remain original after mutable live YAML is edited.
    TEST_CASE("CRI003 RealmSnapshot: fossilized property string retained after live edit") {
        auto a=model();auto s=RealmSnapshot::load_from_entity_archetype_vector(a);auto& e=a[0].elements[0];e.data["name"]="Changed";CHECK(s.get_initial_data_property_value(e.id,"name")=="Transform");CHECK(s.get_initial_data_property_value(e.id,"missing").empty());
    }

    // QA-006 teaching: An unreflected element cannot be proven clean from missing typed property snapshots; raw baseline remains authoritative.
    TEST_CASE("CRI003 RealmSnapshot: unreflected element cannot be declared unchanged from fossilized data") {
        auto a=model();a[0].elements[0].type_name="CRI003Unknown";auto s=RealmSnapshot::load_from_entity_archetype_vector(a);CHECK(s.get_fossilized_data_for_element(a[0].elements[0].id)==nullptr);CHECK(s.is_element_modified(a[0].elements[0]));
    }
}
} // namespace coverage_batch_003
} // namespace

#include <Editor/management/RealmLoader.h>
namespace {
namespace cri007_snapshot {
using namespace EditorCri;

TEST_SUITE("EditorCRI007_RealmSnapshot") {
    // QA-006 teaching: File snapshot indexes each component under its complete authored identifier so lookups are stable.
    TEST_CASE("CRI007 RealmSnapshot: file snapshot indexes each element by authored ID") {
        register_types(); TempRealm f; auto p=f.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 21, name: Local}}}]"); auto s=RealmSnapshot::load_from_file(p); REQUIRE(s.get_element_by_id(id(21))); CHECK(s.get_element_by_id(id(21))->owner_id==id(11)); CHECK(s.get_source_file_path()==p);
    }

    // QA-006 teaching: Reflected properties parsed from file are deep-fossilized by value, not aliases to a temporary YAML node.
    TEST_CASE("CRI007 RealmSnapshot: file snapshot fossilizes reflected values") {
        register_types(); TempRealm f; auto s=RealmSnapshot::load_from_file(f.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 21, name: Local}}}]")); REQUIRE(s.get_fossilized_data_for_element(id(21))); CHECK_FALSE(s.has_element_property_changed(id(21),"name",std::string("Local"))); CHECK(s.has_element_property_changed(id(21),"name",std::string("Edited")));
    }

    // QA-006 teaching: Original YAML text must remain available for comparison even after typed property extraction.
    TEST_CASE("CRI007 RealmSnapshot: file snapshot stores original component YAML") {
        register_types(); TempRealm f; auto s=RealmSnapshot::load_from_file(f.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 21, name: Local}}}]")); auto* original=s.get_initial_element_data_as_string(id(21)); REQUIRE(original); CHECK(YAML::Load(*original)["name"].as<std::string>()=="Local");
    }

    // QA-006 teaching: File-backed and independently parsed model snapshots should agree on content and identity.
    TEST_CASE("CRI007 RealmSnapshot: file snapshot agrees with independently parsed model") {
        register_types(); TempRealm f; auto p=f.write("Entities: [{name: Parent, id: 11}, {name: Child, id: 12, parent: 11, elements: {Transform: {id: 21, name: Local}}}]"); auto s=RealmSnapshot::load_from_file(p); auto model=load_archetypes_from_file(p); CHECK(s.validate_snapshot(model)); CHECK_FALSE(s.is_entity_modified(model[1]));
    }

    // QA-006 teaching: Rewriting the input file after snapshot creation must not retroactively alter its in-memory baseline.
    TEST_CASE("CRI007 RealmSnapshot: file snapshot remains immutable after file is rewritten") {
        register_types(); TempRealm f; auto p=f.write("Entities: [{name: Old, id: 11}]"); auto s=RealmSnapshot::load_from_file(p); f.write("Entities: [{name: New, id: 11}]"); REQUIRE(s.get_entity_by_id(id(11))); CHECK(s.get_entity_by_id(id(11))->name=="Old"); CHECK_FALSE(s.validate_snapshot(load_archetypes_from_file(p)));
    }

    // QA-006 teaching: Unknown component YAML remains in the raw baseline even when no reflection type can decode it.
    TEST_CASE("CRI007 RealmSnapshot: file snapshot keeps unknown component original YAML") {
        register_types(); TempRealm f; auto s=RealmSnapshot::load_from_file(f.write("Entities: [{name: E, id: 11, elements: {Future: {id: 21, payload: [1, 2]}}}]")); REQUIRE(s.get_element_by_id(id(21))); REQUIRE(s.get_initial_element_data_as_string(id(21))); CHECK(YAML::Load(*s.get_initial_element_data_as_string(id(21)))["payload"][1].as<int>()==2); CHECK(s.get_fossilized_data_for_element(id(21))==nullptr);
    }

    // QA-006 teaching: Moving a snapshot preserves its full-width component GUID index and ownership graph.
    TEST_CASE("CRI007 RealmSnapshot: moving file snapshot preserves indexed element identity") {
        register_types(); TempRealm f; auto s=RealmSnapshot::load_from_file(f.write("Entities: [{name: E, id: 11, elements: {Transform: {id: 21}}}]")); auto* e=s.get_element_by_id(id(21)); REQUIRE(e); RealmSnapshot moved(std::move(s)); CHECK(moved.get_element_by_id(id(21))==e);
    }

    // QA-006 teaching: Missing source file is reported without fabricating entity/index contents; requested source path is still recorded.
    TEST_CASE("CRI007 RealmSnapshot: missing file retains source path but has no indexes") {
        TempRealm f; auto s=RealmSnapshot::load_from_file(f.path()); CHECK(s.get_source_file_path()==f.path()); CHECK(s.get_entity_map().empty()); CHECK(s.get_element_by_id(id(21))==nullptr);
    }

    // QA-006 teaching: Components from multiple owners remain separately indexed rather than colliding by display/type names.
    TEST_CASE("CRI007 RealmSnapshot: multiple elements indexed separately across owners") {
        register_types(); TempRealm f; auto s=RealmSnapshot::load_from_file(f.write("Entities: [{name: A, id: 11, elements: {Transform: {id: 21}}}, {name: B, id: 12, elements: {Transform: {id: 22}}}]")); REQUIRE(s.get_element_by_id(id(21))); REQUIRE(s.get_element_by_id(id(22))); CHECK(s.get_element_by_id(id(21))->owner_id==id(11)); CHECK(s.get_element_by_id(id(22))->owner_id==id(12));
    }

    // QA-006 teaching: Duplicate authored source GUIDs must not silently overwrite another baseline and pass equality as if unique.
    TEST_CASE("CRI007 RealmSnapshot: duplicate source IDs cannot masquerade as identical snapshot") {
        auto a=entity(11),b=entity(12); auto s=RealmSnapshot::load_from_entity_archetype_vector({a,b}); CHECK_FALSE(s.validate_snapshot({a,a}));
    }
}
}
}

namespace {
using namespace EditorCri;
EntityArchetype metadata_model(){
    register_types();auto a=entity(11,"Root");a.is_visible=false;a.display_order=3;
    auto e=element("Transform",21,"{name: Local}");e.name="Local";e.owner_id=a.id;e.is_visible=false;e.display_order=5;a.elements.push_back(e);return a;
}
}
TEST_SUITE("EditorCRI011_RealmSnapshot") {
    using namespace EditorCri;
    // QA-006 teaching: Visibility and display order of entities are part of the frozen authored snapshot.
    TEST_CASE("CRI011 RealmSnapshot: snapshot preserves entity visibility and display order") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});auto* stored=s.get_entity_by_id(a.id);REQUIRE(stored);CHECK_FALSE(stored->is_visible);CHECK(stored->display_order==3);CHECK_FALSE(s.is_entity_modified(a));
    }

    // QA-006 teaching: Component visibility/order are likewise snapshot fields and must not be inferred from parent visibility.
    TEST_CASE("CRI011 RealmSnapshot: snapshot preserves component visibility and display order") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});auto* stored=s.get_element_by_id(id(21));REQUIRE(stored);CHECK_FALSE(stored->is_visible);CHECK(stored->display_order==5);CHECK_FALSE(s.is_element_modified(a.elements[0]));
    }

    // QA-006 teaching: After visibility mutation the entity is dirty; restoring the exact baseline clears that difference.
    TEST_CASE("CRI011 RealmSnapshot: changing entity visibility detects dirty state and restoration clears it") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});a.is_visible=true;CHECK(s.is_entity_modified(a));CHECK_FALSE(s.validate_snapshot({a}));a.is_visible=false;CHECK_FALSE(s.is_entity_modified(a));CHECK(s.validate_snapshot({a}));
    }

    // QA-006 teaching: Display-order changes are detected independently of entity identity/name.
    TEST_CASE("CRI011 RealmSnapshot: changing entity display order is detected independently") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});a.display_order=9;CHECK(s.is_entity_modified(a));CHECK_FALSE(s.validate_snapshot({a}));CHECK_FALSE(s.is_element_modified(a.elements[0]));
    }

    // QA-006 teaching: Changing one component's visibility also dirties its owning entity snapshot.
    TEST_CASE("CRI011 RealmSnapshot: changing component visibility marks component and owner dirty") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});a.elements[0].is_visible=true;CHECK(s.is_element_modified(a.elements[0]));CHECK(s.is_entity_modified(a));CHECK_FALSE(s.validate_snapshot({a}));
    }

    // QA-006 teaching: Component display order is an independent authored field that must affect comparison.
    TEST_CASE("CRI011 RealmSnapshot: changing component display order is detected independently") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});a.elements[0].display_order=6;CHECK(s.is_element_modified(a.elements[0]));CHECK(s.is_entity_modified(a));CHECK_FALSE(s.validate_snapshot({a}));
    }

    // QA-006 teaching: Validation checks a component's name metadata even if its property YAML is identical.
    TEST_CASE("CRI011 RealmSnapshot: validation checks metadata name independently of YAML") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});a.elements[0].name="Changed metadata";CHECK_FALSE(s.validate_snapshot({a}));CHECK(s.is_element_modified(a.elements[0]));CHECK(s.get_initial_data_property_value(id(21),"name")=="Local");
    }

    // QA-006 teaching: Component owner GUID changes must be caught independently of YAML contents.
    TEST_CASE("CRI011 RealmSnapshot: validation checks component owner independently of YAML") {
        auto a=metadata_model();auto s=RealmSnapshot::load_from_entity_archetype_vector({a});a.elements[0].owner_id=id(99);CHECK_FALSE(s.validate_snapshot({a}));CHECK(s.is_element_modified(a.elements[0]));
    }

    // QA-006 teaching: Duplicate Entity IDs must not overwrite the first snapshot's fossilized property values.
    TEST_CASE("CRI011 RealmSnapshot: duplicate entity cannot overwrite first fossilized property") {
        auto a=metadata_model();auto duplicate=metadata_model();duplicate.name="Duplicate";duplicate.elements[0].data["name"]="Different";auto s=RealmSnapshot::load_from_entity_archetype_vector({a,duplicate});REQUIRE(s.get_entity_by_id(id(11)));CHECK(s.get_entity_by_id(id(11))->name=="Root");CHECK(s.get_initial_data_property_value(id(21),"name")=="Local");CHECK_FALSE(s.is_entity_modified(a));CHECK_FALSE(s.validate_snapshot({a,duplicate}));
    }

    // QA-006 teaching: Duplicate entity data must not leave orphaned component index entries when forming a snapshot.
    TEST_CASE("CRI011 RealmSnapshot: duplicate entity cannot leave orphan fossilized component entries") {
        auto a=metadata_model();auto duplicate=entity(11,"Duplicate");duplicate.elements.push_back(element("Transform",99,"{name: Orphan}"));auto s=RealmSnapshot::load_from_entity_archetype_vector({a,duplicate});CHECK(s.get_element_by_id(id(99))==nullptr);CHECK(s.get_initial_element_data_as_string(id(99))==nullptr);CHECK(s.get_fossilized_data_for_element(id(99))==nullptr);CHECK(s.validate_snapshot({a}));
    }
}

TEST_SUITE("EditorCRI041_RealmSnapshot") {
    using namespace EditorCri;

    // QA-006 teaching: Malformed reflected property from file keeps raw YAML while other valid typed siblings are still fossilized.
    TEST_CASE("CRI041 RealmSnapshot: malformed file property preserves raw baseline and valid typed siblings") {
        register_types();
        TempRealm f;
        const auto path=f.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 21, name: Local, position: {x: bad, y: 2, z: 3}}}}]");
        auto model=load_archetypes_from_file(path);
        REQUIRE(model.size()==1);
        REQUIRE(model[0].elements.size()==1);
        auto s=RealmSnapshot::load_from_file(path);
        const auto* stored=s.get_element_by_id(id(21));
        REQUIRE(stored);
        CHECK(stored->data["position"]["x"].as<std::string>()=="bad");
        const auto* typed=s.get_fossilized_data_for_element(id(21));
        REQUIRE(typed);
        CHECK(typed->count("position")==0);
        CHECK_FALSE(s.has_element_property_changed(id(21),"name",std::string("Local")));
        CHECK(s.validate_snapshot(model));
        CHECK_FALSE(s.is_entity_modified(model[0]));
    }

    // QA-006 teaching: Repairing malformed YAML changes dirty status and restoring exact malformed baseline can clear it.
    TEST_CASE("CRI041 RealmSnapshot: repairing malformed property marks dirty and restoring it clears dirty") {
        register_types();
        auto a=entity(11,"Root");
        a.elements.push_back(element("Transform",21,"{name: Local, scale: [bad]}"));
        auto s=RealmSnapshot::load_from_entity_archetype_vector({a});
        auto& e=a.elements[0];
        CHECK_FALSE(s.is_element_modified(e));
        e.data["scale"]=YAML::Load("{x: 1, y: 1, z: 1}");
        CHECK(s.is_element_modified(e));
        CHECK(s.is_entity_modified(a));
        CHECK_FALSE(s.validate_snapshot({a}));
        e.data["scale"]=YAML::Load("[bad]");
        CHECK_FALSE(s.is_element_modified(e));
        CHECK_FALSE(s.is_entity_modified(a));
        CHECK(s.validate_snapshot({a}));
    }

    // QA-006 teaching: Introducing malformed YAML where baseline was valid is dirty; parser failure is not equivalence.
    TEST_CASE("CRI041 RealmSnapshot: newly malformed value is dirty against valid typed baseline") {
        register_types();
        auto a=entity(11,"Root");
        a.elements.push_back(element("Transform",21,"{name: Local, position: {x: 1, y: 2, z: 3}}"));
        auto s=RealmSnapshot::load_from_entity_archetype_vector({a});
        auto& e=a.elements[0];
        CHECK_FALSE(s.is_element_modified(e));
        e.data["position"]["x"]="bad";
        CHECK(s.is_element_modified(e));
        CHECK(s.is_entity_modified(a));
        CHECK_FALSE(s.validate_snapshot({a}));
        e.data["position"]["x"]=1;
        CHECK_FALSE(s.is_element_modified(e));
        CHECK_FALSE(s.is_entity_modified(a));
        CHECK(s.validate_snapshot({a}));
    }

    // QA-006 teaching: Nonmapping property payload remains raw data rather than inventing a typed map of default properties.
    TEST_CASE("CRI041 RealmSnapshot: nonmapping payload retains raw data without manufacturing typed values") {
        register_types();
        auto a=entity(11,"Root");
        a.elements.push_back(element("Transform",21,"{}"));
        auto& e=a.elements[0];
        SUBCASE("scalar") {e.data.reset(YAML::Load("invalid"));}
        SUBCASE("sequence") {e.data.reset(YAML::Load("[1,2]"));}
        SUBCASE("null") {e.data.reset(YAML::Load("null"));}
        const auto original=YAML::Dump(e.data);
        auto s=RealmSnapshot::load_from_entity_archetype_vector({a});
        REQUIRE(s.get_initial_element_data_as_string(id(21)));
        CHECK(*s.get_initial_element_data_as_string(id(21))==original);
        const auto* typed=s.get_fossilized_data_for_element(id(21));
        REQUIRE(typed);
        CHECK(typed->empty());
        CHECK_FALSE(s.is_element_modified(e));
        e.data.reset(YAML::Load("{name: Repaired}"));
        CHECK(s.is_element_modified(e));
        CHECK(s.is_entity_modified(a));
    }
}

TEST_SUITE("EditorCRI053_RealmSnapshot") {
    using namespace EditorCri;

    // QA-006 teaching: Lookups after move assignment distinguish full-width component GUID hits and misses without narrowing.
    TEST_CASE("CRI053 RealmSnapshot: full-width component lookup distinguishes hits and misses after move assignment") {
        register_types();
        auto a=entity(11,"Low"),b=entity(12,"High");
        a.elements.push_back(element("Transform",21,"{name: Low}"));
        b.elements.push_back(element("Transform",4294967317ULL,"{name: High}"));
        a.elements[0].owner_id=a.id;
        b.elements[0].owner_id=b.id;
        auto snapshot=RealmSnapshot::load_from_entity_archetype_vector({a,b});
        const auto* low=snapshot.get_element_by_id(id(21));
        const auto* high=snapshot.get_element_by_id(id(4294967317ULL));
        REQUIRE(low);
        REQUIRE(high);
        CHECK(low!=high);
        CHECK(low->owner_id==a.id);
        CHECK(high->owner_id==b.id);
        CHECK(snapshot.get_element_by_id(id(8589934613ULL))==nullptr);
        CHECK(snapshot.get_element_by_id(SimpleGuid::invalid())==nullptr);
        RealmSnapshot moved;
        moved=std::move(snapshot);
        CHECK(moved.get_element_by_id(id(21))==low);
        CHECK(moved.get_element_by_id(id(8589934613ULL))==nullptr);
        CHECK(moved.get_element_by_id(id(4294967317ULL))==high);
        CHECK(moved.validate_snapshot({a,b}));
    }

    // QA-006 teaching: Malformed camera enum/string values are dirty until restored to exactly the frozen authored baseline.
    TEST_CASE("CRI053 RealmSnapshot: malformed reflected camera string or enum is dirty until restored") {
        register_types();
        EnumRegistry::register_all_enums();
        auto a=entity(11,"Owner");
        a.elements.push_back(element("Camera",21,"{name: Local, projection_mode: Perspective, field_of_view: 45}"));
        auto& e=a.elements[0];
        e.owner_id=a.id;
        auto snapshot=RealmSnapshot::load_from_entity_archetype_vector({a});
        REQUIRE_FALSE(snapshot.is_element_modified(e));
        const auto original=YAML::Dump(e.data);
        const char* key="name";
        SUBCASE("invalid string") {key="name";}
        SUBCASE("invalid enum") {key="projection_mode";}
        e.data[key]=YAML::Load("[invalid]");
        const auto malformed=YAML::Dump(e.data);
        CHECK(snapshot.is_element_modified(e));
        CHECK(snapshot.is_entity_modified(a));
        CHECK_FALSE(snapshot.validate_snapshot({a}));
        CHECK(YAML::Dump(e.data)==malformed);
        e.data.reset(YAML::Load(original));
        CHECK_FALSE(snapshot.is_element_modified(e));
        CHECK_FALSE(snapshot.is_entity_modified(a));
        CHECK(snapshot.validate_snapshot({a}));
    }
}
