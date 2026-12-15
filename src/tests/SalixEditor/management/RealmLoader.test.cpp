// QA-006: RealmLoader has TWO intentional contracts: load_archetypes_from_file is a permissive legacy Editor preview reader that can skip malformed siblings; read_authored_realm_* is a strict, all-or-nothing conversion/authoring input parser.
// TempRealm/HeadlessGuiFixtures own isolated YAML, native YAML (.realmy/.rlmy), binary (.realm/.rlm) and runtime-export test paths. Reflection/asset preview helpers are test-scoped; strict structural validation alone does NOT instantiate a game or load images.
// Later Planar2D conversion cases exercise project-root containment, typed fields, texture verification and staged runtime publication. Unknown user files must never be silently overwritten; successful staged output and native authored source have distinct identities.
#include <Salix/management/RealmFormat.h>
// Tests for Editor/management/RealmLoader.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../fixtures/HeadlessGuiFixtures.h"
#include <Editor/management/RealmLoader.h>
#include <Editor/management/AuthoredRealmBuilder.h>
#include <Editor/management/EditorRealmManager.h>
#include <Editor/ArchetypeInstantiator.h>
#include <Salix/reflection/EnumRegistry.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/BoxCollider.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Sprite2D.h>
#include <iterator>
#include <Salix/assets/AssetManager.h>
#include <Salix/core/InitContext.h>
#include <Salix/management/ProjectDescriptor.h>

namespace {
using namespace EditorCri;
auto load(TempRealm& f, const std::string& yaml) { return load_archetypes_from_file(f.write(yaml)); }
}
TEST_SUITE("EditorCRI001_RealmLoader") {
    // QA-006 teaching: Permissive legacy preview load of a nonexistent YAML path returns an empty archetype vector, not fabricated entities.
    TEST_CASE("CRI001 RealmLoader: missing file returns empty") {
        TempRealm f; CHECK(load_archetypes_from_file(f.path()).empty());
    }

    // QA-006 teaching: Malformed YAML parse failure must return an empty model rather than throwing into editor event processing.
    TEST_CASE("CRI001 RealmLoader: invalid YAML returns empty") {
        TempRealm f; CHECK(load(f,"Entities: [").empty());
    }

    // QA-006 teaching: Missing Entities key or a map instead of an entity sequence is invalid for legacy preview input.
    TEST_CASE("CRI001 RealmLoader: missing or nonsequence Entities rejected") {
        TempRealm f; CHECK(load(f,"Other: []").empty()); CHECK(load(f,"Entities: {name: Bad}").empty());
    }

    // QA-006 teaching: A syntactically valid empty Entities sequence represents an intentionally empty authored world.
    TEST_CASE("CRI001 RealmLoader: empty entity sequence accepted") {
        TempRealm f; CHECK(load(f,"Entities: []").empty());
    }

    // QA-006 teaching: Entity ID/name must survive parsing and absent parent defaults to invalid root identity.
    TEST_CASE("CRI001 RealmLoader: identity and root defaults preserved") {
        TempRealm f; auto r=load(f,"Entities: [{name: Root, id: 10001}]"); REQUIRE(r.size()==1); CHECK(r[0].name=="Root"); CHECK(r[0].id==id(10001)); CHECK_FALSE(r[0].parent_id.is_valid());
    }

    // QA-006 teaching: Legacy preview reader may skip malformed entity records while retaining a valid later sibling; not the strict conversion policy.
    TEST_CASE("CRI001 RealmLoader: invalid entities skipped without dropping valid siblings") {
        TempRealm f; auto r=load(f,"Entities: [bad, {name: NoId}, {id: 3}, {name: BadId, id: nope}, {name: Good, id: 9}]"); REQUIRE(r.size()==1); CHECK(r[0].id==id(9));
    }

    // QA-006 teaching: An authored forward parent ID can be preserved, while self-parenting is corrected to a safe root.
    TEST_CASE("CRI001 RealmLoader: parent references and self parenting") {
        TempRealm f; auto r=load(f,"Entities: [{name: Child, id: 2, parent: 1}, {name: Self, id: 3, parent: 3}, {name: Root, id: 1, parent: null}]"); REQUIRE(r.size()==3); CHECK(r[0].parent_id==id(1)); CHECK_FALSE(r[1].parent_id.is_valid()); CHECK_FALSE(r[2].parent_id.is_valid());
    }

    // QA-006 teaching: Element ID, owner, duplication policy and display name are metadata; only reflected/user fields remain in property YAML.
    TEST_CASE("CRI001 RealmLoader: element metadata separated from property YAML") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 1, elements: {Transform: {id: 2, name: Local, allows_duplication: false, position: {x: 1,y: 2,z: 3}}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); const auto& e=r[0].elements[0]; CHECK(e.id==id(2)); CHECK(e.owner_id==id(1)); CHECK(e.name=="Local"); CHECK_FALSE(e.allows_duplication); CHECK_FALSE(e.data["id"]); CHECK_FALSE(e.data["allows_duplication"]); CHECK(e.data["position"]["x"].as<int>()==1);
    }

    // QA-006 teaching: Unregistered component type and nested payload remain authored raw YAML so Editor does not erase future-version data.
    TEST_CASE("CRI001 RealmLoader: unknown component data and legacy name preserved") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 1, elements: {FutureType: {id: 2, payload: [4,5]}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); const auto& e=r[0].elements[0]; CHECK(e.type_name=="FutureType"); CHECK(e.name=="FutureType"); CHECK(e.data["name"].as<std::string>()=="FutureType"); CHECK(e.allows_duplication); CHECK(e.data["payload"][1].as<int>()==5);
    }

    // QA-006 teaching: A malformed element record is skipped independently, leaving its valid owner and good sibling components.
    TEST_CASE("CRI001 RealmLoader: malformed elements skipped independently") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 1, elements: {Bad: 3, Missing: {name: X}, Invalid: {id: nope}, BadFlag: {id: 4, allows_duplication: nope}, Good: {id: 5}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); CHECK(r[0].elements[0].id==id(5));
    }
}


namespace {
using namespace EditorCri;
}
TEST_SUITE("EditorCRI007_RealmLoader") {
    using namespace EditorCri;
    // QA-006 teaching: Root YAML of the wrong node kind cannot be interpreted as an Entities document.
    TEST_CASE("CRI007 RealmLoader: non scalar root yields empty model") {
        TempRealm f; CHECK(load(f,"[1, 2, 3]").empty());
    }

    // QA-006 teaching: Invalid parent encoding falls back to root for permissive preview, without changing valid identity.
    TEST_CASE("CRI007 RealmLoader: malformed parent field falls back to root") {
        TempRealm f; auto r=load(f,"Entities: [{name: Root, id: 11, parent: invalid}]"); REQUIRE(r.size()==1); CHECK_FALSE(r[0].parent_id.is_valid());
    }

    // QA-006 teaching: Zero parent ID is the explicit no-parent/root sentinel.
    TEST_CASE("CRI007 RealmLoader: zero parent is treated as root") {
        TempRealm f; auto r=load(f,"Entities: [{name: Root, id: 11, parent: 0}]"); REQUIRE(r.size()==1); CHECK_FALSE(r[0].parent_id.is_valid());
    }

    // QA-006 teaching: Full-width SimpleGuid beyond 32 bits must retain identity without narrowing during YAML parse.
    TEST_CASE("CRI007 RealmLoader: uint64 identity beyond 32 bits survives loading") {
        TempRealm f; auto r=load(f,"Entities: [{name: Large, id: 4294967297, parent: 4294967296}]"); REQUIRE(r.size()==1); CHECK(r[0].id==id(4294967297ULL)); CHECK(r[0].parent_id==id(4294967296ULL));
    }

    // QA-006 teaching: Empty elements mapping is legal; parent entity must not be discarded for lacking components.
    TEST_CASE("CRI007 RealmLoader: empty elements mapping preserves entity") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: {}}]"); REQUIRE(r.size()==1); CHECK(r[0].elements.empty());
    }

    // QA-006 teaching: Wrong-shaped elements section is skipped while the surrounding valid entity remains loadable.
    TEST_CASE("CRI007 RealmLoader: nonmapping elements are ignored without dropping entity") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: [one,two]}]"); REQUIRE(r.size()==1); CHECK(r[0].elements.empty());
    }

    // QA-006 teaching: Nested component maps/sequences remain structured YAML rather than flattening values into strings.
    TEST_CASE("CRI007 RealmLoader: nested component data remains structured") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: {Future: {id: 21, settings: {enabled: true, list: [a,b]}}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); auto n=r[0].elements[0].data["settings"]; CHECK(n["enabled"].as<bool>()); CHECK(n["list"][1].as<std::string>()=="b");
    }

    // QA-006 teaching: Invalid element display name skips just that malformed component instead of dropping the containing entity.
    TEST_CASE("CRI007 RealmLoader: invalid element name skips only malformed component") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: {Bad: {id: 21, name: [a,b]}, Good: {id: 22}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); CHECK(r[0].elements[0].id==id(22));
    }

    // QA-006 teaching: Parsed components receive the full GUID of their actual parent; same type in two entities must not alias owner.
    TEST_CASE("CRI007 RealmLoader: owner IDs assigned to components in separate entities") {
        TempRealm f; auto r=load(f,"Entities: [{name: A, id: 11, elements: {Transform: {id: 21}}}, {name: B, id: 12, elements: {Transform: {id: 22}}}]"); REQUIRE(r.size()==2); REQUIRE(r[0].elements.size()==1); REQUIRE(r[1].elements.size()==1); CHECK(r[0].elements[0].owner_id==id(11)); CHECK(r[1].elements[0].owner_id==id(12));
    }

    // QA-006 teaching: Separate calls to legacy parser create independent YAML nodes so edits to one result do not mutate the other.
    TEST_CASE("CRI007 RealmLoader: repeated loads do not share mutable YAML nodes") {
        TempRealm f; auto path=f.write("Entities: [{name: E, id: 11, elements: {Transform: {id: 21, name: Original}}}]"); auto a=load_archetypes_from_file(path),b=load_archetypes_from_file(path); REQUIRE(a.size()==1); REQUIRE(b.size()==1); a[0].elements[0].data["name"]="Edited"; CHECK(b[0].elements[0].data["name"].as<std::string>()=="Original");
    }
}


TEST_SUITE("EditorCRI011_RealmLoader") {
    using namespace EditorCri;
    // QA-006 teaching: Zero/invalid entity ID is rejected without preventing independently valid siblings from being loaded.
    TEST_CASE("CRI011 RealmLoader: zero entity identity rejected while valid siblings load") {
        TempRealm f;auto r=load(f,"Entities: [{name: Invalid, id: 0}, {name: Valid, id: 11}]");REQUIRE(r.size()==1);CHECK(r[0].id==id(11));
    }

    // QA-006 teaching: Duplicate entity ID must preserve first fully parsed record and avoid a later overwrite.
    TEST_CASE("CRI011 RealmLoader: duplicate entity identity preserves first complete record") {
        TempRealm f;auto r=load(f,"Entities: [{name: First, id: 11}, {name: Duplicate, id: 11}, {name: Next, id: 12}]");REQUIRE(r.size()==2);CHECK(r[0].name=="First");CHECK(r[1].id==id(12));
    }

    // QA-006 teaching: A rejected duplicate entity cannot reserve component IDs that a later valid entity needs.
    TEST_CASE("CRI011 RealmLoader: duplicate entity cannot reserve component IDs from later valid entities") {
        TempRealm f;auto r=load(f,"Entities: [{name: First, id: 11}, {name: Duplicate, id: 11, elements: {Transform: {id: 21}}}, {name: Valid, id: 12, elements: {Transform: {id: 21}}}]");REQUIRE(r.size()==2);REQUIRE(r[1].elements.size()==1);CHECK(r[1].elements[0].owner_id==id(12));
    }

    // QA-006 teaching: Invalid zero component ID is skipped but the containing entity survives with valid components.
    TEST_CASE("CRI011 RealmLoader: invalid zero component does not discard valid owner") {
        TempRealm f;auto r=load(f,"Entities: [{name: Root, id: 11, elements: {Bad: {id: 0}, Good: {id: 21}}}]");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].id==id(21));
    }

    // QA-006 teaching: Duplicate component GUID inside one owner retains first entry rather than introducing ambiguity.
    TEST_CASE("CRI011 RealmLoader: duplicate component IDs within one entity preserve first") {
        TempRealm f;auto r=load(f,"Entities: [{name: Root, id: 11, elements: {First: {id: 21, name: Original}, Second: {id: 21, name: Duplicate}}}]");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].type_name=="First");CHECK(r[0].elements[0].name=="Original");
    }

    // QA-006 teaching: Component GUID collision across owners must not produce an aliased element lookup.
    TEST_CASE("CRI011 RealmLoader: duplicate component IDs across owners preserve unique lookup") {
        TempRealm f;auto r=load(f,"Entities: [{name: A, id: 11, elements: {Transform: {id: 21}}}, {name: B, id: 12, elements: {Sprite2D: {id: 21}, Camera: {id: 22}}}]");REQUIRE(r.size()==2);REQUIRE(r[0].elements.size()==1);REQUIRE(r[1].elements.size()==1);CHECK(r[0].elements[0].owner_id==id(11));CHECK(r[1].elements[0].id==id(22));
    }

    // QA-006 teaching: Malformed component cannot reserve an ID in the global parser bookkeeping.
    TEST_CASE("CRI011 RealmLoader: malformed component does not reserve its ID") {
        TempRealm f;auto r=load(f,"Entities: [{name: Root, id: 11, elements: {Bad: {id: 21, name: [bad]}, Good: {id: 21, name: Valid}}}]");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].name=="Valid");
    }

    // QA-006 teaching: Malformed entity name means its GUID cannot reserve a slot against later valid entity.
    TEST_CASE("CRI011 RealmLoader: malformed entity name does not reserve its ID") {
        TempRealm f;auto r=load(f,"Entities: [{name: [bad], id: 11}, {name: Valid, id: 11}]");REQUIRE(r.size()==1);CHECK(r[0].name=="Valid");
    }

    // QA-006 teaching: Sequence-shaped component value is invalid here; skip it without discarding other component mappings.
    TEST_CASE("CRI011 RealmLoader: sequence component key skips only invalid component") {
        TempRealm f;auto r=load(f,"Entities:\n - name: Root\n   id: 11\n   elements:\n     ? [Bad, Key]\n     : {id: 21}\n     Good: {id: 22}\n");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].id==id(22));
    }

    // QA-006 teaching: Null component node cannot be treated as an empty valid component with a made-up ID.
    TEST_CASE("CRI011 RealmLoader: null component key skips only invalid component") {
        TempRealm f;auto r=load(f,"Entities: [{name: Root, id: 11, elements: {null: {id: 21}, Good: {id: 22}}}]");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].type_name=="Good");
    }
}

#include <iostream>
#include <sstream>
#include <streambuf>
#include <string_view>

namespace {
using namespace EditorCri;

// Simulate an unavailable diagnostic output sink. Returning a short write
// makes the real ostream report a failure; the loader itself is not mocked.
struct FailingLoaderOutput : std::stringbuf {
    std::string_view target;
    int failures=0;
    explicit FailingLoaderOutput(std::string_view text):target(text){}
    std::streamsize xsputn(const char* text,std::streamsize count) override {
        if(std::string_view(text,static_cast<std::size_t>(count)).find(target)!=std::string_view::npos) {
            ++failures;
            return 0;
        }
        return std::stringbuf::xsputn(text,count);
    }
};

struct LoaderOutputGuard {
    FailingLoaderOutput output;
    std::ostringstream errors;
    std::streambuf* previous_out=std::cout.rdbuf();
    std::streambuf* previous_err=std::cerr.rdbuf();
    std::ostream* previous_tie=std::cerr.tie();
    std::ios::iostate previous_mask=std::cout.exceptions();
    std::ios::iostate previous_out_state=std::cout.rdstate();
    std::ios::iostate previous_err_state=std::cerr.rdstate();

    explicit LoaderOutputGuard(std::string_view target):output(target) {
        REQUIRE(std::cout.good());
        REQUIRE(std::cerr.good());
        // Allow the catch handler to report errors independently of cout.
        std::cerr.tie(nullptr);
        std::cerr.rdbuf(errors.rdbuf());
        std::cout.rdbuf(&output);
        std::cout.exceptions(std::ios::badbit | std::ios::failbit);
    }
    ~LoaderOutputGuard() {
        std::cout.exceptions(std::ios::goodbit);
        std::cout.rdbuf(previous_out);
        std::cout.clear(previous_out_state);
        std::cout.exceptions(previous_mask);
        std::cerr.rdbuf(previous_err);
        std::cerr.clear(previous_err_state);
        std::cerr.tie(previous_tie);
    }
    LoaderOutputGuard(const LoaderOutputGuard&)=delete;
    LoaderOutputGuard& operator=(const LoaderOutputGuard&)=delete;
};
}

TEST_SUITE("EditorCRI044_RealmLoader") {
    using namespace EditorCri;

    // QA-006 teaching: A failed diagnostic stream before parsing returns empty and reports the unexpected diagnostic failure.
    TEST_CASE("CRI044 RealmLoader: failed diagnostic stream before parsing returns empty and reports unexpected error") {
        TempRealm file;
        const auto path=file.write("Entities: [{name: Root, id: 11}]");
        std::vector<EntityArchetype> result;
        std::string diagnostic;
        int failures=0;
        {
            LoaderOutputGuard guard("[RealmLoader] Parsing ");
            result=load_archetypes_from_file(path);
            failures=guard.output.failures;
            diagnostic=guard.errors.str();
        }
        CHECK(failures==1);
        CHECK(result.empty());
        CHECK(diagnostic.find("[RealmLoader] Unexpected error:")!=std::string::npos);
        CHECK(std::cout.good());
        CHECK(std::cerr.good());

        // The fixture does not leave the loader or the output sink damaged.
        result=load_archetypes_from_file(path);
        REQUIRE(result.size()==1);
        CHECK(result[0].id==id(11));
        CHECK(result[0].name=="Root");
    }

    // QA-006 teaching: Failure writing completion diagnostics after parsing should retain already parsed valid records, not discard work.
    TEST_CASE("CRI044 RealmLoader: failed completion diagnostic retains already parsed records") {
        TempRealm file;
        const auto path=file.write("Entities: [{name: Root, id: 11, elements: {Transform: {id: 21, name: Local}}}, {name: Child, id: 12, parent: 11}]");
        std::vector<EntityArchetype> result;
        std::string diagnostic;
        int failures=0;
        {
            LoaderOutputGuard guard("[RealmLoader] Successfully loaded ");
            result=load_archetypes_from_file(path);
            failures=guard.output.failures;
            diagnostic=guard.errors.str();
        }
        CHECK(failures==1);
        CHECK(diagnostic.find("[RealmLoader] Unexpected error:")!=std::string::npos);
        REQUIRE(result.size()==2);
        CHECK(result[0].id==id(11));
        REQUIRE(result[0].elements.size()==1);
        CHECK(result[0].elements[0].id==id(21));
        CHECK(result[0].elements[0].data["name"].as<std::string>()=="Local");
        CHECK(result[1].id==id(12));
        CHECK(result[1].parent_id==id(11));
        CHECK(std::cout.good());
        CHECK(std::cerr.good());
    }
}


TEST_SUITE("CRI077e1") {
    using namespace EditorCri;
    // QA-006 teaching: Strict conversion parser preserves entire ordered entity/component structure, authored metadata and raw nested properties.
    TEST_CASE("Strict conversion reader preserves ordered authored structure and metadata") {
        TempRealm f;
        const std::string source=R"yaml(RealmFileVersion: 1.0
Settings: {name: Ghost fixture}
Entities:
  - {id: 4294967297, name: Child, parent: 11, visible: false, display_order: 3, elements: {Sprite2D: {id: 4294967301, name: Ghost, visible: false, allows_duplication: false, display_order: 4, texture_path: Assets/Images/ghosts.png, pivot: {x: 0.25, y: 0.75}, sorting_layer: -2, future: [a, b]}}}
  - {id: 11, name: Root, elements: {Transform: {id: 21, scale: {x: -2, y: 3, z: 1}}}}
  - {id: 12, name: Camera, parent: null, elements: {Camera: {id: 22, active: true, projection_mode: Orthographic}}}
)yaml";
        const auto path=f.write(source);
        auto result=read_authored_realm_for_conversion(path);
        REQUIRE(result.document.has_value());
        CHECK(result.error.empty());
        auto& d=*result.document;
        REQUIRE(d.file_version.has_value());CHECK(*d.file_version==1.0);
        CHECK(d.name=="Ghost fixture");
        REQUIRE(d.entities.size()==3);
        const auto& child=d.entities[0];
        CHECK(child.id==id(4294967297ULL));
        CHECK(child.parent_id==id(11));
        CHECK_FALSE(child.is_visible);
        CHECK(child.display_order==3);
        REQUIRE(child.elements.size()==1);
        const auto& sprite=child.elements[0];
        CHECK(sprite.id==id(4294967301ULL));
        CHECK(sprite.owner_id==child.id);
        CHECK(sprite.name=="Ghost");
        CHECK(sprite.type_name=="Sprite2D");
        CHECK_FALSE(sprite.is_visible);
        CHECK_FALSE(sprite.allows_duplication);
        CHECK(sprite.display_order==4);
        CHECK_FALSE(sprite.data["id"]);
        CHECK_FALSE(sprite.data["allows_duplication"]);
        CHECK_FALSE(sprite.data["display_order"]);
        CHECK_FALSE(sprite.data["visible"].as<bool>());
        CHECK(sprite.data["texture_path"].as<std::string>()=="Assets/Images/ghosts.png");
        CHECK(sprite.data["pivot"]["x"].as<float>()==.25f);
        CHECK(sprite.data["sorting_layer"].as<int>()==-2);
        CHECK(sprite.data["future"][1].as<std::string>()=="b");
        REQUIRE(d.entities[1].child_ids.size()==1);
        CHECK(d.entities[1].child_ids[0]==child.id);
        CHECK(d.entities[1].elements[0].name=="Transform");
        CHECK(d.entities[1].elements[0].data["scale"]["x"].as<int>()==-2);
        CHECK(d.entities[2].id==id(12));
        CHECK(d.main_camera_entity_id==id(12));
        // Independent parses, no mutation of the source.
        auto again=read_authored_realm_for_conversion(path);
        REQUIRE(again.document.has_value());
        d.entities[0].elements[0].data["future"][0]="changed";
        CHECK(again.document->entities[0].elements[0].data["future"][0].as<std::string>()=="a");
    }

    // QA-006 teaching: Valid empty authored document is distinguishable from missing/malformed file instead of returning indistinguishable empty vector.
    TEST_CASE("Strict conversion reader distinguishes empty data from missing or invalid documents") {
        TempRealm f;
        auto missing=read_authored_realm_for_conversion(f.path());
        CHECK_FALSE(missing.document.has_value());CHECK_FALSE(missing.error.empty());
        auto empty=read_authored_realm_for_conversion(f.write("Entities: []"));
        REQUIRE(empty.document.has_value());CHECK(empty.document->entities.empty());
        CHECK_FALSE(empty.document->file_version.has_value());
        CHECK_FALSE(empty.document->main_camera_entity_id.is_valid());
        for(const auto* source : {"Entities: [", "Other: []", "Entities: {}",
                "RealmFileVersion: 2.0\nEntities: []", "Settings: {name: [bad]}\nEntities: []",
                "Entities: []\n---\nEntities: []", "Entities: []\nEntities: []"}) {
            INFO(source);
            auto result=read_authored_realm_for_conversion(f.write(source));
            CHECK_FALSE(result.document.has_value());
            CHECK_FALSE(result.error.empty());
        }
    }

    // QA-006 teaching: Strict parser rejects a malformed record as a whole even when other sibling records would be salvageable by preview loader.
    TEST_CASE("Strict conversion reader rejects malformed records without salvaging siblings") {
        TempRealm f;
        for(const auto* source : {
                "Entities: [{id: 1, name: Valid}, bad]",
                "Entities: [{id: 1, name: Valid}, {id: 1, name: Duplicate}]",
                "Entities: [{id: 0, name: Invalid}]",
                "Entities: [{id: -1, name: Invalid}]",
                "Entities: [{id: 18446744073709551616, name: Overflow}]",
                "Entities: [{id: 1, name: Valid, visible: bad}]",
                "Entities: [{id: 1, name: Valid, typo: 5}]",
                "Entities: [{id: 1, name: Valid, elements: [bad]}]",
                "Entities: [{id: 1, name: Valid, elements: {Transform: {id: 2}, Sprite2D: {id: 2}}}]",
                "Entities: [{id: 1, name: Valid, elements: {Transform: {id: 2}, Transform: {id: 3}}}]",
                "Entities: [{id: 1, name: Valid, elements: {Transform: {id: 2, id: 3}}}]",
                "Entities: [{id: 1, name: Valid, elements: {Transform: {id: 2, allows_duplication: bad}}}]"}) {
            INFO(source);
            auto result=read_authored_realm_for_conversion(f.write(source));
            CHECK_FALSE(result.document.has_value());
            CHECK_FALSE(result.error.empty());
        }
        // Keep the established forgiving authoring contract independently.
        auto permissive=load(f,"Entities: [{id: 1, name: Valid}, bad]");
        REQUIRE(permissive.size()==1);CHECK(permissive[0].id==id(1));
    }

    // QA-006 teaching: Strict conversion rejects malformed, missing or cyclic parent references before publishing document.
    TEST_CASE("Strict conversion reader rejects malformed missing and cyclic parents") {
        TempRealm f;
        for(const auto* source : {
                "Entities: [{id: 11, name: Child, parent: bad}]",
                "Entities: [{id: 11, name: Child, parent: 12}]",
                "Entities: [{id: 11, name: Self, parent: 11}]",
                "Entities: [{id: 11, name: A, parent: 12}, {id: 12, name: B, parent: 11}]",
                "Entities: [{id: 11, name: A, parent: 12}, {id: 12, name: B, parent: 13}, {id: 13, name: C, parent: 12}]"}) {
            INFO(source);
            auto result=read_authored_realm_for_conversion(f.write(source));
            CHECK_FALSE(result.document.has_value());
            CHECK_FALSE(result.error.empty());
        }
    }

    // QA-006 teaching: Camera selection must be unambiguous, valid and correctly typed; malformed selection is not default-camera fallback.
    TEST_CASE("Strict conversion reader rejects ambiguous or malformed Camera selection") {
        TempRealm f;
        for(const auto* source : {
                "Entities: [{id: 1, name: A, elements: {Camera: {id: 21, active: true}}}, {id: 2, name: B, elements: {Camera: {id: 22, active: true}}}]",
                "Entities: [{id: 1, name: A, elements: {Camera: {id: 21, active: bad}}}]",
                "Entities: [{id: 1, name: A, elements: {Camera: {id: 21}}}, {id: 2, name: B, elements: {Camera: {id: 21}}}]"}) {
            INFO(source);
            auto result=read_authored_realm_for_conversion(f.write(source));
            CHECK_FALSE(result.document.has_value());
            CHECK_FALSE(result.error.empty());
        }
        auto inactive=read_authored_realm_for_conversion(f.write(
            "Entities: [{id: 1, name: A, elements: {Camera: {id: 21, active: false}}}]"));
        REQUIRE(inactive.document.has_value());
        CHECK_FALSE(inactive.document->main_camera_entity_id.is_valid());
    }
}


namespace {
    using namespace EditorCri;
    struct PlanarConversionInput {
        TempRealm file;
        std::filesystem::path root=std::filesystem::path(file.path()).parent_path();
        PlanarConversionInput() {
            std::filesystem::create_directories(root/"Assets"/"Images");
            std::ofstream out(root/"Assets"/"Images"/"ghost.png",std::ios::binary);
            out<<"placeholder: semantic preflight does not decode images";
            out.close();REQUIRE(out.good());
        }
        std::string source(const std::string& sprite, const std::string& camera=
            "active: true, projection_mode: Orthographic", const std::string& transform=
            "scale: {x: -2, y: 3, z: 1}", const std::string& extra="") {
            return "Entities: [{id: 11, name: Camera, elements: {Transform: {id: 21}, BoxCollider: {id: 22}, Camera: {id: 23, "+
                camera+"}}}, {id: 12, name: Ghost, elements: {Transform: {id: 24, "+transform+
                "}, BoxCollider: {id: 25}, Sprite2D: {id: 26, "+sprite+"}"+extra+"}}]";
        }
        AuthoredRealmReadResult read(const std::string& yaml) {
            return read_planar_realm_for_conversion(file.write(yaml),root.string());
        }
        void rejects(const std::string& yaml,const std::string& diagnostic) {
            INFO(yaml);
            auto structural=read_authored_realm_for_conversion(file.write(yaml));
            REQUIRE(structural.document.has_value());
            auto result=read(yaml);
            CHECK_FALSE(result.document.has_value());
            CHECK(result.error.find(diagnostic)!=std::string::npos);
        }
    };
}
TEST_SUITE("CRI077e2") {
    using namespace EditorCri;
    // QA-006 teaching: Planar semantic preflight accepts known built-in component fields structurally without trying to load actual asset files.
    TEST_CASE("Planar semantic preflight accepts built-in properties without loading assets") {
        PlanarConversionInput f;
        auto result=f.read(f.source("texture_path: Assets/Images/ghost.png, width: 8, height: 8, "
            "color: {r: 1, g: 0.5, b: 0, a: 0.25}, pivot: {x: 0, y: 1}, "
            "offset: {x: -2, y: 3}, flip_h: true, flip_v: false, use_entity_rotation: false, "
            "local_rotation: -45, sorting_layer: -3",
            "active: true, projection_mode: Orthographic, orthographic_size: 7.2, near_clip: 0.5, far_clip: 100",
            "parent_id: 0, position: {x: 1, y: 2, z: 2000}, scale: {x: -2, y: 3, z: 1}"));
        REQUIRE(result.document.has_value());
        CHECK(result.error.empty());
        CHECK(result.document->main_camera_entity_id==id(11));
        REQUIRE(result.document->entities.size()==2);
        const auto& ghost=result.document->entities[1];
        REQUIRE(ghost.elements.size()==3);
        CHECK(ghost.elements[0].data["scale"]["x"].as<int>()==-2);
        CHECK(ghost.elements[2].data["width"].as<int>()==8);
        CHECK(ghost.elements[2].data["texture_path"].as<std::string>()=="Assets/Images/ghost.png");
        CHECK(ghost.elements[2].data["sorting_layer"].as<int>()==-3);
        CHECK(ghost.elements[2].data["flip_h"].as<bool>());
    }
    // QA-006 teaching: Unknown component types or property keys cannot be silently converted into a different runtime schema.
    TEST_CASE("Planar semantic preflight rejects unknown components and properties") {
        PlanarConversionInput f;
        f.rejects(f.source("texture_path: Assets/Images/ghost.png, typo: 2"),"unsupported field 'typo'");
        f.rejects(f.source("texture_path: Assets/Images/ghost.png",
            "active: true, projection_mode: Orthographic","scale: {x: -2, y: 3, z: 1}",
            ", NativeScript: {id: 27}"),"unsupported built-in conversion component");
        f.rejects("Entities: [{id: 11, name: Camera, elements: {Camera: {id: 21, active: true, projection_mode: Orthographic}}}]",
            "explicit Transform and BoxCollider required");
    }
    // QA-006 teaching: Invalid vector tuples, nonfinite numeric values or malformed Sprite2D properties block planar conversion.
    TEST_CASE("Planar semantic preflight rejects invalid numeric tuples and sprite fields") {
        PlanarConversionInput f;
        const std::string prefix="texture_path: Assets/Images/ghost.png, ";
        for(const auto* suffix : {"pivot: {x: -1, y: 0}", "pivot: {x: 0, x: 1}",
            "color: {r: 1, g: 1, b: 1, a: 2}", "offset: {x: .nan, y: 0}",
            "local_rotation: .inf", "sorting_layer: 1.5", "flip_h: maybe", "width: 0"})
            f.rejects(f.source(prefix+suffix),"Sprite2D");
        for(const auto* transform : {"scale: {x: 0, y: 1, z: 1}", "rotation: {x: 0, y: .inf, z: 0}",
            "parent_id: 11", "position: {x: 1, y: 2}"})
            f.rejects(f.source("texture_path: Assets/Images/ghost.png",
                "active: true, projection_mode: Orthographic",transform),"Transform");
        f.rejects("Entities: [{id: 11, name: Camera, elements: {Transform: {id: 21}, BoxCollider: {id: 22, size: {x: 0, y: 1, z: 1}}, Camera: {id: 23, active: true, projection_mode: Orthographic}}}]","BoxCollider");
    }
    // QA-006 teaching: Selected Camera must meet explicit planar projection/ownership rules rather than silently flatten spatial settings.
    TEST_CASE("Planar semantic preflight rejects invalid selected Camera policy") {
        PlanarConversionInput f;
        const std::string sprite="texture_path: Assets/Images/ghost.png";
        f.rejects(f.source(sprite,"active: false, projection_mode: Orthographic"),"explicit active Camera required");
        for(const auto* camera : {"active: true, projection_mode: Perspective",
            "active: true, projection_mode: 1", "active: true, projection_mode: Orthographic, visible: false",
            "active: true, projection_mode: Orthographic, orthographic_size: 0",
            "active: true, projection_mode: Orthographic, near_clip: 10, far_clip: 1",
            "active: true, projection_mode: Orthographic, field_of_view: .nan"})
            f.rejects(f.source(sprite,camera),"Camera");
    }
    // QA-006 teaching: Texture references must remain within the approved project root and point to available source; no directory escape.
    TEST_CASE("Planar semantic preflight rejects missing or escaping texture references") {
        PlanarConversionInput f;
        for(const auto* value : {"''", "'C:/ghost.png'", "'/Assets/Images/ghost.png'",
            "'Assets/../ghost.png'", "'Assets/Images/ghost.png:stream'", "'Assets/Images'",
            "'Assets/Images/missing.png'", "'Other/ghost.png'", "'Assets/Images/./ghost.png'",
            "'Assets\\Images\\ghost.png'"})
            f.rejects(f.source(std::string("texture_path: ")+value),"Sprite2D");
        auto bad_root=read_planar_realm_for_conversion(
            f.file.write(f.source("texture_path: Assets/Images/ghost.png")),"relative");
        CHECK_FALSE(bad_root.document.has_value());
        CHECK(bad_root.error.find("project root")!=std::string::npos);
    }
}


namespace {
    using namespace EditorCri;
    ProjectRenderingSettings conversion_settings() {
        ProjectRenderingSettings settings;
        settings.intent=ProjectRenderingIntent::Planar2D;
        return settings;
    }
    AuthoredRealmBuildResult build_conversion(PlanarConversionInput& f,const std::string& yaml) {
        return build_planar_realm_for_conversion(f.file.write(yaml),f.root.string(),conversion_settings());
    }
}
TEST_SUITE("CRI077e3a") {
    using namespace EditorCri;
    // QA-006 teaching: Detached conversion constructs built-in live components with authored IDs/properties/owner links without loading GPU assets.
    TEST_CASE("Detached conversion constructs built-in properties identities and ownership without loading assets") {
        PlanarConversionInput f;
        const auto source=R"yaml(RealmFileVersion: 1.0
Settings: {name: Ghost}
Entities:
  - id: 4294967297
    name: Ghost sprite
    visible: false
    display_order: 9
    elements:
      Sprite2D: {id: 4294967317, name: Artwork, visible: false, allows_duplication: false, display_order: 4, texture_path: Assets/Images/ghost.png, width: 8, height: 9, color: {r: 1, g: 0.5, b: 0, a: 0.25}, offset: {x: -2, y: 3}, pivot: {x: 0, y: 1}, flip_h: true, flip_v: true, use_entity_rotation: true, local_rotation: -45, sorting_layer: -3}
      Transform: {id: 21, position: {x: 1, y: 2, z: 2000}, rotation: {x: 0, y: 0, z: 25}, scale: {x: -2, y: 3, z: 1}}
      BoxCollider: {id: 22, name: Bounds, visible: false, size: {x: 2, y: 3, z: 4}}
  - id: 11
    name: Camera owner
    elements:
      Transform: {id: 23, position: {x: 0, y: 0, z: 10}}
      BoxCollider: {id: 24}
      Camera: {id: 25, active: true, projection_mode: Orthographic, field_of_view: 60, orthographic_size: 7.2, near_clip: 0.5, far_clip: 100}
  - id: 12
    name: Other camera
    elements:
      Transform: {id: 26}
      BoxCollider: {id: 27}
      Camera: {id: 28, active: false}
)yaml";
        auto result=build_conversion(f,source);
        INFO(result.error);
        REQUIRE(result.realm);
        REQUIRE(result.document.has_value());
        CHECK(result.error.empty());
        CHECK(result.realm->get_name()=="Ghost");
        CHECK(result.realm->get_path()=="Undefined");
        const auto entities=result.realm->get_entities();
        REQUIRE(entities.size()==3);
        auto* ghost=entities[0];
        CHECK(ghost->get_id()==id(4294967297ULL));
        CHECK(ghost->get_name()=="Ghost sprite");
        CHECK_FALSE(ghost->is_visible());
        REQUIRE(ghost->get_all_elements().size()==3);
        auto* transform=ghost->get_transform();
        REQUIRE(transform);
        CHECK(transform->get_id()==id(21));
        CHECK(transform->get_owner()==ghost);
        CHECK(transform->get_position()==Vector3(1,2,2000));
        CHECK(transform->get_rotation()==Vector3(0,0,25));
        CHECK(transform->get_scale()==Vector3(-2,3,1));
        auto* box=ghost->get_element<BoxCollider>();
        REQUIRE(box);
        CHECK(box->get_id()==id(22));
        CHECK(box->get_name()=="Bounds");
        CHECK_FALSE(box->is_visible());
        CHECK(box->get_size()==Vector3(2,3,4));
        auto* sprite=ghost->get_element<Sprite2D>();
        REQUIRE(sprite);
        CHECK(sprite->get_id()==id(4294967317ULL));
        CHECK(sprite->get_owner()==ghost);
        CHECK(sprite->get_name()=="Artwork");
        CHECK_FALSE(sprite->is_visible());
        CHECK(sprite->texture_path=="Assets/Images/ghost.png");
        CHECK(sprite->get_texture()==nullptr);
        CHECK(sprite->get_texture_width()==0);
        CHECK(sprite->get_texture_height()==0);
        CHECK(sprite->color.r==1);CHECK(sprite->color.g==.5f);
        CHECK(sprite->color.b==0);CHECK(sprite->color.a==.25f);
        CHECK(sprite->offset==Vector2(-2,3));CHECK(sprite->pivot==Vector2(0,1));
        CHECK(sprite->flip_h);CHECK(sprite->flip_v);CHECK(sprite->use_entity_rotation);
        CHECK(sprite->local_rotation==-45);CHECK(sprite->sorting_layer==-3);
        CHECK(result.document->entities[0].display_order==9);
        const auto& metadata=result.document->entities[0].elements[0];
        CHECK(metadata.display_order==4);CHECK_FALSE(metadata.allows_duplication);
        CHECK(metadata.data["width"].as<int>()==8);CHECK(metadata.data["height"].as<int>()==9);
        CHECK(entities[1]->get_id()==id(11));CHECK(entities[2]->get_id()==id(12));
        auto* camera=entities[1]->get_element<Camera>();
        auto* other=entities[2]->get_element<Camera>();
        REQUIRE(camera);REQUIRE(other);
        CHECK(camera->get_id()==id(25));CHECK(camera->get_owner()==entities[1]);
        CHECK(result.realm->get_main_camera_entity_id()==id(11));
        CHECK(result.realm->get_active_camera()==camera);
        CHECK(camera->get_is_active());CHECK_FALSE(other->get_is_active());
        CHECK(camera->get_projection_mode()==ProjectionMode::Orthographic);
        CHECK(other->get_projection_mode()==ProjectionMode::Perspective);
        CHECK(camera->get_field_of_view()==60);
        CHECK(camera->get_orthographic_size()==doctest::Approx(7.2f));
        CHECK(camera->get_near_clip()==.5f);CHECK(camera->get_far_clip()==100);
        std::ifstream in(f.file.path(),std::ios::binary);
        const std::string unchanged((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
        CHECK(unchanged==source);
    }

    // QA-006 teaching: Forward parent references and signed local TRS must survive detached hierarchy reconstruction in two passes.
    TEST_CASE("Detached conversion preserves local signed TRS with forward parent references") {
        PlanarConversionInput f;
        auto result=build_conversion(f,R"yaml(Entities:
  - {id: 13, name: Grandchild, parent: 12, elements: {Transform: {id: 31, position: {x: 1, y: 0, z: 0}}, BoxCollider: {id: 32}}}
  - {id: 12, name: Child, parent: 11, elements: {Transform: {id: 33, position: {x: 2, y: 1, z: 4}, scale: {x: -1, y: 2, z: 1}}, BoxCollider: {id: 34}, Sprite2D: {id: 35, texture_path: Assets/Images/ghost.png}}}
  - {id: 11, name: Root, elements: {Transform: {id: 36, position: {x: 10, y: 20, z: 3}, rotation: {x: 0, y: 0, z: 90}, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 37}}}
  - {id: 14, name: Camera, elements: {Transform: {id: 38, position: {x: 0, y: 0, z: 10}}, BoxCollider: {id: 39}, Camera: {id: 40, active: true, projection_mode: Orthographic}}}
)yaml");
        INFO(result.error);REQUIRE(result.realm);
        auto entities=result.realm->get_entities();REQUIRE(entities.size()==4);
        auto* grand=entities[0];auto* child=entities[1];auto* root=entities[2];
        CHECK(grand->get_id()==id(13));CHECK(child->get_id()==id(12));CHECK(root->get_id()==id(11));
        CHECK(root->is_root());CHECK(child->get_parent()==root);CHECK(grand->get_parent()==child);
        REQUIRE(root->get_children().size()==1);CHECK(root->get_children()[0]==child);
        REQUIRE(child->get_children().size()==1);CHECK(child->get_children()[0]==grand);
        CHECK(child->get_transform()->get_parent()==root->get_transform());
        CHECK(grand->get_transform()->get_parent()==child->get_transform());
        CHECK(root->get_transform()->get_rotation()==Vector3(0,0,90));
        CHECK(root->get_transform()->get_scale()==Vector3(-2,3,1));
        CHECK(child->get_transform()->get_position()==Vector3(2,1,4));
        CHECK(child->get_transform()->get_scale()==Vector3(-1,2,1));
        CHECK(grand->get_transform()->get_position()==Vector3(1,0,0));
        const auto cw=child->get_transform()->get_model_matrix()[3];
        const auto gw=grand->get_transform()->get_model_matrix()[3];
        CHECK(cw.x==doctest::Approx(7));CHECK(cw.y==doctest::Approx(16));CHECK(cw.z==doctest::Approx(7));
        CHECK(gw.x==doctest::Approx(7));CHECK(gw.y==doctest::Approx(18));CHECK(gw.z==doctest::Approx(7));
        CHECK(result.realm->get_main_camera_entity_id()==id(14));
    }

    // QA-006 teaching: A selected nonplanar Camera is rejected after structurally valid input instead of coerced into planar output.
    TEST_CASE("Detached conversion rejects nonplanar selected Camera after successful input preflight") {
        PlanarConversionInput f;
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, parent: 12, elements: {Transform: {id: 21}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic}}}
  - {id: 12, name: Tilted root, elements: {Transform: {id: 24, rotation: {x: 20, y: 0, z: 0}}, BoxCollider: {id: 25}}}
)yaml";
        REQUIRE(f.read(source).document.has_value());
        auto result=build_conversion(f,source);
        CHECK_FALSE(result.realm);CHECK_FALSE(result.document.has_value());
        CHECK(result.error.find("invalid planar Camera view")!=std::string::npos);
        auto recovery=build_conversion(f,f.source("texture_path: Assets/Images/ghost.png"));
        INFO(recovery.error);REQUIRE(recovery.realm);CHECK(recovery.document.has_value());
    }

    // QA-006 teaching: Invalid rendering settings or source input must reject before publishing any partially initialized Realm.
    TEST_CASE("Detached conversion rejects invalid settings and input without publishing partial Realm") {
        PlanarConversionInput f;
        const auto source=f.source("texture_path: Assets/Images/ghost.png");
        auto settings=conversion_settings();
        for(auto intent : {ProjectRenderingIntent::Legacy,ProjectRenderingIntent::Spatial}) {
            settings.intent=intent;
            auto result=build_planar_realm_for_conversion(f.file.write(source),f.root.string(),settings);
            CHECK_FALSE(result.realm);CHECK_FALSE(result.document.has_value());
            CHECK(result.error.find("Planar2D")!=std::string::npos);
        }
        settings=conversion_settings();settings.logical_width=0;
        auto invalid=build_planar_realm_for_conversion(f.file.write(source),f.root.string(),settings);
        CHECK_FALSE(invalid.realm);CHECK_FALSE(invalid.document.has_value());
        auto rejected=build_conversion(f,f.source("texture_path: Assets/Images/missing.png"));
        CHECK_FALSE(rejected.realm);CHECK_FALSE(rejected.document.has_value());
        CHECK(rejected.error.find("Sprite2D")!=std::string::npos);
        auto broken=build_conversion(f,"Entities: [");
        CHECK_FALSE(broken.realm);CHECK_FALSE(broken.document.has_value());CHECK_FALSE(broken.error.empty());
    }

    // QA-006 teaching: Excess hierarchy depth and nonfinite composed world transforms must be rejected to prevent unsafe planar geometry.
    TEST_CASE("Detached conversion bounds depth and rejects nonfinite composed world geometry") {
        PlanarConversionInput f;
        const auto overflow=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic}}}
  - {id: 12, name: Root, elements: {Transform: {id: 24, scale: {x: 1e30, y: 1, z: 1}}, BoxCollider: {id: 25}}}
  - {id: 13, name: Child, parent: 12, elements: {Transform: {id: 26, scale: {x: 1e30, y: 1, z: 1}}, BoxCollider: {id: 27}}}
)yaml";
        REQUIRE(f.read(overflow).document.has_value());
        auto result=build_conversion(f,overflow);
        CHECK_FALSE(result.realm);CHECK_FALSE(result.document.has_value());
        CHECK(result.error.find("nonfinite world transform")!=std::string::npos);
        std::string deep="Entities:\n  - {id: 1, name: Camera, elements: {Transform: {id: 1001}, BoxCollider: {id: 2001}, Camera: {id: 3001, active: true, projection_mode: Orthographic}}}\n";
        for(int i=2;i<=258;++i)
            deep+="  - {id: "+std::to_string(i)+", name: Child, parent: "+std::to_string(i-1)+
                ", elements: {Transform: {id: "+std::to_string(1000+i)+"}, BoxCollider: {id: "+std::to_string(2000+i)+"}}}\n";
        REQUIRE(f.read(deep).document.has_value());
        auto excessive=build_conversion(f,deep);
        CHECK_FALSE(excessive.realm);CHECK_FALSE(excessive.document.has_value());
        CHECK(excessive.error.find("hierarchy depth")!=std::string::npos);
    }
}


namespace {
    struct ConversionTextureProbe : EditorCri::RenderProbe {
        std::vector<std::filesystem::path> paths;
        int destroyed=0;
        bool fail=false;
        struct Texture : EditorCri::FixtureTexture {
            int& destroyed;
            explicit Texture(int& count):destroyed(count){}
            ~Texture() override {++destroyed;}
        };
        Salix::ITexture* load_texture(const char* path) override {
            paths.emplace_back(path);
            return fail ? nullptr : new Texture(destroyed);
        }
    };
}
TEST_SUITE("CRI077e3b") {
    using namespace EditorCri;
    // QA-006 teaching: Asset verification is rooted at an explicit project directory, uses a fresh test cache and must not issue draw calls.
    TEST_CASE("Conversion asset verification uses explicit project root, fresh cache and no draw calls") {
        PlanarConversionInput f;
        ConversionTextureProbe renderer;
        renderer.ppu=23;
        const auto cwd=std::filesystem::current_path();
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic}}}
  - {id: 12, name: Ghost, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/ghost.png, width: 80, height: 40, pivot: {x: 0, y: 1}, flip_h: true}}}
  - {id: 13, name: Hidden, visible: false, elements: {Transform: {id: 27}, BoxCollider: {id: 28}, Sprite2D: {id: 29, texture_path: Assets/Images/ghost.png, visible: false}}}
)yaml";
        const auto path=f.file.write(source);
        auto settings=conversion_settings();
        settings.pixels_per_unit=10;
        const auto check=[&](int loads) {
            const auto error=validate_planar_realm_assets_for_conversion(path,f.root.string(),settings,renderer);
            INFO(error);CHECK(error.empty());
            REQUIRE(renderer.paths.size()==loads);
            CHECK(renderer.paths.back()==std::filesystem::canonical(f.root/"Assets"/"Images"/"ghost.png"));
            CHECK(renderer.destroyed==loads);
            CHECK(renderer.planar_sprite_calls==0);
            CHECK(renderer.sprites.empty());
            CHECK(renderer.begins==0);CHECK(renderer.ends==0);CHECK(renderer.clears==0);
            CHECK(renderer.ppu==23);CHECK(renderer.camera==nullptr);
            CHECK(std::filesystem::current_path()==cwd);
            CHECK(read_text(path)==source);
        };
        check(1);check(2);
    }

    // QA-006 teaching: Failed texture load or a decoded image size conflicting with authored hint must block conversion.
    TEST_CASE("Conversion asset verification rejects load failures and conflicting decoded dimension hints") {
        PlanarConversionInput f;
        ConversionTextureProbe renderer;
        const auto check=[&](const std::string& fields,const std::string& diagnostic) {
            const auto path=f.file.write(f.source("texture_path: Assets/Images/ghost.png"+fields));
            const auto error=validate_planar_realm_assets_for_conversion(path,f.root.string(),conversion_settings(),renderer);
            INFO(error);CHECK(error.find("Entity 12.Sprite2D 26")!=std::string::npos);
            CHECK(error.find(diagnostic)!=std::string::npos);
        };
        renderer.fail=true;
        check("","texture load failed");
        CHECK(renderer.destroyed==0);
        renderer.fail=false;
        check(", width: 81","width hint mismatch");
        CHECK(renderer.destroyed==1);
        check(", height: 41, visible: false","height hint mismatch");
        CHECK(renderer.destroyed==2);
        const auto path=f.file.write(f.source("texture_path: Assets/Images/ghost.png, width: 80, height: 40"));
        CHECK(validate_planar_realm_assets_for_conversion(path,f.root.string(),conversion_settings(),renderer).empty());
        CHECK(renderer.destroyed==3);
        CHECK(renderer.paths.size()==4);
    }

    // QA-006 teaching: Invalid inherited sprite geometry is rejected even if the sprite is currently hidden; no invalid runtime output.
    TEST_CASE("Conversion asset verification rejects incompatible inherited sprite geometry even when hidden") {
        PlanarConversionInput f;
        ConversionTextureProbe renderer;
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic}}}
  - {id: 12, name: Tilted parent, elements: {Transform: {id: 24, rotation: {x: 20, y: 0, z: 0}}, BoxCollider: {id: 25}}}
  - {id: 13, name: Hidden, parent: 12, visible: false, elements: {Transform: {id: 26}, BoxCollider: {id: 27}, Sprite2D: {id: 28, visible: false, texture_path: Assets/Images/ghost.png, use_entity_rotation: true}}}
)yaml";
        REQUIRE(build_conversion(f,source).realm);
        const auto path=f.file.write(source);
        auto error=validate_planar_realm_assets_for_conversion(path,f.root.string(),conversion_settings(),renderer);
        INFO(error);CHECK(error.find("Entity 13.Sprite2D 28: invalid planar sprite geometry")!=std::string::npos);
        CHECK(renderer.destroyed==1);
        std::string aligned=source;
        aligned.replace(aligned.find("use_entity_rotation: true"),std::string("use_entity_rotation: true").size(),"use_entity_rotation: false");
        error=validate_planar_realm_assets_for_conversion(f.file.write(aligned),f.root.string(),conversion_settings(),renderer);
        INFO(error);CHECK(error.empty());
        CHECK(renderer.destroyed==2);
        auto settings=conversion_settings();
        settings.pixels_per_unit=1e-38f;
        error=validate_planar_realm_assets_for_conversion(f.file.write(aligned),f.root.string(),settings,renderer);
        CHECK(error.find("invalid planar sprite geometry")!=std::string::npos);
        CHECK(renderer.destroyed==3);
        CHECK(renderer.planar_sprite_calls==0);
    }

    // QA-006 teaching: Malformed authored source is rejected before requesting renderer texture acquisition.
    TEST_CASE("Conversion asset verification rejects invalid source before touching renderer") {
        PlanarConversionInput f;
        ConversionTextureProbe renderer;
        const auto path=f.file.write(f.source("texture_path: Assets/Images/missing.png"));
        CHECK_FALSE(validate_planar_realm_assets_for_conversion(path,f.root.string(),conversion_settings(),renderer).empty());
        CHECK(renderer.paths.empty());CHECK(renderer.destroyed==0);
        CHECK(renderer.planar_sprite_calls==0);
    }
}



TEST_SUITE("CRI077e5a") {
    using namespace EditorCri;
    // QA-006 teaching: Staging creates a nonempty runtime archive in an owned temp directory, and cleanup removes only fixture-owned staging paths.
    TEST_CASE("Staging writes a nonempty runtime archive then removes only its own temporary directory") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        ConversionTextureProbe renderer;
        const auto parent=f.root/"stage parent with spaces";
        REQUIRE(fs::create_directory(parent));
        const auto existing=parent/"existing.realm";
        const auto unrelated=parent/"salix-realm-stage-existing";
        REQUIRE(fs::create_directory(unrelated));
        {std::ofstream out(existing,std::ios::binary);out<<"prior runtime";}
        {std::ofstream out(unrelated/"keep.txt",std::ios::binary);out<<"unrelated";}
        const auto descriptor=f.root/"project.salixproj";
        {std::ofstream out(descriptor,std::ios::binary);out<<"descriptor sentinel";}
        const auto source=R"yaml(Entities:
  - {id: 11, name: Camera, elements: {Transform: {id: 21}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic}}}
  - {id: 12, name: Root, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/ghost.png, width: 80, height: 40}}}
  - {id: 13, name: Child, parent: 12, visible: false, elements: {Transform: {id: 27}, BoxCollider: {id: 28}, Sprite2D: {id: 29, visible: false, texture_path: Assets/Images/ghost.png}}}
)yaml";
        const auto path=f.file.write(source);
        const auto cwd=fs::current_path();
        renderer.ppu=23;
        for(int run=1;run<=2;++run) {
            const auto staged=validate_planar_realm_staging_for_conversion(
                path,f.root.string(),conversion_settings(),renderer,parent.string());
            INFO(staged.error);CHECK(staged.error.empty());CHECK(staged.bytes_written>0);
            CHECK(renderer.paths.size()==run);CHECK(renderer.destroyed==run);
            CHECK(renderer.planar_sprite_calls==0);CHECK(renderer.begins==0);
            CHECK(renderer.ends==0);CHECK(renderer.clears==0);CHECK(renderer.ppu==23);
            CHECK(fs::current_path()==cwd);CHECK(read_text(path)==source);
            CHECK(read_text(existing.string())=="prior runtime");
            CHECK(read_text(descriptor.string())=="descriptor sentinel");
            CHECK(read_text((unrelated/"keep.txt").string())=="unrelated");
            CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==2);
        }
    }

    // QA-006 teaching: Staging rejects missing/nonabsolute/file parents before loading assets or writing any output archive.
    TEST_CASE("Staging rejects missing, relative and file parents without loading textures or writing output") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        ConversionTextureProbe renderer;
        const auto source=f.source("texture_path: Assets/Images/ghost.png");
        const auto path=f.file.write(source);
        const auto missing=f.root/"missing parent";
        for(const auto& parent : {std::string{},std::string("relative"),missing.string(),path}) {
            const auto staged=validate_planar_realm_staging_for_conversion(
                path,f.root.string(),conversion_settings(),renderer,parent);
            INFO(staged.error);CHECK_FALSE(staged.error.empty());CHECK(staged.bytes_written==0);
        }
        CHECK(renderer.paths.empty());CHECK(renderer.destroyed==0);
        CHECK_FALSE(fs::exists(missing));CHECK(read_text(path)==source);
    }

    // QA-006 teaching: Bad authored structure or required asset load failure leaves no staged archive.
    TEST_CASE("Staging rejects bad authored input and asset failures before creating an archive") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        ConversionTextureProbe renderer;
        const auto parent=f.root/"stage";
        REQUIRE(fs::create_directory(parent));
        const auto check=[&](const std::string& source,const std::string& diagnostic) {
            const auto path=f.file.write(source);
            const auto staged=validate_planar_realm_staging_for_conversion(
                path,f.root.string(),conversion_settings(),renderer,parent.string());
            INFO(staged.error);CHECK(staged.error.find(diagnostic)!=std::string::npos);
            CHECK(staged.bytes_written==0);CHECK(fs::is_empty(parent));CHECK(read_text(path)==source);
        };
        check(f.source("texture_path: Assets/Images/missing.png"),"Sprite2D");
        CHECK(renderer.paths.empty());
        renderer.fail=true;
        check(f.source("texture_path: Assets/Images/ghost.png"),"texture load failed");
        CHECK(renderer.destroyed==0);
        renderer.fail=false;
        check(f.source("texture_path: Assets/Images/ghost.png, width: 81"),"width hint mismatch");
        CHECK(renderer.destroyed==1);
        const auto source=f.source("texture_path: Assets/Images/ghost.png");
        const auto path=f.file.write(source);
        const auto recovery=validate_planar_realm_staging_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,parent.string());
        INFO(recovery.error);CHECK(recovery.error.empty());CHECK(recovery.bytes_written>0);
        CHECK(fs::is_empty(parent));CHECK(renderer.destroyed==2);
        CHECK(renderer.planar_sprite_calls==0);CHECK(read_text(path)==source);
    }
}


namespace {
    struct RoundtripTextureProbe : EditorCri::RenderProbe {
        std::vector<std::filesystem::path> paths;
        int destroyed=0;
        int fail_on=0, resize_on=0;
        struct Texture : EditorCri::FixtureTexture {
            int& destroyed;
            int width;
            Texture(int& count,int w):destroyed(count),width(w){}
            ~Texture() override {++destroyed;}
            int get_width() const override {return width;}
        };
        Salix::ITexture* load_texture(const char* path) override {
            paths.emplace_back(path);
            const int call=static_cast<int>(paths.size());
            if(call==fail_on)return nullptr;
            return new Texture(destroyed,call==resize_on?81:80);
        }
    };
}
TEST_SUITE("CRI077e5b") {
    using namespace EditorCri;
    // QA-006 teaching: Private roundtrip reload preserves hierarchy, built-in values, component/entity visibility, camera and logical sprite dimensions.
    TEST_CASE("Private roundtrip preserves hierarchy, built-in values, visibility, camera and logical sprite geometry") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        RoundtripTextureProbe renderer;
        const auto parent=f.root/"staging parent";
        REQUIRE(fs::create_directory(parent));
        const auto existing=parent/"existing.runtime";
        {std::ofstream out(existing,std::ios::binary);out<<"prior artifact";}
        const auto source=R"yaml(Settings: {name: Ghost Roundtrip}
Entities:
  - {id: 4294967313, name: First child, parent: 12, visible: false, elements: {Transform: {id: 31, position: {x: 3, y: 4, z: 5}, rotation: {x: 0, y: 0, z: 17}, scale: {x: 2, y: -3, z: 1}}, BoxCollider: {id: 32, visible: false, size: {x: 2, y: 4, z: 6}}, Sprite2D: {id: 4294967400, texture_path: Assets/Images/ghost.png, visible: false, color: {r: 0.2, g: 0.4, b: 0.6, a: 0.5}, pivot: {x: 0, y: 1}, offset: {x: 1, y: -2}, local_rotation: -25, flip_h: true, sorting_layer: -2, use_entity_rotation: true}}}
  - {id: 11, name: Camera, elements: {Transform: {id: 21, position: {x: 2, y: 1, z: 10}}, BoxCollider: {id: 22}, Camera: {id: 23, active: true, projection_mode: Orthographic, orthographic_size: 7.2, near_clip: 0.2, far_clip: 120, field_of_view: 60}}}
  - {id: 12, name: Root, elements: {Transform: {id: 24, rotation: {x: 0, y: 0, z: 40}, scale: {x: -2, y: 3, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/ghost.png, width: 80, height: 40, sorting_layer: -2, flip_v: true}}}
  - {id: 13, name: Second child, parent: 12, elements: {Transform: {id: 27, visible: false}, BoxCollider: {id: 28}, Camera: {id: 29, projection_mode: Perspective, active: false, visible: false}}}
)yaml";
        const auto path=f.file.write(source);
        const auto cwd=fs::current_path(), global=Salix::g_project_root_path;
        renderer.ppu=23;
        for(int run=1;run<=2;++run) {
            const auto result=validate_planar_realm_roundtrip_for_conversion(
                path,f.root.string(),conversion_settings(),renderer,parent.string());
            INFO(result.error);REQUIRE(result.error.empty());CHECK(result.bytes_written>0);
            REQUIRE(renderer.paths.size()==2*run);
            CHECK(renderer.paths[2*run-2]==fs::canonical(f.root/"Assets/Images/ghost.png"));
            CHECK(renderer.paths[2*run-1]==renderer.paths[2*run-2]);
            CHECK(renderer.destroyed==2*run);
            CHECK(renderer.planar_sprite_calls==0);CHECK(renderer.begins==0);
            CHECK(renderer.ends==0);CHECK(renderer.clears==0);CHECK(renderer.ppu==23);
            CHECK(fs::current_path()==cwd);CHECK(Salix::g_project_root_path==global);
            CHECK(read_text(path)==source);CHECK(read_text(existing.string())=="prior artifact");
            CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==1);
        }
    }

    // QA-006 teaching: Reload-only asset failure or changed decoded texture dimensions must reject output, then permit recovery with valid data.
    TEST_CASE("Private roundtrip rejects reload-only texture failure or changed decoded dimensions and recovers") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        const auto parent=f.root/"stage";
        REQUIRE(fs::create_directory(parent));
        // No authored dimension hint: mismatch is against the verified candidate.
        const auto source=f.source("texture_path: Assets/Images/ghost.png");
        const auto path=f.file.write(source);
        RoundtripTextureProbe renderer;
        renderer.fail_on=2;
        auto result=validate_planar_realm_roundtrip_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,parent.string());
        INFO(result.error);CHECK(result.error.find("texture load")!=std::string::npos);
        CHECK(result.bytes_written==0);CHECK(fs::is_empty(parent));
        CHECK(renderer.paths.size()==2);CHECK(renderer.destroyed==1);
        renderer.resize_on=4;
        result=validate_planar_realm_roundtrip_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,parent.string());
        INFO(result.error);CHECK(result.error.find("decoded dimensions")!=std::string::npos);
        CHECK(result.bytes_written==0);CHECK(fs::is_empty(parent));
        CHECK(renderer.paths.size()==4);CHECK(renderer.destroyed==3);
        result=validate_planar_realm_roundtrip_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,parent.string());
        INFO(result.error);CHECK(result.error.empty());CHECK(result.bytes_written>0);
        CHECK(fs::is_empty(parent));CHECK(renderer.paths.size()==6);CHECK(renderer.destroyed==5);
        CHECK(renderer.planar_sprite_calls==0);CHECK(read_text(path)==source);
    }
}


namespace {
    struct PublicationTextureProbe : RoundtripTextureProbe {
        std::filesystem::path destination;
        bool compete=false, leave_stage_file=false;
        std::string verified_bytes;
        Salix::ITexture* load_texture(const char* path) override {
            // Second decode occurs during actual runtime reload, after save
            // and before publication. Observe the staged bytes and exercise
            // a competing destination or unrelated staging-directory debris.
            CHECK_FALSE(std::filesystem::exists(destination));
            if(paths.size()==1) {
                for(const auto& entry:std::filesystem::directory_iterator(destination.parent_path())) {
                    if(!entry.is_directory() ||
                        entry.path().filename().string().find("salix-realm-stage-")!=0)continue;
                    const auto archive=entry.path()/"candidate.json";
                    if(!std::filesystem::is_regular_file(archive))continue;
                    verified_bytes=EditorCri::read_text(archive.string());
                    if(leave_stage_file) {
                        std::ofstream out(entry.path()/"unrelated.txt",std::ios::binary);
                        out<<"do not delete";
                    }
                }
                if(compete) {
                    std::ofstream out(destination,std::ios::binary);
                    out<<"competing artifact";
                }
            }
            return RoundtripTextureProbe::load_texture(path);
        }
    };
}
TEST_SUITE("CRI077e5c") {
    using namespace EditorCri;
    // QA-006 teaching: Create-only runtime publication moves exact verified staged bytes, and subsequent reload from destination works independently.
    TEST_CASE("Create-only publication moves exact verified bytes and supports independent runtime reload") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        const auto parent=f.root/"Assets"/"Realms"/"Runtime output";
        REQUIRE(fs::create_directories(parent));
        const auto destination=parent/"Ghost runtime.json";
        const auto descriptor=f.root/"project.salixproj";
        {std::ofstream out(descriptor,std::ios::binary);out<<"descriptor sentinel";}
        const auto source=f.source("texture_path: Assets/Images/ghost.png, flip_h: true, sorting_layer: -3");
        const auto path=f.file.write(source);
        const auto cwd=fs::current_path(), global=Salix::g_project_root_path;
        PublicationTextureProbe renderer;renderer.destination=destination;renderer.ppu=23;
        const auto result=publish_planar_realm_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,destination.string());
        INFO(result.error);REQUIRE(result.published);CHECK(result.error.empty());
        CHECK(result.cleanup_warning.empty());CHECK(result.bytes_written>0);
        REQUIRE(fs::is_regular_file(destination));
        CHECK(fs::file_size(destination)==result.bytes_written);
        REQUIRE_FALSE(renderer.verified_bytes.empty());
        CHECK(read_text(destination.string())==renderer.verified_bytes);
        CHECK(renderer.paths.size()==2);CHECK(renderer.destroyed==2);
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==1);
        CHECK(read_text(path)==source);CHECK(read_text(descriptor.string())=="descriptor sentinel");
        CHECK(fs::current_path()==cwd);CHECK(Salix::g_project_root_path==global);
        CHECK(renderer.ppu==23);CHECK(renderer.planar_sprite_calls==0);
        const auto again=publish_planar_realm_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,destination.string());
        CHECK_FALSE(again.published);CHECK(again.bytes_written==0);CHECK_FALSE(again.error.empty());
        CHECK(renderer.paths.size()==2);CHECK(read_text(destination.string())==renderer.verified_bytes);
        // Relocation of a verified archive does not embed a staging path.
        RoundtripTextureProbe independent;
        {
            AssetManager assets(f.root);assets.initialize(&independent);
            InitContext context{};context.renderer=&independent;context.asset_manager=&assets;
            auto realm=Realm::load_from_file(destination.string(),context);
            REQUIRE(realm);CHECK(realm->get_main_camera_entity_id()==id(11));
            auto* entity=realm->get_entity_by_id(id(12));REQUIRE(entity);
            auto* sprite=entity->get_element<Sprite2D>();REQUIRE(sprite);
            CHECK(sprite->get_texture_path()=="Assets/Images/ghost.png");
            CHECK(sprite->get_flip_h());CHECK(sprite->get_sorting_layer()==-3);
            CHECK(sprite->get_texture_width()==80);CHECK(sprite->get_texture()!=nullptr);
        }
        CHECK(independent.destroyed==1);
    }

    // QA-006 teaching: Occupied, invalid or outside-project destination is rejected before texture acquisition; no unintended overwrite.
    TEST_CASE("Publication rejects occupied, invalid and out-of-tree destinations before texture acquisition") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        const auto parent=f.root/"Assets"/"Realms";
        REQUIRE(fs::create_directories(parent/"directory"));
        const auto existing=parent/"Existing.json";
        const auto descriptor=f.root/"project.salixproj";
        {std::ofstream out(existing,std::ios::binary);out<<"prior";}
        {std::ofstream out(descriptor,std::ios::binary);out<<"descriptor";}
        const auto source=f.source("texture_path: Assets/Images/ghost.png");
        const auto path=f.file.write(source);
        RoundtripTextureProbe renderer;
        for(const auto& destination : {std::string("relative.json"),path,descriptor.string(),
                existing.string(),(parent/"directory").string(),
                (parent/"missing"/"New.json").string(),(f.root/"outside.json").string(),
                (parent/"../Images/New.json").string(),(parent/"NUL.json").string(),
                (parent/"COM1.json").string(),(parent/"bad.json:stream").string(),
                (parent/"bad.json.").string(),(parent/"bad.json ").string()}) {
            const auto result=publish_planar_realm_for_conversion(
                path,f.root.string(),conversion_settings(),renderer,destination);
            INFO(destination);INFO(result.error);
            CHECK_FALSE(result.published);CHECK(result.bytes_written==0);CHECK_FALSE(result.error.empty());
        }
        CHECK(renderer.paths.empty());CHECK(renderer.destroyed==0);
        CHECK(read_text(path)==source);CHECK(read_text(existing.string())=="prior");
        CHECK(read_text(descriptor.string())=="descriptor");CHECK_FALSE(fs::exists(f.root/"outside.json"));
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==2);
    }

    // QA-006 teaching: Reload-only failure or semantic mismatch blocks final publication and leaves a clean retry path.
    TEST_CASE("Publication fails closed on reload-only failure and semantic mismatch, then recovers") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        const auto parent=f.root/"Assets"/"Realms";
        REQUIRE(fs::create_directories(parent));
        const auto destination=parent/"New.json";
        const auto source=f.source("texture_path: Assets/Images/ghost.png");
        const auto path=f.file.write(source);
        RoundtripTextureProbe renderer;
        renderer.fail_on=2;renderer.resize_on=4;
        for(const auto* diagnostic:{"texture load","decoded dimensions"}) {
            const auto result=publish_planar_realm_for_conversion(
                path,f.root.string(),conversion_settings(),renderer,destination.string());
            INFO(result.error);CHECK_FALSE(result.published);CHECK(result.bytes_written==0);
            CHECK(result.error.find(diagnostic)!=std::string::npos);
            CHECK_FALSE(fs::exists(destination));CHECK(fs::is_empty(parent));CHECK(read_text(path)==source);
        }
        const auto result=publish_planar_realm_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,destination.string());
        INFO(result.error);REQUIRE(result.published);CHECK(result.error.empty());
        CHECK(result.cleanup_warning.empty());CHECK(renderer.paths.size()==6);
        CHECK(renderer.destroyed==5);CHECK(fs::is_regular_file(destination));
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==1);
    }

    // QA-006 teaching: Concurrent competitor creating the destination during staged reload prevents clobbering its bytes.
    TEST_CASE("Competing destination created during reload is never overwritten") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        const auto parent=f.root/"Assets"/"Realms";
        REQUIRE(fs::create_directories(parent));
        const auto destination=parent/"Race.json";
        const auto source=f.source("texture_path: Assets/Images/ghost.png");
        const auto path=f.file.write(source);
        PublicationTextureProbe renderer;renderer.destination=destination;renderer.compete=true;
        const auto result=publish_planar_realm_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,destination.string());
        INFO(result.error);CHECK_FALSE(result.published);CHECK(result.bytes_written==0);
        CHECK(result.error.find("publication failed")!=std::string::npos);
        REQUIRE_FALSE(renderer.verified_bytes.empty());
        CHECK(read_text(destination.string())=="competing artifact");
        CHECK(renderer.paths.size()==2);CHECK(renderer.destroyed==2);
        CHECK(read_text(path)==source);
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==1);
    }

    // QA-006 teaching: After publication, nonempty cleanup directory may produce warning but must not delete unrelated files.
    TEST_CASE("Post-publication nonempty stage cleanup reports warning without deleting unrelated file") {
        namespace fs=std::filesystem;
        PlanarConversionInput f;
        const auto parent=f.root/"Assets"/"Realms";
        REQUIRE(fs::create_directories(parent));
        const auto destination=parent/"New.json";
        const auto path=f.file.write(f.source("texture_path: Assets/Images/ghost.png"));
        PublicationTextureProbe renderer;renderer.destination=destination;renderer.leave_stage_file=true;
        const auto result=publish_planar_realm_for_conversion(
            path,f.root.string(),conversion_settings(),renderer,destination.string());
        INFO(result.error);REQUIRE(result.published);CHECK(result.error.empty());
        CHECK_FALSE(result.cleanup_warning.empty());CHECK(result.bytes_written>0);
        CHECK(read_text(destination.string())==renderer.verified_bytes);
        int directories=0;
        for(const auto& entry:fs::directory_iterator(parent)) {
            if(!entry.is_directory())continue;
            ++directories;
            CHECK(read_text((entry.path()/"unrelated.txt").string())=="do not delete");
            CHECK_FALSE(fs::exists(entry.path()/"candidate.json"));
        }
        CHECK(directories==1);CHECK(renderer.destroyed==2);
    }
}


TEST_SUITE("CRI077g1_Preview") {
    using namespace EditorCri;
    // QA-006 teaching: Saved Ghost preview should reconstruct local hierarchy and separate visibility in strict conversion without changing authored source.
    TEST_CASE("Saved Ghost preview retains local hierarchy and independent visibility like strict conversion") {
        PlanarConversionInput f;
        const std::string source=R"yaml(Settings: {name: Ghost preview}
Entities:
  - {id: 12, name: Ghost, parent: 11, elements: {Transform: {id: 24, scale: {x: -3, y: 3, z: 1}}, BoxCollider: {id: 25}}}
  - {id: 11, name: Anchor, elements: {Transform: {id: 21, position: {x: 6.4, y: 3.6, z: 0}, rotation: {x: 0, y: 0, z: 15}}, BoxCollider: {id: 22}}}
  - {id: 13, name: Camera, elements: {Transform: {id: 31, position: {x: 6.4, y: 3.6, z: 10}}, BoxCollider: {id: 32}, Camera: {id: 33, active: true, projection_mode: Orthographic, orthographic_size: 7.2}}}
  - {id: 14, name: Hidden owner, visible: false, elements: {Transform: {id: 41}, BoxCollider: {id: 42}}}
  - {id: 15, name: Visible owner, elements: {Transform: {id: 51}, BoxCollider: {id: 52, visible: false}}}
)yaml";
        auto strict=build_conversion(f,source);
        INFO(strict.error);REQUIRE(strict.realm);
        auto authored=load_archetypes_from_file(f.file.path());
        REQUIRE(authored.size()==5);
        CHECK_FALSE(authored[3].is_visible);
        CHECK(authored[4].is_visible);
        CHECK_FALSE(authored[4].elements[1].is_visible);
        register_types();EnumRegistry::register_all_enums();
        Realm preview;InitContext context{};
        ArchetypeInstantiator::instantiate_realm(authored,&preview,context);
        auto* ghost=preview.get_entity_by_id(id(12));REQUIRE(ghost);
        CHECK(ghost->get_parent()==preview.get_entity_by_id(id(11)));
        CHECK(ghost->get_transform()->get_scale()==Vector3(-3,3,1));
        CHECK(ghost->get_transform()->get_position()==Vector3(0,0,0));
        for(const auto& record:authored) {
            auto* actual=preview.get_entity_by_id(record.id);
            auto* expected=strict.realm->get_entity_by_id(record.id);
            REQUIRE(actual);REQUIRE(expected);
            CHECK(actual->is_visible()==expected->is_visible());
            for(const auto& element:record.elements) {
                auto* av=actual->get_element_by_id(element.id);
                auto* ev=expected->get_element_by_id(element.id);
                REQUIRE(av);REQUIRE(ev);
                CHECK(av->is_visible()==ev->is_visible());
            }
            const auto am=actual->get_transform()->get_model_matrix();
            const auto em=expected->get_transform()->get_model_matrix();
            for(int col=0;col<4;++col) for(int row=0;row<4;++row)
                CHECK(am[col][row]==doctest::Approx(em[col][row]));
        }
        CHECK(read_text(f.file.path())==source);
    }
}


TEST_SUITE("CRI077j_Starter") {
    using namespace EditorCri;
    // QA-006 teaching: Generated authored starter should pass strict conversion and publication even with no optional textures.
    TEST_CASE("Generated authored starter passes strict conversion and verified publication without assets") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path()/"Starter";
        REQUIRE(fs::create_directory(root));
        const auto descriptor=root/"Starter.salixproj";
        std::string error;
        REQUIRE(create_authored_project(descriptor,error));
        ProjectConfig config;fs::path source;
        REQUIRE(read_editor_project_selection(descriptor,config,source,error));
        const auto descriptor_bytes=read_text(descriptor.string()),source_bytes=read_text(source.string());
        auto authored=load_archetypes_from_file(source.string());
        REQUIRE(authored.size()==1);CHECK(authored[0].id==id(11));
        auto candidate=build_planar_realm_for_conversion(source.string(),root.string(),config.rendering_settings);
        INFO(candidate.error);REQUIRE(candidate.realm);
        CHECK(candidate.realm->get_main_camera_entity_id()==id(11));
        auto* camera=candidate.realm->get_entity_by_id(id(11));REQUIRE(camera);
        CHECK(camera->get_transform()->get_position()==Vector3(6.4f,3.6f,10.f));
        ConversionTextureProbe renderer;renderer.ppu=23;
        const auto artifact=root/"Assets/Realms/Main runtime.json";
        const auto result=publish_planar_realm_for_conversion(source.string(),root.string(),
            config.rendering_settings,renderer,artifact.string());
        INFO(result.error);REQUIRE(result.published);CHECK(result.error.empty());
        CHECK(result.cleanup_warning.empty());CHECK(result.bytes_written>0);
        CHECK(fs::file_size(artifact)==result.bytes_written);
        CHECK(renderer.paths.empty());CHECK(renderer.ppu==23);
        CHECK(read_text(descriptor.string())==descriptor_bytes);
        CHECK(read_text(source.string())==source_bytes);
    }
}


TEST_SUITE("CRI077h1_Draft") {
    using namespace EditorCri;
    // QA-006 teaching: Draft Save captures current authored edits and can reopen them without resetting an unrelated dirty snapshot or original input source.
    TEST_CASE("Draft saves current authored edits and reopens without resetting dirty snapshot or source") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path();
        const auto parent=root/"Assets/Realms";
        fs::create_directories(parent);
        const std::string source=R"yaml(RealmFileVersion: 1.0
Settings: {name: Original}
Entities:
  - {id: 12, name: Child, parent: 11, display_order: 7, elements: {Transform: {id: 24, scale: {x: -2, y: 3, z: 1}}, Custom: {id: 25, allows_duplication: false, display_order: 8, values: [1, {nested: yes}, null]}}}
  - {id: 11, name: Parent, elements: {Transform: {id: 21}}}
)yaml";
        temp.write(source);
        const auto descriptor=root/"Project.salixproj";
        {std::ofstream out(descriptor,std::ios::binary);out<<"descriptor sentinel";}
        register_types();
        EditorRealmManager manager;
        manager.load_realm_from_file(temp.path());
        const auto* snapshot=manager.get_snapshot();REQUIRE(snapshot);
        REQUIRE(manager.get_realm_size()==2);
        auto* child=manager.get_archetype(id(12));REQUIRE(child);
        child->name="Edited child";child->is_visible=false;
        auto* custom=child->get_element_by_id(id(25));REQUIRE(custom);
        custom->name="Edited custom";custom->is_visible=false;
        custom->data["values"][0]=42;
        const auto raw=YAML::Dump(custom->data);
        REQUIRE(manager.is_dirty());
        const auto global=g_project_root_path,cwd=fs::current_path();
        const auto output=parent/"Draft.yaml";
        const auto result=publish_authored_realm_draft(manager.get_realm(),"Draft",root.string(),output.string());
        INFO(result.error);REQUIRE(result.published);CHECK(result.error.empty());
        CHECK(result.cleanup_warning.empty());CHECK(result.bytes_written==fs::file_size(output));
        auto checked=read_authored_realm_for_conversion(output.string());REQUIRE(checked.document);
        CHECK(checked.document->name=="Draft");REQUIRE(checked.document->entities.size()==2);
        EditorRealmManager reopened;reopened.load_realm_from_file(output.string());
        REQUIRE(reopened.get_realm_size()==2);
        auto* restored=reopened.get_archetype(id(12));REQUIRE(restored);
        CHECK(restored->name=="Edited child");CHECK_FALSE(restored->is_visible);
        CHECK(restored->parent_id==id(11));CHECK(restored->display_order==7);
        auto* component=restored->get_element_by_id(id(25));REQUIRE(component);
        CHECK(component->name=="Edited custom");CHECK_FALSE(component->is_visible);
        CHECK_FALSE(component->allows_duplication);CHECK(component->display_order==8);
        CHECK(component->data["values"][0].as<int>()==42);
        CHECK(component->data["values"][1]["nested"].as<std::string>()=="yes");
        CHECK(component->data["values"][2].IsNull());
        CHECK(restored->elements[0].data["scale"]["x"].as<int>()==-2);
        CHECK(manager.get_snapshot()==snapshot);CHECK(manager.is_dirty());
        CHECK(YAML::Dump(custom->data)==raw);
        CHECK(read_text(temp.path())==source);CHECK(read_text(descriptor.string())=="descriptor sentinel");
        CHECK(g_project_root_path==global);CHECK(fs::current_path()==cwd);
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==1);
    }

    // QA-006 teaching: Unrepresentable hierarchy or component data must fail draft publication without bytes on disk; corrected input can recover.
    TEST_CASE("Draft rejects unrepresentable hierarchy and components without publication then recovers") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path(),parent=root/"Assets/Realms";
        fs::create_directories(parent);
        const auto output=parent/"Draft.yaml";
        const auto rejected=[&](const std::vector<EntityArchetype>& entities,const std::string& diagnostic) {
            const auto result=publish_authored_realm_draft(entities,"Draft",root.string(),output.string());
            INFO(result.error);CHECK_FALSE(result.published);CHECK(result.bytes_written==0);
            CHECK(result.error.find(diagnostic)!=std::string::npos);
            CHECK(fs::is_empty(parent));
        };
        auto a=entity(10001);
        a.elements.push_back(element("Transform",21));
        auto duplicate=element("Transform",22);
        a.elements.push_back(duplicate);
        rejected({a},"duplicate");
        a.elements.pop_back();
        a.elements[0].owner_id=id(999);
        rejected({a},"owner mismatch");
        a.elements[0].owner_id=a.id;
        a.parent_id=id(999);
        rejected({a},"missing parent");
        a.parent_id=SimpleGuid::invalid();
        a.child_ids.push_back(id(999));
        rejected({a},"inverse hierarchy");
        a.child_ids.clear();
        a.elements[0].data=YAML::Load("[1,2]");
        rejected({a},"mapping");
        a.elements[0].data=YAML::Load("{position: {x: 1, x: 2}}");
        rejected({a},"ambiguous");
        a.elements[0].data=YAML::Load("{name: Transform}");
        REQUIRE(publish_authored_realm_draft({a},"Draft",root.string(),output.string()).published);
        CHECK(fs::is_regular_file(output));
    }

    // QA-006 teaching: Empty authored Realm is a valid draft; already occupied or outside destination must be refused.
    TEST_CASE("Draft supports empty authored world and refuses existing or outside targets") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path(),parent=root/"Assets/Realms";
        fs::create_directories(parent);
        const auto output=parent/"Empty.yml";
        REQUIRE(publish_authored_realm_draft({},"Empty",root.string(),output.string()).published);
        auto checked=read_authored_realm_for_conversion(output.string());
        REQUIRE(checked.document);CHECK(checked.document->entities.empty());
        const auto before=read_text(output.string());
        for(const auto& target:{output,root/"Outside.yaml",parent/"NotDraft.json"}) {
            const auto result=publish_authored_realm_draft({},"Different",root.string(),target.string());
            CHECK_FALSE(result.published);CHECK(result.bytes_written==0);CHECK_FALSE(result.error.empty());
        }
        CHECK(read_text(output.string())==before);
        CHECK_FALSE(fs::exists(root/"Outside.yaml"));CHECK_FALSE(fs::exists(parent/"NotDraft.json"));
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==1);
    }
}

TEST_SUITE("CRI078c2_RealmLoader") {
    using namespace EditorCri;
    // QA-006 teaching: Path-aware native YAML strict read validates suffix, envelope, persistent document GUID and invalid graph without mutating output identity on failure.
    TEST_CASE("Path-aware strict read preserves native identity and rejects wrong suffix or graph") {
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        const auto payload=YAML::Load("RealmFileVersion: 1.0\nSettings: {name: Native}\nEntities: [{id: 12, name: Child, parent: 11}, {id: 11, name: Parent}]\n");
        std::string error,identity="sentinel";
        const auto bytes=encode_native_realm_yaml(payload,guid,error);
        REQUIRE(bytes.has_value());
        auto parsed=read_authored_realm_source(*bytes,"Native.RLMY",&identity);
        REQUIRE(parsed.document.has_value());
        CHECK(identity==guid);
        REQUIRE(parsed.document->entities.size()==2);
        CHECK(parsed.document->entities[0].parent_id==id(11));
        REQUIRE(parsed.document->entities[1].child_ids.size()==1);
        CHECK(parsed.document->entities[1].child_ids[0]==id(12));
        CHECK_FALSE(read_authored_realm_source(*bytes,"Wrong.yaml",&identity).document.has_value());
        CHECK(identity==guid);
        CHECK_FALSE(read_authored_realm_source(YAML::Dump(payload),"Wrong.realmy",&identity).document.has_value());
        CHECK(identity==guid);
        auto bad=YAML::Clone(payload);bad["Entities"][0]["parent"]=99;
        const auto bad_bytes=encode_native_realm_yaml(bad,guid,error);
        REQUIRE(bad_bytes.has_value());
        CHECK_FALSE(read_authored_realm_source(*bad_bytes,"Bad.realmy",&identity).document.has_value());
        CHECK(identity==guid);
        auto high=YAML::Load("RealmFileVersion: 1.0\nSettings: {name: High}\nEntities: [{id: 18446744073709551615, name: Root}]\n");
        const auto high_bytes=encode_native_realm_yaml(high,guid,error);
        REQUIRE(high_bytes.has_value());
        auto rejected=read_authored_realm_source(*high_bytes,"High.rlmy",&identity);
        CHECK_FALSE(rejected.document.has_value());
        CHECK(rejected.error.find("allocation headroom")!=std::string::npos);
        CHECK(identity==guid);
        REQUIRE(read_authored_realm_source(YAML::Dump(payload),"Legacy.realm",&identity).document.has_value());
        CHECK(identity.empty());
    }

    // QA-006 teaching: Native authored starter can be converted through the explicit route while legacy recovery reader preserves its existing semantics.
    TEST_CASE("Native file conversion accepts a valid authored starter while recovery vector retains its contract") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path();
        const auto descriptor=root/"Starter.salixproj";
        std::string error;
        REQUIRE(create_authored_project(descriptor,error));
        ProjectConfig config;fs::path plain;
        REQUIRE(read_editor_project_selection(descriptor,config,plain,error));
        const auto native=root/"Assets/Realms/Main.realmy";
        const auto bytes=encode_native_realm_yaml(YAML::LoadFile(plain.string()),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out(native,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        auto parsed=read_planar_realm_for_conversion(native.string(),root.string());
        INFO(parsed.error);
        REQUIRE(parsed.document.has_value());
        CHECK(parsed.document->main_camera_entity_id==id(11));
        const auto legacy=load_archetypes_from_file(native.string());
        REQUIRE(legacy.size()==1);
        CHECK(legacy[0].id==id(11));
        CHECK(legacy[0].name=="Main Camera");
        {std::ofstream out(native,std::ios::binary|std::ios::trunc);out<<"Entities: []\n";}
        CHECK(load_archetypes_from_file(native.string()).empty());
        CHECK_FALSE(read_authored_realm_for_conversion(native.string()).document.has_value());
    }
}

TEST_SUITE("CRI078c3_RealmLoader") {
    using namespace EditorCri;
    // QA-006 teaching: Path-aware binary reader validates native binary envelope/suffix/document GUID; arbitrary YAML/text cannot masquerade as binary.
    TEST_CASE("Binary path-aware strict read preserves native identity and rejects wrong suffix or graph") {
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        const auto payload=YAML::Load("RealmFileVersion: 1.0\nSettings: {name: Native}\nEntities: [{id: 12, name: Child, parent: 11}, {id: 11, name: Parent}]\n");
        std::string error,identity="sentinel";
        const auto bytes=encode_native_realm_binary(payload,guid,error);
        REQUIRE(bytes.has_value());
        auto parsed=read_authored_realm_source(*bytes,"Native.RLM",&identity);
        REQUIRE(parsed.document.has_value());
        CHECK(identity==guid);
        REQUIRE(parsed.document->entities.size()==2);
        CHECK(parsed.document->entities[0].parent_id==id(11));
        REQUIRE(parsed.document->entities[1].child_ids.size()==1);
        CHECK(parsed.document->entities[1].child_ids[0]==id(12));
        CHECK_FALSE(read_authored_realm_source(*bytes,"Wrong.yaml",&identity).document.has_value());
        CHECK(identity==guid);
        REQUIRE(read_authored_realm_source(YAML::Dump(payload),"Legacy.realm",&identity).document.has_value());
        CHECK(identity.empty());
        auto bad=YAML::Clone(payload);bad["Entities"][0]["parent"]=99;
        const auto bad_bytes=encode_native_realm_binary(bad,guid,error);
        REQUIRE(bad_bytes.has_value());
        CHECK_FALSE(read_authored_realm_source(*bad_bytes,"Bad.realm",&identity).document.has_value());
        CHECK(identity.empty());
        auto high=YAML::Load("RealmFileVersion: 1.0\nSettings: {name: High}\nEntities: [{id: 18446744073709551615, name: Root}]\n");
        const auto high_bytes=encode_native_realm_binary(high,guid,error);
        REQUIRE(high_bytes.has_value());
        auto rejected=read_authored_realm_source(*high_bytes,"High.rlm",&identity);
        CHECK_FALSE(rejected.document.has_value());
        CHECK(rejected.error.find("allocation headroom")!=std::string::npos);
        CHECK(identity.empty());
        REQUIRE(read_authored_realm_source(YAML::Dump(payload),"Legacy.realm",&identity).document.has_value());
        CHECK(identity.empty());
    }

    // QA-006 teaching: Native binary authored starter can feed strict conversion without breaking the separate recovery-vector reader contract.
    TEST_CASE("Binary file conversion accepts a valid authored starter while recovery vector retains its contract") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path();
        const auto descriptor=root/"Starter.salixproj";
        std::string error;
        REQUIRE(create_authored_project(descriptor,error));
        ProjectConfig config;fs::path plain;
        REQUIRE(read_editor_project_selection(descriptor,config,plain,error));
        const auto native=root/"Assets/Realms/Main.realm";
        const auto bytes=encode_native_realm_binary(YAML::LoadFile(plain.string()),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out(native,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        auto parsed=read_planar_realm_for_conversion(native.string(),root.string());
        INFO(parsed.error);
        REQUIRE(parsed.document.has_value());
        CHECK(parsed.document->main_camera_entity_id==id(11));
        const auto legacy=load_archetypes_from_file(native.string());
        REQUIRE(legacy.size()==1);
        CHECK(legacy[0].id==id(11));
        CHECK(legacy[0].name=="Main Camera");
        {std::ofstream out(native,std::ios::binary|std::ios::trunc);out<<*bytes<<"x";}
        CHECK(load_archetypes_from_file(native.string()).empty());
        CHECK_FALSE(read_authored_realm_for_conversion(native.string()).document.has_value());
    }
}
