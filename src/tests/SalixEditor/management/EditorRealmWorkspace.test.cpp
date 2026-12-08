#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/management/EditorRealmWorkspace.h>
#include <Editor/management/RealmSnapshot.h>
#include <Salix/core/Core.h>
#include <iterator>
#include <algorithm>

namespace {
    using namespace EditorCri;
    namespace fs = std::filesystem;
    struct WorkspaceFixture {
        TempRealm temp;
        fs::path root = fs::path(temp.path()).parent_path();
        fs::path realms = root / "Assets" / "Realms";
        WorkspaceFixture() {
            fs::create_directories(realms);
            register_types();
        }
        fs::path write(const fs::path& file, const std::string& bytes) {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out << bytes;
            out.close();
            REQUIRE(out.good());
            return file;
        }
        std::string read(const fs::path& file) {
            std::ifstream in(file, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        }
        std::string authored(const std::string& name) {
            return "RealmFileVersion: 1.0\nSettings: {name: " + name +
                "}\nEntities:\n"
                "  - {id: 12, name: Child, parent: 11, elements: {Custom: {id: 24, values: [1, {nested: yes}]}, Transform: {id: 25}}}\n"
                "  - {id: 11, name: Parent, elements: {Transform: {id: 21}}}\n";
        }
    };
}

TEST_SUITE("CRI077h3a_Workspace") {
    using namespace EditorCri;
    TEST_CASE("Two authored documents retain isolated manager, snapshot and overlapping IDs") {
        WorkspaceFixture f;
        const auto a=f.write(f.realms/"A.realm",f.authored("Alpha"));
        const auto b=f.write(f.realms/"B.yaml",f.authored("Beta"));
        const auto source_a=f.read(a),source_b=f.read(b);
        const auto cwd=fs::current_path(),root=g_project_root_path;
        EditorRealmWorkspace workspace(f.root);
        std::string error;
        REQUIRE(workspace.open(a,error));
        auto* first=workspace.active_document();REQUIRE(first);
        const auto first_id=first->id();
        const auto* snapshot=first->manager().get_snapshot();REQUIRE(snapshot);
        CHECK_FALSE(first->is_dirty());
        const auto* parent=first->manager().get_archetype(id(11));REQUIRE(parent);
        CHECK(parent->child_ids==std::vector<SimpleGuid>{id(12)});
        auto* child=first->edit_entity(id(12));REQUIRE(child);
        child->name="Alpha edited";
        child->elements[0].data["values"][1]["nested"]="alpha";
        CHECK(first->is_dirty());
        REQUIRE(workspace.open(b,error));
        auto* second=workspace.active_document();REQUIRE(second);
        CHECK(second!=first);CHECK(second->id()!=first_id);
        CHECK(&second->manager()!=&first->manager());
        CHECK(second->manager().get_snapshot()!=snapshot);
        CHECK_FALSE(second->is_dirty());
        auto* other=second->edit_entity(id(12));REQUIRE(other);
        CHECK(other->name=="Child");
        CHECK(other->elements[0].data["values"][1]["nested"].as<std::string>()=="yes");
        other->elements[0].data["values"][0]=99;
        CHECK(second->is_dirty());
        REQUIRE(workspace.activate(first_id));
        CHECK(workspace.active_document()==first);
        CHECK(first->manager().get_snapshot()==snapshot);
        CHECK(first->edit_entity(id(12))==child);
        CHECK(child->name=="Alpha edited");
        CHECK(child->elements[0].data["values"][0].as<int>()==1);
        CHECK(child->elements[0].data["values"][1]["nested"].as<std::string>()=="alpha");
        const auto* original=snapshot->get_entity_by_id(id(12));REQUIRE(original);
        CHECK(original->name=="Child");
        CHECK(original->elements[0].data["values"][1]["nested"].as<std::string>()=="yes");
        REQUIRE(workspace.activate(second->id()));
        CHECK(second->edit_entity(id(12))->elements[0].data["values"][0].as<int>()==99);
        CHECK(first->is_dirty());CHECK(second->is_dirty());
        CHECK(workspace.size()==2);
        CHECK(first->source_bytes()==source_a);CHECK(second->source_bytes()==source_b);
        CHECK(f.read(a)==source_a);CHECK(f.read(b)==source_b);
        CHECK(fs::current_path()==cwd);CHECK(g_project_root_path==root);
    }

    TEST_CASE("Open existing alias activates retained edits instead of reloading changed disk bytes") {
        WorkspaceFixture f;
        const auto a=f.write(f.realms/"A.realm",f.authored("Alpha"));
        const auto b=f.write(f.realms/"B.yaml",f.authored("Beta"));
        EditorRealmWorkspace workspace(f.root);std::string error;
        REQUIRE(workspace.open(a,error));
        auto* first=workspace.active_document();REQUIRE(first);
        first->set_name("Unsaved name");
        const auto before=first->source_bytes();
        REQUIRE(workspace.open(b,error));
        f.write(a,"Entities: ["); // external edit after the first open
        REQUIRE(workspace.open(f.realms/"."/"A.realm",error));
        CHECK(workspace.active_document()==first);
        CHECK(workspace.size()==2);
        CHECK(first->name()=="Unsaved name");CHECK(first->is_dirty());
        CHECK(first->source_bytes()==before);CHECK(f.read(a)=="Entities: [");
        // Windows filesystem identity is case-insensitive on ordinary NTFS.
        std::error_code ec;
        const auto alias=f.realms/"a.REALM";
        if(fs::equivalent(a,alias,ec)) {
            REQUIRE(workspace.open(alias,error));
            CHECK(workspace.active_document()==first);CHECK(workspace.size()==2);
        }
        CHECK_FALSE(workspace.activate(0));CHECK(workspace.active_document()==first);
    }

    TEST_CASE("Malformed or outside Realm open leaves active and inactive dirty records untouched") {
        WorkspaceFixture f;
        const auto a=f.write(f.realms/"A.realm",f.authored("Alpha"));
        const auto b=f.write(f.realms/"B.yaml",f.authored("Beta"));
        EditorRealmWorkspace workspace(f.root);std::string error;
        REQUIRE(workspace.open(a,error));auto* first=workspace.active_document();
        first->set_name("Dirty A");
        REQUIRE(workspace.open(b,error));auto* second=workspace.active_document();
        second->set_name("Dirty B");
        const auto malformed=f.write(f.realms/"Bad.yaml","Entities: [");
        const auto duplicate=f.write(f.realms/"Duplicate.yaml","Entities: [{id: 11, name: A, elements: {Custom: {id: 21, nested: {x: 1, x: 2}}}}]");
        const auto runtime=f.write(f.realms/"Runtime.json","{\"value0\": {\"entities\": []}}");
        const auto outside=f.write(f.root/"Outside.yaml",f.authored("Outside"));
        for (const auto& path : {malformed,duplicate,runtime,outside,f.realms/"Missing.yaml",fs::path("A.realm")}) {
            CHECK_FALSE(workspace.open(path,error));CHECK_FALSE(error.empty());
            CHECK(workspace.active_document()==second);CHECK(workspace.size()==2);
            CHECK(first->is_dirty());CHECK(second->is_dirty());
        }
        CHECK(first->name()=="Dirty A");CHECK(second->name()=="Dirty B");
        const auto empty=f.write(f.realms/"Empty.yaml","Settings: {name: Empty}\nEntities: []\n");
        REQUIRE(workspace.open(empty,error));CHECK(error.empty());
        CHECK(workspace.active_document()->manager().get_realm_size()==0);
        CHECK_FALSE(workspace.active_document()->is_dirty());
        CHECK(workspace.size()==3);
        REQUIRE(workspace.activate(first->id()));CHECK(first->name()=="Dirty A");
    }

    TEST_CASE("Document baseline detects order, metadata and unknown property changes independent of UI states") {
        WorkspaceFixture f;
        const auto source=f.write(f.realms/"A.realm",f.authored("Alpha"));
        EditorRealmWorkspace workspace(f.root);std::string error;
        REQUIRE(workspace.open(source,error));auto* document=workspace.active_document();
        REQUIRE(document);CHECK_FALSE(document->is_dirty());
        auto* child=document->edit_entity(id(12));REQUIRE(child);
        child->state=ArchetypeState::Modified;CHECK_FALSE(document->is_dirty());
        // Move whole vectors, not YAML::Node assignments during std::swap.
        // Node assignment can update the shared YAML graph itself.
        auto original_elements=std::move(child->elements);
        child->elements={original_elements[1],original_elements[0]};
        CHECK(document->is_dirty());
        child->elements=std::move(original_elements);
        CHECK_FALSE(document->is_dirty());
        child->is_visible=false;CHECK(document->is_dirty());
        child->is_visible=true;CHECK_FALSE(document->is_dirty());
        const auto original_data=YAML::Clone(child->elements[0].data);
        child->elements[0].data["values"][0]=42;CHECK(document->is_dirty());
        child->elements[0].data.reset(original_data);CHECK_FALSE(document->is_dirty());
        document->set_name("Different");CHECK(document->is_dirty());
        document->set_name("Alpha");CHECK_FALSE(document->is_dirty());
        CHECK(f.read(source)==document->source_bytes());
    }
}

#include <Editor/management/RealmLoader.h>
TEST_SUITE("CRI077h3c1_RealmSave") {
    using namespace EditorCri;
    TEST_CASE("Existing authored source save rebases only active document and preserves raw unknown data") {
        WorkspaceFixture f;
        const auto a=f.write(f.realms/"A.realm",f.authored("Alpha"));
        const auto b=f.write(f.realms/"B.yaml",f.authored("Beta"));
        EditorRealmWorkspace w(f.root);std::string error,warning;
        REQUIRE(w.open(a,error));auto* first=w.active_document();REQUIRE(first);
        auto* child=first->edit_entity(id(12));REQUIRE(child);
        child->name="Edited A";child->state=ArchetypeState::Modified;
        child->elements[0].data["values"][1]["nested"]="edited";
        child->elements[0].state=ArchetypeState::New;
        REQUIRE(w.open(b,error));auto* second=w.active_document();REQUIRE(second);
        second->set_name("Dirty B");const auto other_bytes=second->source_bytes();
        const auto* other_snapshot=second->manager().get_snapshot();
        REQUIRE(w.activate(first->id()));
        const auto* manager=&first->manager();const auto* old_snapshot=manager->get_snapshot();
        INFO(error);REQUIRE(w.save_active({},error,warning));
        CHECK_FALSE(first->is_dirty());CHECK(first->source_matches_disk());
        CHECK(first->source_bytes()==f.read(a));CHECK(first->edit_entity(id(12))==child);
        CHECK(&first->manager()==manager);CHECK(manager->get_snapshot()!=old_snapshot);
        CHECK(child->state==ArchetypeState::UnModified);
        CHECK(child->elements[0].state==ArchetypeState::UnModified);
        auto parsed=read_authored_realm_text(f.read(a));REQUIRE(parsed.document);
        REQUIRE(parsed.document->entities.size()==2);
        CHECK(parsed.document->entities[0].name=="Edited A");
        CHECK(parsed.document->entities[0].elements[0].data["values"][1]["nested"].as<std::string>()=="edited");
        CHECK(second->is_dirty());CHECK(second->manager().get_snapshot()==other_snapshot);
        CHECK(f.read(b)==other_bytes);CHECK(w.size()==2);
        const auto* saved_snapshot=manager->get_snapshot();
        const auto saved_bytes=f.read(a);
        REQUIRE(w.save_active({},error,warning));
        CHECK(f.read(a)==saved_bytes);CHECK(manager->get_snapshot()==saved_snapshot);
    }

    TEST_CASE("Conflict and failed Save As preserve bytes edits and snapshot; fresh Save As recovers") {
        WorkspaceFixture f;
        const auto a=f.write(f.realms/"A.yaml",f.authored("Alpha"));
        const auto b=f.write(f.realms/"B.yaml",f.authored("Beta"));
        EditorRealmWorkspace w(f.root);std::string error,warning;
        REQUIRE(w.open(b,error));REQUIRE(w.open(a,error));
        auto* doc=w.active_document();REQUIRE(doc);
        doc->set_name("Edited");
        const auto original=doc->source_bytes();const auto* snapshot=doc->manager().get_snapshot();
        f.write(a,"Entities: []\n");
        CHECK_FALSE(w.save_active({},error,warning));
        CHECK(error.find("saved source changed")!=std::string::npos);
        CHECK(f.read(a)=="Entities: []\n");
        const auto occupied=f.write(f.realms/"Occupied.yaml","Do not overwrite");
        for (const auto& target:{a,b,occupied,f.root/"Outside.yaml",f.realms/"Bad.json",f.realms/"NUL.yaml"}) {
            CHECK_FALSE(w.save_active(target,error,warning));
            CHECK(doc->source_bytes()==original);CHECK(doc->manager().get_snapshot()==snapshot);
            CHECK(doc->is_dirty());
        }
        CHECK(f.read(occupied)=="Do not overwrite");
        fs::remove(a);
        CHECK_FALSE(w.save_active({},error,warning));
        CHECK_FALSE(fs::exists(a));CHECK(doc->is_dirty());
        const auto new_source=f.realms/"Recovered.yaml";
        INFO(error);REQUIRE(w.save_active(new_source,error,warning));
        CHECK(w.active_document()==doc);CHECK(w.size()==2);
        CHECK(fs::equivalent(doc->source_path(),new_source));
        CHECK(doc->source_matches_disk());CHECK_FALSE(doc->is_dirty());
        CHECK_FALSE(fs::exists(a));CHECK(f.read(b)==f.authored("Beta"));
        const auto bytes=f.read(new_source);
        REQUIRE(w.open(new_source,error));CHECK(w.active_document()==doc);CHECK(w.size()==2);
        CHECK(f.read(new_source)==bytes);
    }

    TEST_CASE("Unrepresentable duplicate component fails without overwriting existing authored bytes") {
        WorkspaceFixture f;const auto a=f.write(f.realms/"A.yaml",f.authored("Alpha"));
        EditorRealmWorkspace w(f.root);std::string error,warning;
        REQUIRE(w.open(a,error));auto* doc=w.active_document();
        auto* child=doc->edit_entity(id(12));REQUIRE(child);
        auto duplicate=child->elements[0];duplicate.id=id(999);
        child->elements.push_back(std::move(duplicate));
        const auto* snapshot=doc->manager().get_snapshot();const auto bytes=f.read(a);
        CHECK_FALSE(w.save_active({},error,warning));
        CHECK(error.find("duplicate")!=std::string::npos);
        CHECK(f.read(a)==bytes);CHECK(doc->source_bytes()==bytes);
        CHECK(doc->manager().get_snapshot()==snapshot);CHECK(doc->is_dirty());
        CHECK_FALSE(w.save_active(f.realms/"New.yaml",error,warning));
        CHECK_FALSE(fs::exists(f.realms/"New.yaml"));
        for (const auto& entry:fs::directory_iterator(f.realms))
            CHECK(entry.path().filename()==a.filename());
    }
}
