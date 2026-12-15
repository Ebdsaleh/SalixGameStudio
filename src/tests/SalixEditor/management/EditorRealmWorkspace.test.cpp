// QA-006: EditorRealmWorkspace is a multi-document authored Realm editor, not a live game Realm manager. WorkspaceFixture owns an isolated Assets/Realms tree, registered types, exact source bytes and per-document EditorRealmManager/RealmSnapshot.
// Opening canonical aliases reuses an already-open in-memory document; dirty edits, unknown YAML, native GUIDs and external byte conflicts must survive switching or failed save.
// New documents have distinct session IDs, start dirty and require Save As. Native YAML (.realmy/.rlmy), native binary (.realm/.rlm), and legacy authored YAML are intentionally different persistence formats; runtime export is a separate route.
#include <Salix/management/RealmFormat.h>
#include <Editor/management/RealmLoader.h>
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/management/EditorRealmWorkspace.h>
#include <Editor/management/RealmSnapshot.h>
#include <Salix/core/Core.h>
#include <iterator>
#include <algorithm>
#include <stdexcept>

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
    // QA-006 teaching: Opening two authored files with overlapping entity GUIDs creates distinct document managers/snapshots, preserves each dirty edit and leaves CWD/process root untouched.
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

    // QA-006 teaching: Canonical path aliases reactivate an already-open in-memory document and retain unsaved edits even if disk bytes have changed externally.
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

    // QA-006 teaching: Malformed, duplicate-key, runtime-export or out-of-root opens must fail without touching active/inactive dirty document state.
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

    // QA-006 teaching: Document equality tracks order, authored metadata and unknown nested YAML; transient UI Modified flags alone do not create a file change.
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
    // QA-006 teaching: Saving the active authored file rebases only that document's source bytes/snapshot, preserving unknown raw YAML and another inactive document's edits.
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

    // QA-006 teaching: An externally modified file or invalid/occupied Save As target cannot overwrite original bytes, pending edits or snapshot; a genuinely new destination recovers.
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

    // QA-006 teaching: Duplicate component representations that cannot be serialized safely must fail closed without overwriting the existing source or creating a Save As file.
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

TEST_SUITE("CRI077h3c2_NewRealm") {
    using namespace EditorCri;
    // QA-006 teaching: Each new untitled document starts dirty without a backing path; plain Save rejects until an explicit distinct Save As, without damaging other sessions.
    TEST_CASE("New empty Realms are independently dirty with no files until first Save As") {
        WorkspaceFixture f;
        const auto source=f.write(f.realms/"A.yaml",f.authored("Alpha"));
        const auto original=f.read(source);
        EditorRealmWorkspace w(f.root);std::string error,warning;
        REQUIRE(w.open(source,error));auto* first=w.active_document();REQUIRE(first);
        first->set_name("Unsaved Alpha");
        REQUIRE(w.create_new("Untitled",error));auto* a=w.active_document();REQUIRE(a);
        CHECK(a->is_dirty());CHECK_FALSE(a->has_saved_source());
        CHECK(a->source_path().empty());CHECK(a->source_bytes().empty());
        CHECK_FALSE(a->source_matches_disk());CHECK(a->manager().get_realm().empty());
        CHECK(a->manager().get_snapshot()!=nullptr);
        CHECK_FALSE(w.save_active({},error,warning));
        CHECK(error.find("requires Save As")!=std::string::npos);
        REQUIRE(w.create_new("Untitled",error));auto* b=w.active_document();REQUIRE(b);
        CHECK(b!=a);CHECK(b->id()!=a->id());CHECK(b->is_dirty());
        CHECK(w.size()==3);
        CHECK_FALSE(w.save_active(source,error,warning));CHECK(b->is_dirty());
        for (const auto& entry:fs::directory_iterator(f.realms))
            CHECK(entry.path().filename()==source.filename());
        REQUIRE(w.activate(a->id()));
        a->set_name("New A");
        const auto target=f.realms/"New A.yaml";
        INFO(error);REQUIRE(w.save_active(target,error,warning));
        CHECK(w.active_document()==a);CHECK(a->has_saved_source());
        CHECK_FALSE(a->is_dirty());CHECK(a->source_matches_disk());
        auto parsed=read_authored_realm_text(f.read(target));REQUIRE(parsed.document);
        CHECK(parsed.document->name=="New A");CHECK(parsed.document->entities.empty());
        EditorRealmWorkspace reopened(f.root);
        REQUIRE(reopened.open(target,error));REQUIRE(reopened.active_document());
        CHECK_FALSE(reopened.active_document()->is_dirty());
        CHECK(reopened.active_document()->has_saved_source());
        CHECK(reopened.active_document()->source_matches_disk());
        CHECK(reopened.active_document()->manager().get_realm().empty());
        REQUIRE(w.open(target,error));CHECK(w.active_document()==a);CHECK(w.size()==3);
        REQUIRE(w.activate(b->id()));CHECK(b->name()=="Untitled");CHECK(b->is_dirty());
        CHECK(first->is_dirty());CHECK(f.read(source)==original);
    }

    // QA-006 teaching: Invalid empty, whitespace, control-character or oversized document names cannot consume a session ID or displace a retained dirty document.
    TEST_CASE("Invalid new document names do not consume identity or disturb retained edits") {
        WorkspaceFixture f;EditorRealmWorkspace w(f.root);std::string error;
        REQUIRE(w.create_new("First",error));auto* first=w.active_document();REQUIRE(first);
        first->set_name("Retained");
        const auto* snapshot=first->manager().get_snapshot();
        for (const auto& name:{std::string{},std::string("   "),std::string("bad\nname"),
             std::string("bad\0name",8),std::string(256,'x')}) {
            CHECK_FALSE(w.create_new(name,error));CHECK_FALSE(error.empty());
            CHECK(w.active_document()==first);CHECK(w.size()==1);
            CHECK(first->is_dirty());CHECK(first->manager().get_snapshot()==snapshot);
        }
        REQUIRE(w.create_new("Second",error));REQUIRE(w.active_document());
        CHECK(w.active_document()->id()==first->id()+1);
        CHECK(first->name()=="Retained");CHECK(fs::is_empty(f.realms));
    }
}

TEST_SUITE("CRI077h3d1_Workspace") {
    using namespace EditorCri;
    // QA-006 teaching: Save All returns per-document success/conflict/first-save reports while keeping currently active document and untouched snapshots stable.
    TEST_CASE("Save All reports independent successes conflicts and first saves without activation") {
        WorkspaceFixture f;
        const auto a=f.write(f.realms/"A.yaml",f.authored("Alpha"));
        const auto b=f.write(f.realms/"B.yaml",f.authored("Beta"));
        const auto c=f.write(f.realms/"C.yaml",f.authored("Gamma"));
        EditorRealmWorkspace w(f.root);std::string error;
        REQUIRE(w.open(a,error));auto* first=w.active_document();REQUIRE(first);
        first->set_name("Edited A");
        REQUIRE(w.open(b,error));auto* second=w.active_document();REQUIRE(second);
        second->set_name("Edited B");const auto* old_snapshot=second->manager().get_snapshot();
        const auto old_bytes=second->source_bytes();
        REQUIRE(w.open(c,error));auto* third=w.active_document();REQUIRE(third);
        third->set_name("Edited C after conflict");
        REQUIRE(w.create_new("Untitled",error));auto* fourth=w.active_document();REQUIRE(fourth);
        const auto* active_manager=&fourth->manager();
        f.write(b,"Entities: []\n");
        CHECK_THROWS_AS(w.save_all({{99999,f.realms/"Unknown.yaml"}}),std::invalid_argument);
        CHECK(first->is_dirty());CHECK(f.read(a)==f.authored("Alpha"));
        auto reports=w.save_all();REQUIRE(reports.size()==4);
        CHECK(reports[0].id==first->id());CHECK(reports[0].outcome==RealmSaveOutcome::Saved);
        CHECK(reports[1].id==second->id());CHECK(reports[1].outcome==RealmSaveOutcome::Failed);
        CHECK(reports[1].error.find("saved source changed")!=std::string::npos);
        CHECK(reports[2].outcome==RealmSaveOutcome::Saved);
        CHECK(reports[3].outcome==RealmSaveOutcome::Failed);
        CHECK(reports[3].error.find("requires Save As")!=std::string::npos);
        CHECK_FALSE(first->is_dirty());CHECK(first->source_matches_disk());
        CHECK(second->is_dirty());CHECK(second->manager().get_snapshot()==old_snapshot);
        CHECK(second->source_bytes()==old_bytes);CHECK(f.read(b)=="Entities: []\n");
        CHECK_FALSE(third->is_dirty());CHECK(third->source_matches_disk());
        CHECK(f.read(c).find("Edited C after conflict")!=std::string::npos);
        const auto* clean_snapshot=third->manager().get_snapshot();
        const auto clean_bytes=f.read(c);
        CHECK(fourth->is_dirty());CHECK(w.active_document()==fourth);
        CHECK(&fourth->manager()==active_manager);
        const auto recovery=f.realms/"Recovered B.yaml",fresh=f.realms/"New.yaml";
        reports=w.save_all({{second->id(),recovery},{fourth->id(),fresh}});
        REQUIRE(reports.size()==4);
        CHECK(reports[0].outcome==RealmSaveOutcome::Unchanged);
        CHECK(reports[1].outcome==RealmSaveOutcome::Saved);
        CHECK(reports[2].outcome==RealmSaveOutcome::Unchanged);
        CHECK(reports[3].outcome==RealmSaveOutcome::Saved);
        CHECK(w.active_document()==fourth);CHECK(&fourth->manager()==active_manager);
        for(const auto* d:w.documents()){CHECK_FALSE(d->is_dirty());CHECK(d->source_matches_disk());}
        CHECK(f.read(b)=="Entities: []\n");CHECK(f.read(c)==clean_bytes);
        CHECK(third->manager().get_snapshot()==clean_snapshot);
        auto parsed=read_authored_realm_text(f.read(recovery));REQUIRE(parsed.document);
        CHECK(parsed.document->name=="Edited B");
        parsed=read_authored_realm_text(f.read(fresh));REQUIRE(parsed.document);
        CHECK(parsed.document->name=="Untitled");CHECK(parsed.document->entities.empty());
    }

    // QA-006 teaching: Close requires confirmation for dirty or externally modified documents, and retired session IDs must not be recycled.
    TEST_CASE("Close protects dirty and externally changed documents and never reuses IDs") {
        WorkspaceFixture f;
        const auto a=f.write(f.realms/"A.yaml",f.authored("Alpha"));
        EditorRealmWorkspace w(f.root);std::string error;
        REQUIRE(w.open(a,error));auto* first=w.active_document();REQUIRE(first);
        const auto first_id=first->id();
        REQUIRE(w.create_new("New",error));auto* second=w.active_document();REQUIRE(second);
        const auto second_id=second->id();
        CHECK_FALSE(w.close(second_id,false,error));CHECK(w.active_document()==second);
        CHECK(second->requires_close_confirmation());CHECK(w.size()==2);
        f.write(a,"Entities: []\n");
        CHECK_FALSE(first->is_dirty());CHECK(first->requires_close_confirmation());
        CHECK_FALSE(w.close(first_id,false,error));CHECK(w.size()==2);
        REQUIRE(w.close(second_id,true,error));CHECK(w.active_document()==first);
        CHECK(w.size()==1);CHECK(f.read(a)=="Entities: []\n");
        REQUIRE(w.close(first_id,true,error));CHECK(w.active_document()==nullptr);CHECK(w.size()==0);
        CHECK_FALSE(w.close(first_id,true,error));
        REQUIRE(w.create_new("Next",error));REQUIRE(w.active_document());
        CHECK(w.active_document()->id()>second_id);
        CHECK_FALSE(w.activate(second_id));CHECK(f.read(a)=="Entities: []\n");
    }
}

TEST_SUITE("CRI078c2_RealmWorkspace") {
    using namespace EditorCri;
    // QA-006 teaching: Native YAML Save As creates a persistent GUID, ordinary Save retains it and later Save As creates an independent destination identity.
    TEST_CASE("Native Save As creates identity, ordinary Save retains it and another Save As is independent") {
        WorkspaceFixture f;
        const auto legacy=f.write(f.realms/"A.realm",f.authored("Alpha"));
        const auto original=f.read(legacy);
        const auto a=f.realms/"A.realmy",b=f.realms/"B.rlmy",plain=f.realms/"B.yaml";
        EditorRealmWorkspace w(f.root);
        std::string error,warning;
        REQUIRE(w.open(legacy,error));
        auto* doc=w.active_document();
        REQUIRE(doc);
        const auto session_id=doc->id();
        CHECK(doc->document_guid().empty());
        REQUIRE(w.save_active(a,error,warning));
        REQUIRE_FALSE(doc->document_guid().empty());
        const auto first_guid=doc->document_guid();
        const auto first=f.read(a);
        CHECK(doc->id()==session_id);
        CHECK(f.read(legacy)==original);
        REQUIRE(w.save_active({},error,warning));
        CHECK(f.read(a)==first);
        doc->set_name("Edited");
        REQUIRE(w.save_active({},error,warning));
        const auto edited=f.read(a);
        CHECK(edited!=first);
        CHECK(doc->document_guid()==first_guid);
        CHECK_FALSE(doc->is_dirty());
        auto decoded=decode_native_realm_yaml(edited,error);
        REQUIRE(decoded.has_value());
        CHECK(decoded->document_guid==first_guid);
        CHECK(decoded->authored["Settings"]["name"].Scalar()=="Edited");
        REQUIRE(w.save_active(b,error,warning));
        REQUIRE_FALSE(doc->document_guid().empty());
        CHECK(doc->document_guid()!=first_guid);
        const auto second_guid=doc->document_guid(),second=f.read(b);
        CHECK(doc->id()==session_id);
        CHECK(f.read(a)==edited);
        REQUIRE(w.open(a,error));
        REQUIRE(w.size()==2);
        CHECK(w.active_document()->document_guid()==first_guid);
        REQUIRE(w.activate(session_id));
        CHECK(w.active_document()->document_guid()==second_guid);
        REQUIRE(w.save_active(plain,error,warning));
        CHECK(doc->document_guid().empty());
        CHECK(f.read(b)==second);
        CHECK(read_authored_realm_text(f.read(plain)).document.has_value());
        CHECK_FALSE(YAML::Load(f.read(plain))["SalixRealm"].IsDefined());
        CHECK(f.read(legacy)==original);
        CHECK(doc->id()==session_id);
    }

    // QA-006 teaching: Same native YAML GUID in two files cannot create duplicate open identity; later external byte edit must block stale save without dropping in-memory work.
    TEST_CASE("Duplicate native GUID and external edit cannot replace retained authored work") {
        WorkspaceFixture f;
        const auto source=f.realms/"A.realmy",copy=f.realms/"Copied.rlmy";
        std::string error,warning;
        const auto bytes=encode_native_realm_yaml(YAML::Load(f.authored("Alpha")),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        f.write(source,*bytes);f.write(copy,*bytes);
        EditorRealmWorkspace w(f.root);
        REQUIRE(w.open(source,error));
        auto* doc=w.active_document();
        REQUIRE(doc);
        REQUIRE(w.open(source,error));
        CHECK(w.size()==1);
        CHECK_FALSE(w.open(copy,error));
        CHECK(error.find("already open")!=std::string::npos);
        CHECK(w.size()==1);
        CHECK(w.active_document()==doc);
        doc->set_name("Retained edit");
        f.write(source,*bytes+"\n");
        CHECK_FALSE(w.save_active({},error,warning));
        CHECK(doc->is_dirty());
        CHECK(doc->source_bytes()==*bytes);
        CHECK(f.read(source)==*bytes+"\n");
        CHECK(f.read(copy)==*bytes);
        REQUIRE(w.save_active(f.realms/"Recovery.realmy",error,warning));
        CHECK(doc->document_guid()!="12345678-90ab-4cde-8123-456789abcdef");
        CHECK(f.read(source)==*bytes+"\n");
        CHECK_FALSE(doc->is_dirty());
    }

    // QA-006 teaching: Save All can persist an inactive native YAML document and first-save an unnamed new native document without switching active selection.
    TEST_CASE("Mixed Save All preserves inactive native identity and first-saves an unnamed native document") {
        WorkspaceFixture f;
        const auto a=f.realms/"A.realmy",b=f.realms/"B.rlmy";
        std::string error,warning;
        const auto original=encode_native_realm_yaml(YAML::Load(f.authored("Alpha")),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(original.has_value());
        f.write(a,*original);
        EditorRealmWorkspace w(f.root);
        REQUIRE(w.open(a,error));
        auto* inactive=w.active_document();REQUIRE(inactive);
        inactive->set_name("Alpha changed");
        REQUIRE(w.create_new("Beta",error));
        auto* active=w.active_document();REQUIRE(active!=inactive);
        const auto reports=w.save_all({{active->id(),b}});
        REQUIRE(reports.size()==2);
        CHECK(reports[0].outcome==RealmSaveOutcome::Saved);
        CHECK(reports[1].outcome==RealmSaveOutcome::Saved);
        CHECK(w.active_document()==active);
        CHECK(inactive->document_guid()=="12345678-90ab-4cde-8123-456789abcdef");
        REQUIRE_FALSE(active->document_guid().empty());
        CHECK(active->document_guid()!=inactive->document_guid());
        CHECK_FALSE(inactive->is_dirty());CHECK_FALSE(active->is_dirty());
        CHECK(f.read(a)==inactive->source_bytes());CHECK(f.read(b)==active->source_bytes());
        CHECK(f.read(a)!=*original);
    }
}

TEST_SUITE("CRI078c3_RealmWorkspace") {
    using namespace EditorCri;
    // QA-006 teaching: Native binary Save As creates and retains GUID across ordinary Save, while another Save As publishes independent binary identity.
    TEST_CASE("Binary Save As creates identity, ordinary Save retains it and another Save As is independent") {
        WorkspaceFixture f;
        const auto legacy=f.write(f.realms/"A.realm",f.authored("Alpha"));
        const auto original=f.read(legacy);
        const auto a=f.realms/"NewA.realm",b=f.realms/"B.rlm",plain=f.realms/"B.yaml";
        EditorRealmWorkspace w(f.root);
        std::string error,warning;
        REQUIRE(w.open(legacy,error));
        auto* doc=w.active_document();
        REQUIRE(doc);
        const auto session_id=doc->id();
        CHECK(doc->document_guid().empty());
        REQUIRE(w.save_active(a,error,warning));
        REQUIRE_FALSE(doc->document_guid().empty());
        const auto first_guid=doc->document_guid();
        const auto first=f.read(a);
        CHECK(doc->id()==session_id);
        CHECK(f.read(legacy)==original);
        REQUIRE(w.save_active({},error,warning));
        CHECK(f.read(a)==first);
        doc->set_name("Edited");
        REQUIRE(w.save_active({},error,warning));
        const auto edited=f.read(a);
        CHECK(edited!=first);
        CHECK(doc->document_guid()==first_guid);
        CHECK_FALSE(doc->is_dirty());
        auto decoded=decode_native_realm_binary(edited,error);
        REQUIRE(decoded.has_value());
        CHECK(decoded->document_guid==first_guid);
        CHECK(decoded->authored["Settings"]["name"].Scalar()=="Edited");
        REQUIRE(w.save_active(b,error,warning));
        REQUIRE_FALSE(doc->document_guid().empty());
        CHECK(doc->document_guid()!=first_guid);
        const auto second_guid=doc->document_guid(),second=f.read(b);
        CHECK(doc->id()==session_id);
        CHECK(f.read(a)==edited);
        REQUIRE(w.open(a,error));
        REQUIRE(w.size()==2);
        CHECK(w.active_document()->document_guid()==first_guid);
        REQUIRE(w.activate(session_id));
        CHECK(w.active_document()->document_guid()==second_guid);
        REQUIRE(w.save_active(plain,error,warning));
        CHECK(doc->document_guid().empty());
        CHECK(f.read(b)==second);
        CHECK(read_authored_realm_text(f.read(plain)).document.has_value());
        CHECK_FALSE(YAML::Load(f.read(plain))["SalixRealm"].IsDefined());
        CHECK(f.read(legacy)==original);
        CHECK(doc->id()==session_id);
    }

    // QA-006 teaching: Duplicate native binary document GUID and externally edited bytes are conflicts; no old authored changes may be overwritten or lost.
    TEST_CASE("Duplicate binary GUID and external edit cannot replace retained authored work") {
        WorkspaceFixture f;
        const auto source=f.realms/"A.realm",copy=f.realms/"Copied.rlm";
        std::string error,warning;
        const auto bytes=encode_native_realm_binary(YAML::Load(f.authored("Alpha")),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        f.write(source,*bytes);f.write(copy,*bytes);
        EditorRealmWorkspace w(f.root);
        REQUIRE(w.open(source,error));
        auto* doc=w.active_document();
        REQUIRE(doc);
        REQUIRE(w.open(source,error));
        CHECK(w.size()==1);
        CHECK_FALSE(w.open(copy,error));
        CHECK(error.find("already open")!=std::string::npos);
        CHECK(w.size()==1);
        CHECK(w.active_document()==doc);
        doc->set_name("Retained edit");
        f.write(source,*bytes+"\n");
        CHECK_FALSE(w.save_active({},error,warning));
        CHECK(doc->is_dirty());
        CHECK(doc->source_bytes()==*bytes);
        CHECK(f.read(source)==*bytes+"\n");
        CHECK(f.read(copy)==*bytes);
        REQUIRE(w.save_active(f.realms/"Recovery.realm",error,warning));
        CHECK(doc->document_guid()!="12345678-90ab-4cde-8123-456789abcdef");
        CHECK(f.read(source)==*bytes+"\n");
        CHECK_FALSE(doc->is_dirty());
    }

    // QA-006 teaching: Mixed Save All preserves the inactive binary document identity and first-saves a new native document without changing active selection.
    TEST_CASE("Mixed Save All preserves inactive binary identity and first-saves an unnamed native document") {
        WorkspaceFixture f;
        const auto a=f.realms/"A.realm",b=f.realms/"B.rlm";
        std::string error,warning;
        const auto original=encode_native_realm_binary(YAML::Load(f.authored("Alpha")),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(original.has_value());
        f.write(a,*original);
        EditorRealmWorkspace w(f.root);
        REQUIRE(w.open(a,error));
        auto* inactive=w.active_document();REQUIRE(inactive);
        inactive->set_name("Alpha changed");
        REQUIRE(w.create_new("Beta",error));
        auto* active=w.active_document();REQUIRE(active!=inactive);
        const auto reports=w.save_all({{active->id(),b}});
        REQUIRE(reports.size()==2);
        CHECK(reports[0].outcome==RealmSaveOutcome::Saved);
        CHECK(reports[1].outcome==RealmSaveOutcome::Saved);
        CHECK(w.active_document()==active);
        CHECK(inactive->document_guid()=="12345678-90ab-4cde-8123-456789abcdef");
        REQUIRE_FALSE(active->document_guid().empty());
        CHECK(active->document_guid()!=inactive->document_guid());
        CHECK_FALSE(inactive->is_dirty());CHECK_FALSE(active->is_dirty());
        CHECK(f.read(a)==inactive->source_bytes());CHECK(f.read(b)==active->source_bytes());
        CHECK(f.read(a)!=*original);
    }
}

TEST_SUITE("CRI078c3_LegacyRealmPreservation") {
    using namespace EditorCri;
    // QA-006 teaching: Ordinary Save of an existing legacy .realm authored YAML file must keep its plain YAML format instead of silently converting to native binary.
    TEST_CASE("Ordinary dirty Save keeps a legacy authored realm file as YAML") {
        WorkspaceFixture f;
        const auto source=f.write(f.realms/"Legacy.realm",f.authored("Alpha"));
        EditorRealmWorkspace w(f.root);
        std::string error,warning;
        REQUIRE(w.open(source,error));
        auto* doc=w.active_document();REQUIRE(doc);
        CHECK(doc->document_guid().empty());
        doc->set_name("Legacy edited");
        REQUIRE(w.save_active({},error,warning));
        CHECK(doc->document_guid().empty());
        CHECK_FALSE(has_native_realm_binary_magic(f.read(source)));
        const auto parsed=read_authored_realm_text(f.read(source));
        REQUIRE(parsed.document.has_value());
        CHECK(parsed.document->name=="Legacy edited");
        CHECK_FALSE(doc->is_dirty());
    }
}
