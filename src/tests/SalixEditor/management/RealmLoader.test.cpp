// Tests for Editor/management/RealmLoader.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/management/RealmLoader.h>

namespace {
using namespace EditorCri;
auto load(TempRealm& f, const std::string& yaml) { return load_archetypes_from_file(f.write(yaml)); }
}
TEST_SUITE("EditorCRI001_RealmLoader") {
    TEST_CASE("CRI001 RealmLoader: missing file returns empty") {
        TempRealm f; CHECK(load_archetypes_from_file(f.path()).empty());
    }

    TEST_CASE("CRI001 RealmLoader: invalid YAML returns empty") {
        TempRealm f; CHECK(load(f,"Entities: [").empty());
    }

    TEST_CASE("CRI001 RealmLoader: missing or nonsequence Entities rejected") {
        TempRealm f; CHECK(load(f,"Other: []").empty()); CHECK(load(f,"Entities: {name: Bad}").empty());
    }

    TEST_CASE("CRI001 RealmLoader: empty entity sequence accepted") {
        TempRealm f; CHECK(load(f,"Entities: []").empty());
    }

    TEST_CASE("CRI001 RealmLoader: identity and root defaults preserved") {
        TempRealm f; auto r=load(f,"Entities: [{name: Root, id: 10001}]"); REQUIRE(r.size()==1); CHECK(r[0].name=="Root"); CHECK(r[0].id==id(10001)); CHECK_FALSE(r[0].parent_id.is_valid());
    }

    TEST_CASE("CRI001 RealmLoader: invalid entities skipped without dropping valid siblings") {
        TempRealm f; auto r=load(f,"Entities: [bad, {name: NoId}, {id: 3}, {name: BadId, id: nope}, {name: Good, id: 9}]"); REQUIRE(r.size()==1); CHECK(r[0].id==id(9));
    }

    TEST_CASE("CRI001 RealmLoader: parent references and self parenting") {
        TempRealm f; auto r=load(f,"Entities: [{name: Child, id: 2, parent: 1}, {name: Self, id: 3, parent: 3}, {name: Root, id: 1, parent: null}]"); REQUIRE(r.size()==3); CHECK(r[0].parent_id==id(1)); CHECK_FALSE(r[1].parent_id.is_valid()); CHECK_FALSE(r[2].parent_id.is_valid());
    }

    TEST_CASE("CRI001 RealmLoader: element metadata separated from property YAML") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 1, elements: {Transform: {id: 2, name: Local, allows_duplication: false, position: {x: 1,y: 2,z: 3}}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); const auto& e=r[0].elements[0]; CHECK(e.id==id(2)); CHECK(e.owner_id==id(1)); CHECK(e.name=="Local"); CHECK_FALSE(e.allows_duplication); CHECK_FALSE(e.data["id"]); CHECK_FALSE(e.data["allows_duplication"]); CHECK(e.data["position"]["x"].as<int>()==1);
    }

    TEST_CASE("CRI001 RealmLoader: unknown component data and legacy name preserved") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 1, elements: {FutureType: {id: 2, payload: [4,5]}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); const auto& e=r[0].elements[0]; CHECK(e.type_name=="FutureType"); CHECK(e.name=="FutureType"); CHECK(e.data["name"].as<std::string>()=="FutureType"); CHECK(e.allows_duplication); CHECK(e.data["payload"][1].as<int>()==5);
    }

    TEST_CASE("CRI001 RealmLoader: malformed elements skipped independently") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 1, elements: {Bad: 3, Missing: {name: X}, Invalid: {id: nope}, BadFlag: {id: 4, allows_duplication: nope}, Good: {id: 5}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); CHECK(r[0].elements[0].id==id(5));
    }
}


namespace {
using namespace EditorCri;
}
TEST_SUITE("EditorCRI007_RealmLoader") {
    using namespace EditorCri;
    TEST_CASE("CRI007 RealmLoader: non scalar root yields empty model") {
        TempRealm f; CHECK(load(f,"[1, 2, 3]").empty());
    }

    TEST_CASE("CRI007 RealmLoader: malformed parent field falls back to root") {
        TempRealm f; auto r=load(f,"Entities: [{name: Root, id: 11, parent: invalid}]"); REQUIRE(r.size()==1); CHECK_FALSE(r[0].parent_id.is_valid());
    }

    TEST_CASE("CRI007 RealmLoader: zero parent is treated as root") {
        TempRealm f; auto r=load(f,"Entities: [{name: Root, id: 11, parent: 0}]"); REQUIRE(r.size()==1); CHECK_FALSE(r[0].parent_id.is_valid());
    }

    TEST_CASE("CRI007 RealmLoader: uint64 identity beyond 32 bits survives loading") {
        TempRealm f; auto r=load(f,"Entities: [{name: Large, id: 4294967297, parent: 4294967296}]"); REQUIRE(r.size()==1); CHECK(r[0].id==id(4294967297ULL)); CHECK(r[0].parent_id==id(4294967296ULL));
    }

    TEST_CASE("CRI007 RealmLoader: empty elements mapping preserves entity") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: {}}]"); REQUIRE(r.size()==1); CHECK(r[0].elements.empty());
    }

    TEST_CASE("CRI007 RealmLoader: nonmapping elements are ignored without dropping entity") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: [one,two]}]"); REQUIRE(r.size()==1); CHECK(r[0].elements.empty());
    }

    TEST_CASE("CRI007 RealmLoader: nested component data remains structured") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: {Future: {id: 21, settings: {enabled: true, list: [a,b]}}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); auto n=r[0].elements[0].data["settings"]; CHECK(n["enabled"].as<bool>()); CHECK(n["list"][1].as<std::string>()=="b");
    }

    TEST_CASE("CRI007 RealmLoader: invalid element name skips only malformed component") {
        TempRealm f; auto r=load(f,"Entities: [{name: E, id: 11, elements: {Bad: {id: 21, name: [a,b]}, Good: {id: 22}}}]"); REQUIRE(r.size()==1); REQUIRE(r[0].elements.size()==1); CHECK(r[0].elements[0].id==id(22));
    }

    TEST_CASE("CRI007 RealmLoader: owner IDs assigned to components in separate entities") {
        TempRealm f; auto r=load(f,"Entities: [{name: A, id: 11, elements: {Transform: {id: 21}}}, {name: B, id: 12, elements: {Transform: {id: 22}}}]"); REQUIRE(r.size()==2); REQUIRE(r[0].elements.size()==1); REQUIRE(r[1].elements.size()==1); CHECK(r[0].elements[0].owner_id==id(11)); CHECK(r[1].elements[0].owner_id==id(12));
    }

    TEST_CASE("CRI007 RealmLoader: repeated loads do not share mutable YAML nodes") {
        TempRealm f; auto path=f.write("Entities: [{name: E, id: 11, elements: {Transform: {id: 21, name: Original}}}]"); auto a=load_archetypes_from_file(path),b=load_archetypes_from_file(path); REQUIRE(a.size()==1); REQUIRE(b.size()==1); a[0].elements[0].data["name"]="Edited"; CHECK(b[0].elements[0].data["name"].as<std::string>()=="Original");
    }
}


TEST_SUITE("EditorCRI011_RealmLoader") {
    using namespace EditorCri;
    TEST_CASE("CRI011 RealmLoader: zero entity identity rejected while valid siblings load") {
        TempRealm f;auto r=load(f,"Entities: [{name: Invalid, id: 0}, {name: Valid, id: 11}]");REQUIRE(r.size()==1);CHECK(r[0].id==id(11));
    }

    TEST_CASE("CRI011 RealmLoader: duplicate entity identity preserves first complete record") {
        TempRealm f;auto r=load(f,"Entities: [{name: First, id: 11}, {name: Duplicate, id: 11}, {name: Next, id: 12}]");REQUIRE(r.size()==2);CHECK(r[0].name=="First");CHECK(r[1].id==id(12));
    }

    TEST_CASE("CRI011 RealmLoader: duplicate entity cannot reserve component IDs from later valid entities") {
        TempRealm f;auto r=load(f,"Entities: [{name: First, id: 11}, {name: Duplicate, id: 11, elements: {Transform: {id: 21}}}, {name: Valid, id: 12, elements: {Transform: {id: 21}}}]");REQUIRE(r.size()==2);REQUIRE(r[1].elements.size()==1);CHECK(r[1].elements[0].owner_id==id(12));
    }

    TEST_CASE("CRI011 RealmLoader: invalid zero component does not discard valid owner") {
        TempRealm f;auto r=load(f,"Entities: [{name: Root, id: 11, elements: {Bad: {id: 0}, Good: {id: 21}}}]");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].id==id(21));
    }

    TEST_CASE("CRI011 RealmLoader: duplicate component IDs within one entity preserve first") {
        TempRealm f;auto r=load(f,"Entities: [{name: Root, id: 11, elements: {First: {id: 21, name: Original}, Second: {id: 21, name: Duplicate}}}]");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].type_name=="First");CHECK(r[0].elements[0].name=="Original");
    }

    TEST_CASE("CRI011 RealmLoader: duplicate component IDs across owners preserve unique lookup") {
        TempRealm f;auto r=load(f,"Entities: [{name: A, id: 11, elements: {Transform: {id: 21}}}, {name: B, id: 12, elements: {Sprite2D: {id: 21}, Camera: {id: 22}}}]");REQUIRE(r.size()==2);REQUIRE(r[0].elements.size()==1);REQUIRE(r[1].elements.size()==1);CHECK(r[0].elements[0].owner_id==id(11));CHECK(r[1].elements[0].id==id(22));
    }

    TEST_CASE("CRI011 RealmLoader: malformed component does not reserve its ID") {
        TempRealm f;auto r=load(f,"Entities: [{name: Root, id: 11, elements: {Bad: {id: 21, name: [bad]}, Good: {id: 21, name: Valid}}}]");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].name=="Valid");
    }

    TEST_CASE("CRI011 RealmLoader: malformed entity name does not reserve its ID") {
        TempRealm f;auto r=load(f,"Entities: [{name: [bad], id: 11}, {name: Valid, id: 11}]");REQUIRE(r.size()==1);CHECK(r[0].name=="Valid");
    }

    TEST_CASE("CRI011 RealmLoader: sequence component key skips only invalid component") {
        TempRealm f;auto r=load(f,"Entities:\n - name: Root\n   id: 11\n   elements:\n     ? [Bad, Key]\n     : {id: 21}\n     Good: {id: 22}\n");REQUIRE(r.size()==1);REQUIRE(r[0].elements.size()==1);CHECK(r[0].elements[0].id==id(22));
    }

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
    TEST_CASE("Planar semantic preflight rejects unknown components and properties") {
        PlanarConversionInput f;
        f.rejects(f.source("texture_path: Assets/Images/ghost.png, typo: 2"),"unsupported field 'typo'");
        f.rejects(f.source("texture_path: Assets/Images/ghost.png",
            "active: true, projection_mode: Orthographic","scale: {x: -2, y: 3, z: 1}",
            ", NativeScript: {id: 27}"),"unsupported built-in conversion component");
        f.rejects("Entities: [{id: 11, name: Camera, elements: {Camera: {id: 21, active: true, projection_mode: Orthographic}}}]",
            "explicit Transform and BoxCollider required");
    }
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
