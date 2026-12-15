// QA-006: EditorRealmManager manipulates authored EntityArchetypes and hierarchy indexes, not the runtime RealmManager's live Entity allocation.
// TempRealm/EditorCri reflection fixtures create isolated YAML documents and deterministic IDs. RealmSnapshot defines the baseline for dirty checks; EditorContext events and preview Realm are optional borrowed integration dependencies.
// Hierarchy normalization deliberately prevents self/ancestry cycles; purge/copy operations must update both stored parent IDs and child lists without deleting unrelated records. The last native-file cases exercise strict YAML/binary inputs and no-replacement on load failure.
#include <Salix/management/RealmFormat.h>
// Tests for Editor/management/EditorRealmManager.
#ifndef IMGUI_DEFINE_MATH_OPERATORS
#define IMGUI_DEFINE_MATH_OPERATORS
#endif
#include "../fixtures/ArchetypeFixtures.h"
#include <Editor/management/EditorRealmManager.h>
#include <Editor/EditorContext.h>
#include <Salix/events/EventManager.h>
#include "../fixtures/RealmFixtures.h"
#include <Salix/ecs/Camera.h>
#include <iterator>

namespace {
namespace coverage_batch_001 {
namespace {
using namespace EditorCri;
void load_pair(EditorRealmManager& m, TempRealm& f) {
    m.load_realm_from_file(f.write("Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}]"));
}
}
TEST_SUITE("EditorCRI001_EditorRealmManager") {
    // QA-006 teaching: Default manager without context starts with empty authored hierarchy but no snapshot, so dirty state reflects an uninitialized baseline.
    TEST_CASE("CRI001 EditorRealmManager: default manager starts dirty with no snapshot") {
        EditorRealmManager m; CHECK(m.realm_is_empty()); CHECK(m.realm_map_is_empty()); CHECK(m.get_snapshot()==nullptr); CHECK(m.is_dirty());
    }

    // QA-006 teaching: A manager constructed with EditorContext has an empty clean snapshot ready for later edits.
    TEST_CASE("CRI001 EditorRealmManager: context constructor has empty clean snapshot") {
        EditorContext c; EditorRealmManager m(&c); REQUIRE(m.get_snapshot()); CHECK_FALSE(m.is_dirty()); CHECK(m.get_realm_size()==0);
    }

    // QA-006 teaching: Loading parent/child archetypes reconstructs one rooted hierarchy and establishes a clean baseline snapshot.
    TEST_CASE("CRI001 EditorRealmManager: load establishes hierarchy and clean snapshot") {
        TempRealm f; EditorRealmManager m; load_pair(m,f); REQUIRE(m.get_realm_size()==2); REQUIRE(m.get_hierarchy().size()==1); auto root=m.get_hierarchy()[0]; CHECK(root->entity_id==id(11)); REQUIRE(root->children.size()==1); CHECK(root->children[0]->entity_id==id(12)); CHECK_FALSE(m.is_dirty());
    }

    // QA-006 teaching: Const and mutable ID lookups resolve the same stored archetype and return null for unknown GUIDs.
    TEST_CASE("CRI001 EditorRealmManager: lookup works for const and mutable manager") {
        TempRealm f; EditorRealmManager m; load_pair(m,f); const auto& cm=m; REQUIRE(m.get_archetype(id(12))); CHECK(cm.get_archetype(id(12))==m.get_archetype(id(12))); CHECK(cm.get_archetype(id(99))==nullptr); CHECK(m.get_archetype(id(99))==nullptr);
    }

    // QA-006 teaching: Bulk archetype enumeration and name-based search reflect loaded authored data without creating live entities.
    TEST_CASE("CRI001 EditorRealmManager: all archetypes and name search reflect loaded data") {
        TempRealm f; EditorRealmManager m; load_pair(m,f); auto all=m.get_all_archetypes(); REQUIRE(all.size()==2); CHECK(all[0]->name=="Root"); CHECK(all[1]->name=="Child"); CHECK(m.does_entity_name_exist("Root")); CHECK_FALSE(m.does_entity_name_exist("root"));
    }

    // QA-006 teaching: Renaming an authored entity marks the manager dirty until its snapshot baseline is deliberately refreshed.
    TEST_CASE("CRI001 EditorRealmManager: rename makes dirty until snapshot refreshed") {
        TempRealm f; EditorRealmManager m; load_pair(m,f); REQUIRE(m.get_archetype(id(11))); m.get_archetype(id(11))->name="Renamed"; CHECK(m.is_dirty()); m.take_snapshot(); CHECK_FALSE(m.is_dirty());
    }

    // QA-006 teaching: clear removes realm objects, map indexes and hierarchy nodes while resetting snapshot state appropriately.
    TEST_CASE("CRI001 EditorRealmManager: clear resets realm map hierarchy and snapshot") {
        TempRealm f; EditorRealmManager m; load_pair(m,f); m.clear_realm(); CHECK(m.realm_is_empty()); CHECK(m.realm_map_is_empty()); CHECK(m.get_hierarchy().empty()); REQUIRE(m.get_snapshot()); CHECK_FALSE(m.is_dirty());
    }

    // QA-006 teaching: Purging a missing GUID must not delete existing authored entries or mutate hierarchy.
    TEST_CASE("CRI001 EditorRealmManager: missing entity purge does not alter existing realm") {
        TempRealm f; EditorRealmManager m; load_pair(m,f); m.purge_entity(id(99)); m.purge_entity_descendants(id(99)); CHECK(m.get_realm_size()==2); CHECK_FALSE(m.is_dirty());
    }

    // QA-006 teaching: Adding a root updates the indexed realm and queues the appropriate editor notification.
    TEST_CASE("CRI001 EditorRealmManager: root addition queues notification and updates lookup") {
        EventManager events; EditorContext c; c.event_manager=&events; EditorRealmManager m(&c); m.add_entity(entity(11,"Root")); REQUIRE(m.get_archetype(id(11))); CHECK(m.get_realm_size()==1); CHECK(m.is_dirty()); CHECK_FALSE(events.is_queue_empty());
    }

    // QA-006 teaching: Purging a root removes its entry and queues a notification rather than leaving stale selection/indexes.
    TEST_CASE("CRI001 EditorRealmManager: root purge updates lookup and queues notification") {
        EventManager events; EditorContext c; c.event_manager=&events; EditorRealmManager m(&c); m.add_entity(entity(11,"Root")); events.process_queue(); m.purge_entity(id(11)); CHECK(m.realm_is_empty()); CHECK(m.realm_map_is_empty()); CHECK(m.get_archetype(id(11))==nullptr); CHECK_FALSE(events.is_queue_empty());
    }
}
} // namespace coverage_batch_001
} // namespace

namespace {
namespace coverage_batch_003 {
namespace {
using namespace EditorCri;

}
TEST_SUITE("EditorCRI003_EditorRealmManager") {
    // QA-006 teaching: Adding a child after vector reallocations must still link by stable GUID instead of dangling archetype pointers.
    TEST_CASE("CRI003 EditorRealmManager: child addition remains valid through vector growth") {
        FamilyFixture f;f.root(11,"Root");for(uint64_t n=20;n<40;++n)f.child(n,11,"Child");REQUIRE(f.get(11));CHECK(f.get(11)->child_ids.size()==20);CHECK(f.manager.get_realm_size()==21);REQUIRE(f.manager.get_hierarchy().size()==1);CHECK(f.manager.get_hierarchy()[0]->children.size()==20);
    }

    // QA-006 teaching: Missing or invalid parent must reject child creation without leaving a dangling orphan archetype.
    TEST_CASE("CRI003 EditorRealmManager: missing or invalid parent rejected without inserting orphan") {
        FamilyFixture f;f.root(11,"Root");f.child(12,99,"Missing parent");f.child(13,0,"Invalid parent");CHECK(f.manager.get_realm_size()==1);CHECK(f.get(12)==nullptr);CHECK(f.get(13)==nullptr);
    }

    // QA-006 teaching: Reparenting updates old/new parents' child IDs and the child's stored parent atomically.
    TEST_CASE("CRI003 EditorRealmManager: reparent updates both parent child lists") {
        FamilyFixture f;f.family();f.manager.reparent_entity(id(12),id(14));REQUIRE(f.get(11));REQUIRE(f.get(14));CHECK(f.get(11)->child_ids.empty());REQUIRE(f.get(14)->child_ids.size()==1);CHECK(f.get(14)->child_ids[0]==id(12));CHECK(f.get(12)->parent_id==id(14));
    }

    // QA-006 teaching: Detaching a child restores it to root status without discarding descendants.
    TEST_CASE("CRI003 EditorRealmManager: release detaches child and preserves descendants") {
        FamilyFixture f;f.family();f.manager.release_from_parent(id(12));CHECK_FALSE(f.get(12)->parent_id.is_valid());CHECK(f.get(11)->child_ids.empty());CHECK(f.get(13)->parent_id==id(12));CHECK(f.manager.get_hierarchy().size()==3);
    }

    // QA-006 teaching: Purging a single parent removes that node but preserves its children as independent roots.
    TEST_CASE("CRI003 EditorRealmManager: purge single parent orphans children without deleting them") {
        FamilyFixture f;f.family();f.manager.purge_entity(id(12));CHECK(f.get(12)==nullptr);REQUIRE(f.get(13));CHECK_FALSE(f.get(13)->parent_id.is_valid());CHECK(f.get(11)->child_ids.empty());CHECK(f.manager.get_realm_size()==3);
    }

    // QA-006 teaching: Descendant purge finds parent relationships correctly even when YAML/entity storage order puts parent later.
    TEST_CASE("CRI003 EditorRealmManager: purge descendants preserves parent stored after child") {
        FamilyFixture f;auto child=entity(12,"Child");child.parent_id=id(11);f.manager.add_entity(child);f.root(11,"Root");f.root(14,"Other");REQUIRE(f.get(11));f.get(11)->child_ids={id(12)};f.manager.take_snapshot();f.manager.purge_entity_descendants(id(11));REQUIRE(f.get(11));CHECK(f.get(11)->child_ids.empty());CHECK(f.get(12)==nullptr);CHECK(f.get(14)!=nullptr);CHECK(f.manager.get_realm_size()==2);
    }

    // QA-006 teaching: Purging one family removes exactly its selected subtree, not unrelated authored roots.
    TEST_CASE("CRI003 EditorRealmManager: family purge removes only selected subtree") {
        FamilyFixture f;f.family();f.manager.purge_entity_and_family(id(12));CHECK(f.get(12)==nullptr);CHECK(f.get(13)==nullptr);REQUIRE(f.get(11));CHECK(f.get(11)->child_ids.empty());CHECK(f.get(14)!=nullptr);
    }

    // QA-006 teaching: Bloodline purge has wider ancestry/sibling scope by design, while independent roots must survive.
    TEST_CASE("CRI003 EditorRealmManager: bloodline purge removes ancestors and siblings but unrelated root survives") {
        FamilyFixture f;f.family();f.manager.purge_entity_bloodline(id(13));CHECK(f.get(11)==nullptr);CHECK(f.get(12)==nullptr);CHECK(f.get(13)==nullptr);REQUIRE(f.get(14));CHECK(f.manager.get_realm_size()==1);
    }

    // QA-006 teaching: Component add, duplicate and purge update the entity's actual archetype list and GUID ownership.
    TEST_CASE("CRI003 EditorRealmManager: element add duplicate and purge update actual archetype membership") {
        FamilyFixture f;f.root(11,"Root");f.manager.add_element_to_entity(id(11),element("Transform",201,"{name: Transform}"));REQUIRE(f.get(11)->elements.size()==1);f.manager.duplicate_element(id(11),id(201));REQUIRE(f.get(11)->elements.size()==2);auto copied=f.get(11)->elements[1].id;CHECK(copied!=id(201));f.manager.purge_element(id(11),copied);REQUIRE(f.get(11)->elements.size()==1);CHECK(f.get(11)->elements[0].id==id(201));
    }

    // QA-006 teaching: Preview synchronization selects authored camera when valid and clears a prior invalid/stale selection.
    TEST_CASE("CRI003 EditorRealmManager: preview rebuild selects authored camera and clears stale selection") {
        FamilyFixture f;f.root(11,"Root");f.manager.add_element_to_entity(id(11),element("Camera",201,"{name: Camera, active: true}"));f.manager.sync_preview_realm();auto& ctx=f.services.ctx;REQUIRE(ctx.main_camera);CHECK(ctx.preview_realm->get_main_camera_entity_id()==id(11));CHECK(ctx.main_camera->get_is_active());f.get(11)->elements[0].data["active"]=false;f.manager.sync_preview_realm();CHECK(ctx.main_camera==nullptr);CHECK_FALSE(ctx.preview_realm->get_main_camera_entity_id().is_valid());
    }
}
} // namespace coverage_batch_003
} // namespace



TEST_SUITE("EditorCRI006_EditorRealmManager") {
    using namespace EditorCri;
    // QA-006 teaching: Validation of unchanged authored hierarchy must agree with snapshot and diagnostic hierarchy traversal.
    TEST_CASE("CRI006 EditorRealmManager: validate clean realm and dump hierarchy") {
        FamilyFixture f; f.family(); f.manager.add_element_to_entity(id(13),element("Transform",201)); f.manager.take_snapshot(); CoutCapture out; f.manager.validate_realm(); f.manager.print_hierarchy(); CHECK(out.str().find("Realm Snapshot is valid")!=std::string::npos); CHECK(out.str().find("13 - Grandchild")!=std::string::npos); CHECK(out.str().find("Transform")!=std::string::npos);
    }

    // QA-006 teaching: Editing a loaded realm must make validation reflect the changed authored values without discarding the model.
    TEST_CASE("CRI006 EditorRealmManager: validate modified realm retains authored data") {
        FamilyFixture f; f.family(); f.get(11)->name="Edited"; f.manager.validate_realm(); CHECK(f.manager.is_dirty()); CHECK(f.get(11)->name=="Edited");
    }

    // QA-006 teaching: Copying an entity creates a newly identified, detached root rather than pointing to original parent.
    TEST_CASE("CRI006 EditorRealmManager: single copy inserts detached root") {
        FamilyFixture f; f.family(); f.manager.duplicate_entity(id(12)); REQUIRE(f.manager.get_realm_size()==5); const auto& copy=f.manager.get_realm().back(); CHECK(copy.name=="Child (Copy)"); CHECK_FALSE(copy.parent_id.is_valid()); CHECK(copy.child_ids.empty()); CHECK(copy.id!=id(12));
    }

    // QA-006 teaching: Sibling copy joins the original parent but has independent entity/component GUIDs.
    TEST_CASE("CRI006 EditorRealmManager: sibling copy attaches to original parent") {
        FamilyFixture f; f.family(); f.manager.duplicate_entity_as_sibling(id(12)); REQUIRE(f.manager.get_realm_size()==5); const auto& copy=f.manager.get_realm().back(); CHECK(copy.parent_id==id(11)); REQUIRE(f.get(11)->child_ids.size()==2); CHECK(f.get(11)->child_ids.back()==copy.id);
    }

    // QA-006 teaching: A root's sibling duplicate must remain a root with no fabricated parent.
    TEST_CASE("CRI006 EditorRealmManager: root sibling copy stays root") {
        FamilyFixture f; f.family(); f.manager.duplicate_entity_as_sibling(id(14)); REQUIRE(f.manager.get_realm_size()==5); CHECK_FALSE(f.manager.get_realm().back().parent_id.is_valid()); CHECK(f.manager.get_hierarchy().size()==3);
    }

    // QA-006 teaching: Family copy recursively reproduces descendants and rewires all relationships to duplicate IDs.
    TEST_CASE("CRI006 EditorRealmManager: family copy inserts all descendants") {
        FamilyFixture f; f.family(); f.manager.duplicate_entity_with_children(id(11)); const auto& all=f.manager.get_realm(); REQUIRE(all.size()==7); CHECK(all[5].parent_id==all[4].id); CHECK(all[6].parent_id==all[5].id); CHECK_FALSE(all[4].parent_id.is_valid());
    }

    // QA-006 teaching: A sibling-family copy preserves its intended external parent while rewriting internal copied descendants.
    TEST_CASE("CRI006 EditorRealmManager: sibling family copy links external parent") {
        FamilyFixture f; f.family(); f.manager.duplicate_family_as_sibling(id(12)); const auto& all=f.manager.get_realm(); REQUIRE(all.size()==6); CHECK(all[4].parent_id==id(11)); CHECK(all[5].parent_id==all[4].id); REQUIRE(f.get(11)->child_ids.size()==2); CHECK(f.get(11)->child_ids.back()==all[4].id);
    }

    // QA-006 teaching: Copy requests for nonexistent source GUIDs must not append empty archetypes.
    TEST_CASE("CRI006 EditorRealmManager: missing source IDs do not append copies") {
        FamilyFixture f; f.family(); f.manager.duplicate_entity(id(99)); f.manager.duplicate_entity_as_sibling(id(99)); f.manager.duplicate_entity_with_children(id(99)); f.manager.duplicate_family_as_sibling(id(99)); CHECK(f.manager.get_realm_size()==4);
    }

    // QA-006 teaching: Removing a just-added unsaved element restores snapshot equivalence when no other authored value differs.
    TEST_CASE("CRI006 EditorRealmManager: purging newly added element restores snapshot state") {
        FamilyFixture f; f.family(); auto e=element("Transform",201); e.owner_id=id(11); f.manager.add_element_to_entity(id(11),e); CHECK(f.manager.is_dirty()); f.manager.purge_element(id(11),e.id); CHECK_FALSE(f.manager.is_dirty()); CHECK(f.get(11)->state==ArchetypeState::UnModified);
    }

    // QA-006 teaching: Preview sync without an initialized preview Realm is a safe no-op, not an implicit Realm creation.
    TEST_CASE("CRI006 EditorRealmManager: preview sync without preview realm is a no-op") {
        FamilyFixture f; f.family(); f.services.ctx.preview_realm.reset(); f.manager.sync_preview_realm(); CHECK(f.services.ctx.preview_realm==nullptr); CHECK(f.manager.get_realm_size()==4);
    }
}



TEST_SUITE("EditorCRI009_EditorRealmManager") {
    using namespace EditorCri;
    // QA-006 teaching: Invalid starting ancestor GUID must stop traversal without marking the model dirty.
    TEST_CASE("CRI009 EditorRealmManager: invalid starting ancestor ID does not dirty model") {
        FamilyFixture f; f.family(); f.manager.update_ancestor_states(SimpleGuid::invalid()); CHECK_FALSE(f.manager.is_dirty());
    }

    // QA-006 teaching: Unknown ancestor ID leaves existing hierarchy links intact.
    TEST_CASE("CRI009 EditorRealmManager: unknown starting ancestor ID leaves hierarchy intact") {
        FamilyFixture f; f.family(); f.manager.update_ancestor_states(id(99)); CHECK(f.manager.get_realm_size()==4); CHECK_FALSE(f.manager.is_dirty());
    }

    // QA-006 teaching: A broken ancestor reference terminates safely instead of dereferencing an absent parent.
    TEST_CASE("CRI009 EditorRealmManager: missing ancestor reference terminates traversal safely") {
        FamilyFixture f; f.family(); f.get(12)->parent_id=id(99); f.manager.update_ancestor_states(id(12)); CHECK(f.get(12)->parent_id==id(99)); CHECK(f.get(11)!=nullptr);
    }

    // QA-006 teaching: Reparenting to the same parent must not insert duplicate child ID entries.
    TEST_CASE("CRI009 EditorRealmManager: same parent reparent cannot duplicate child entries") {
        FamilyFixture f; f.family(); f.manager.reparent_entity(id(12),id(11)); REQUIRE(f.get(11)->child_ids.size()==1); CHECK(f.get(11)->child_ids[0]==id(12)); CHECK_FALSE(f.manager.is_dirty());
    }

    // QA-006 teaching: Unknown child reparent cannot silently change number of roots.
    TEST_CASE("CRI009 EditorRealmManager: missing child reparent does not alter root count") {
        FamilyFixture f; f.family(); f.manager.reparent_entity(id(99),id(11)); CHECK(f.manager.get_hierarchy().size()==2); CHECK_FALSE(f.manager.is_dirty());
    }

    // QA-006 teaching: Missing target parent is rejected at authored model boundary before any link mutation.
    TEST_CASE("CRI009 EditorRealmManager: missing target rejected by model boundary") {
        FamilyFixture f; f.family(); f.manager.reparent_entity(id(12),id(99)); CHECK(f.get(12)->parent_id==id(11)); CHECK_FALSE(f.manager.is_dirty());
    }

    // QA-006 teaching: An entity cannot become its own parent because that would introduce an immediate cycle.
    TEST_CASE("CRI009 EditorRealmManager: self parenting rejected by model boundary") {
        FamilyFixture f; f.family(); f.manager.reparent_entity(id(11),id(11)); CHECK_FALSE(f.get(11)->parent_id.is_valid()); CHECK_FALSE(f.manager.is_dirty());
    }

    // QA-006 teaching: Reparenting parent under child is rejected to avoid a direct two-node cycle.
    TEST_CASE("CRI009 EditorRealmManager: direct cycle rejected by model boundary") {
        FamilyFixture f; f.family(); f.manager.reparent_entity(id(11),id(12)); CHECK_FALSE(f.get(11)->parent_id.is_valid()); CHECK(f.get(12)->parent_id==id(11));
    }

    // QA-006 teaching: Moving a parent under a deeper descendant must be rejected before building a transitive cycle.
    TEST_CASE("CRI009 EditorRealmManager: transitive cycle rejected by model boundary") {
        FamilyFixture f; f.family(); f.manager.reparent_entity(id(11),id(13)); CHECK_FALSE(f.get(11)->parent_id.is_valid()); CHECK(f.get(13)->parent_id==id(12)); CHECK_FALSE(f.manager.is_dirty());
    }

    // QA-006 teaching: A valid subtree reparent preserves descendants' own parent IDs while changing only the moved root relationship.
    TEST_CASE("CRI009 EditorRealmManager: valid reparent moves subtree without changing descendant parent") {
        FamilyFixture f; f.family(); f.manager.reparent_entity(id(12),id(14)); CHECK(f.get(12)->parent_id==id(14)); CHECK(f.get(13)->parent_id==id(12)); CHECK(f.get(11)->child_ids.empty()); REQUIRE(f.get(14)->child_ids.size()==1); CHECK(f.get(14)->child_ids[0]==id(12));
    }
}

TEST_SUITE("EditorCRI015_EditorRealmManager") {
    using namespace EditorCri;

    // QA-006 teaching: Loading an authored parent and child reconciles both parent_id and child_ids before snapshot freezing.
    TEST_CASE("CRI015 EditorRealmManager: loaded parent and child links agree before snapshot") {
        TempRealm f;
        EditorRealmManager m;
        m.load_realm_from_file(f.write("Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}, {name: Grandchild, id: 13, parent: 12}]"));
        const auto* root = m.get_archetype(id(11));
        const auto* child = m.get_archetype(id(12));
        const auto* grandchild = m.get_archetype(id(13));
        REQUIRE(root);
        REQUIRE(child);
        REQUIRE(grandchild);
        REQUIRE(root->child_ids.size() == 1);
        CHECK(root->child_ids[0] == child->id);
        CHECK(child->parent_id == root->id);
        REQUIRE(child->child_ids.size() == 1);
        CHECK(child->child_ids[0] == grandchild->id);
        CHECK(grandchild->parent_id == child->id);
        CHECK(grandchild->child_ids.empty());
        REQUIRE(m.get_snapshot());
        CHECK_FALSE(m.is_dirty());
    }

    // QA-006 teaching: Out-of-order YAML entity declarations must preserve sibling membership and authored child order.
    TEST_CASE("CRI015 EditorRealmManager: out of order YAML preserves sibling membership and order") {
        TempRealm f;
        EditorRealmManager m;
        m.load_realm_from_file(f.write("Entities: [{name: First, id: 14, parent: 11}, {name: Second, id: 12, parent: 11}, {name: Root, id: 11}, {name: Other, id: 15}]"));
        const auto* root = m.get_archetype(id(11));
        REQUIRE(root);
        REQUIRE(root->child_ids.size() == 2);
        CHECK(root->child_ids[0] == id(14));
        CHECK(root->child_ids[1] == id(12));
        REQUIRE(m.get_archetype(id(15)));
        CHECK(m.get_archetype(id(15))->child_ids.empty());
        REQUIRE(m.get_hierarchy().size() == 2);
        REQUIRE(m.get_hierarchy()[0]->children.size() == 2);
        CHECK(m.get_hierarchy()[0]->children[0]->entity_id == root->child_ids[0]);
        CHECK(m.get_hierarchy()[0]->children[1]->entity_id == root->child_ids[1]);
    }

    // QA-006 teaching: Reloading must replace derived child-links instead of accumulating duplicates from previous parsed data.
    TEST_CASE("CRI015 EditorRealmManager: reloading replaces child links without accumulation") {
        TempRealm f;
        EditorRealmManager m;
        const auto file = f.write("Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}]");
        m.load_realm_from_file(file);
        m.load_realm_from_file(file);
        REQUIRE(m.get_archetype(id(11)));
        REQUIRE(m.get_archetype(id(11))->child_ids.size() == 1);
        CHECK(m.get_archetype(id(11))->child_ids[0] == id(12));
        m.load_realm_from_file(f.write("Entities: [{name: Root, id: 11}, {name: Replacement, id: 13, parent: 11}]"));
        REQUIRE(m.get_archetype(id(11)));
        REQUIRE(m.get_archetype(id(11))->child_ids.size() == 1);
        CHECK(m.get_archetype(id(11))->child_ids[0] == id(13));
        CHECK(m.get_archetype(id(12)) == nullptr);
        CHECK_FALSE(m.is_dirty());
    }

    // QA-006 teaching: Rejected duplicate IDs and missing parents cannot create ghost child links in the normalized hierarchy.
    TEST_CASE("CRI015 EditorRealmManager: rejected duplicate and missing parent do not create child links") {
        TempRealm f;
        EditorRealmManager m;
        m.load_realm_from_file(f.write("Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}, {name: Duplicate, id: 12, parent: 11}, {name: Orphan, id: 13, parent: 99}, {name: Self, id: 14, parent: 14}]"));
        REQUIRE(m.get_realm_size() == 4);
        REQUIRE(m.get_archetype(id(11)));
        REQUIRE(m.get_archetype(id(11))->child_ids.size() == 1);
        CHECK(m.get_archetype(id(11))->child_ids[0] == id(12));
        REQUIRE(m.get_archetype(id(13)));
        CHECK(m.get_archetype(id(13))->parent_id == id(99));
        CHECK(m.get_archetype(id(13))->child_ids.empty());
        REQUIRE(m.get_archetype(id(14)));
        CHECK_FALSE(m.get_archetype(id(14))->parent_id.is_valid());
        CHECK(m.get_archetype(id(14))->child_ids.empty());
        CHECK(m.get_archetype(id(99)) == nullptr);
        CHECK_FALSE(m.is_dirty());
    }

    // QA-006 teaching: Loaded descendants can be purged after normalization without manual repair of link lists.
    TEST_CASE("CRI015 EditorRealmManager: loaded descendants can be purged without manual link repair") {
        TempRealm f;
        EventManager events;
        EditorContext c;
        c.event_manager = &events;
        EditorRealmManager m(&c);
        m.load_realm_from_file(f.write("Entities: [{name: Root, id: 11}, {name: Child, id: 12, parent: 11}, {name: Grandchild, id: 13, parent: 12}, {name: Other, id: 14}]"));
        m.purge_entity_descendants(id(11));
        CHECK(m.get_realm_size() == 2);
        REQUIRE(m.get_archetype(id(11)));
        CHECK(m.get_archetype(id(11))->child_ids.empty());
        CHECK(m.get_archetype(id(12)) == nullptr);
        CHECK(m.get_archetype(id(13)) == nullptr);
        CHECK(m.get_archetype(id(14)) != nullptr);
        CHECK(m.is_dirty());
        CHECK_FALSE(events.is_queue_empty());
    }
}

namespace {
using namespace EditorCri;
struct LoadedHierarchyFixture {
    TempRealm file;
    EventManager events;
    EditorContext context;
    EditorRealmManager manager;
    LoadedHierarchyFixture(): manager(&context) { context.event_manager = &events; }
    void load(const char* yaml) { manager.load_realm_from_file(file.write(yaml)); }
    EntityArchetype* get(uint64_t n) {
        auto* record = manager.get_archetype(id(n));
        REQUIRE(record);
        return record;
    }
    void root(uint64_t n) { CHECK_FALSE(get(n)->parent_id.is_valid()); }
    void child(uint64_t n, uint64_t parent) { CHECK(get(n)->parent_id == id(parent)); }
};
}
TEST_SUITE("EditorCRI016_EditorRealmManager") {
    using namespace EditorCri;
    // QA-006 teaching: Two-entity parent cycle must be normalized into valid root records without losing either authored entity.
    TEST_CASE("CRI016 EditorRealmManager: two entity cycle preserves both records as roots") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: A, id: 11, parent: 12}, {name: B, id: 12, parent: 11}]");
        REQUIRE(f.manager.get_realm_size() == 2);
        f.root(11); f.root(12);
        CHECK(f.get(11)->child_ids.empty());
        CHECK(f.get(12)->child_ids.empty());
        REQUIRE(f.manager.get_hierarchy().size() == 2);
        CHECK(f.manager.get_hierarchy()[0]->entity_id == id(11));
        CHECK(f.manager.get_hierarchy()[1]->entity_id == id(12));
    }

    // QA-006 teaching: A longer cycle must retain entity/component metadata even as invalid cycle edges are broken.
    TEST_CASE("CRI016 EditorRealmManager: longer cycle preserves entity and component metadata") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: A, id: 11, parent: 12, elements: {Transform: {id: 21}}}, {name: B, id: 12, parent: 13}, {name: C, id: 13, parent: 11}]");
        f.root(11); f.root(12); f.root(13);
        CHECK(f.get(11)->name == "A");
        REQUIRE(f.get(11)->elements.size() == 1);
        CHECK(f.get(11)->elements[0].id == id(21));
        CHECK(f.manager.get_hierarchy().size() == 3);
    }

    // QA-006 teaching: An acyclic tail leading into a cycle keeps its valid parent reference where possible.
    TEST_CASE("CRI016 EditorRealmManager: tail leading into cycle retains its valid parent") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: Tail, id: 13, parent: 11}, {name: A, id: 11, parent: 12}, {name: B, id: 12, parent: 11}]");
        f.child(13, 11); f.root(11); f.root(12);
        REQUIRE(f.get(11)->child_ids.size() == 1);
        CHECK(f.get(11)->child_ids[0] == id(13));
        CHECK(f.get(12)->child_ids.empty());
        CHECK(f.manager.get_hierarchy().size() == 2);
    }

    // QA-006 teaching: Independent valid descendant chain must survive repair of a separate cyclic component.
    TEST_CASE("CRI016 EditorRealmManager: independent descendant chain survives cycle repair") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: A, id: 11, parent: 12}, {name: B, id: 12, parent: 11}, {name: Root, id: 14}, {name: Child, id: 15, parent: 14}, {name: Grandchild, id: 16, parent: 15}]");
        f.root(11); f.root(12); f.root(14);
        f.child(15, 14); f.child(16, 15);
        REQUIRE(f.get(14)->child_ids.size() == 1);
        CHECK(f.get(14)->child_ids[0] == id(15));
        REQUIRE(f.get(15)->child_ids.size() == 1);
        CHECK(f.get(15)->child_ids[0] == id(16));
        CHECK(f.manager.get_hierarchy().size() == 3);
    }

    // QA-006 teaching: Multiple disjoint cycles are normalized independently, without deleting unrelated subgraphs.
    TEST_CASE("CRI016 EditorRealmManager: disjoint cycles normalize independently") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: A, id: 11, parent: 12}, {name: C, id: 13, parent: 14}, {name: B, id: 12, parent: 11}, {name: D, id: 14, parent: 13}]");
        for (uint64_t n : {11, 12, 13, 14}) {
            f.root(n);
            CHECK(f.get(n)->child_ids.empty());
        }
        CHECK(f.manager.get_hierarchy().size() == 4);
    }

    // QA-006 teaching: Changing YAML record order must not arbitrarily change which cyclic edges get removed.
    TEST_CASE("CRI016 EditorRealmManager: reversing YAML order does not choose a different cycle root policy") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: B, id: 12, parent: 11}, {name: A, id: 11, parent: 12}, {name: Child, id: 13, parent: 12}]");
        f.root(11); f.root(12); f.child(13, 12);
        REQUIRE(f.get(12)->child_ids.size() == 1);
        CHECK(f.get(12)->child_ids[0] == id(13));
        CHECK(f.get(11)->child_ids.empty());
    }

    // QA-006 teaching: A missing-parent orphan reference remains distinct from cycle repair and is not silently rewritten by unrelated normalization.
    TEST_CASE("CRI016 EditorRealmManager: orphan reference remains unchanged beside a malformed cycle") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: A, id: 11, parent: 12}, {name: B, id: 12, parent: 11}, {name: Orphan, id: 13, parent: 99}, {name: Child, id: 14, parent: 13}]");
        f.root(11); f.root(12); f.child(13, 99); f.child(14, 13);
        REQUIRE(f.get(13)->child_ids.size() == 1);
        CHECK(f.get(13)->child_ids[0] == id(14));
        CHECK(f.manager.get_archetype(id(99)) == nullptr);
    }

    // QA-006 teaching: Clean snapshot must describe the normalized in-memory authored hierarchy, not uncorrected cyclic YAML pointers.
    TEST_CASE("CRI016 EditorRealmManager: clean snapshot describes normalized in-memory hierarchy") {
        LoadedHierarchyFixture f;
        const char* yaml = "Entities: [{name: A, id: 11, parent: 12}, {name: B, id: 12, parent: 11}]";
        f.load(yaml);
        REQUIRE(f.manager.get_snapshot());
        CHECK_FALSE(f.manager.is_dirty());
        std::ifstream original(f.file.path());
        std::string contents((std::istreambuf_iterator<char>(original)), std::istreambuf_iterator<char>());
        CHECK(contents == yaml);
    }

    // QA-006 teaching: Post-repair descendant purge must not accidentally delete a former cycle peer unrelated to selected family.
    TEST_CASE("CRI016 EditorRealmManager: normalized cycle permits descendant purge without deleting former peer") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: A, id: 11, parent: 12}, {name: B, id: 12, parent: 11}, {name: Child, id: 13, parent: 11}]");
        f.manager.purge_entity_descendants(id(11));
        CHECK(f.manager.get_realm_size() == 2);
        CHECK(f.manager.get_archetype(id(13)) == nullptr);
        f.root(11); f.root(12);
        CHECK(f.get(11)->child_ids.empty());
        CHECK(f.manager.is_dirty());
    }

    // QA-006 teaching: A later valid reload replaces temporary normalized cycle with the intended clean authored structure.
    TEST_CASE("CRI016 EditorRealmManager: subsequent valid reload restores intended hierarchy") {
        LoadedHierarchyFixture f;
        f.load("Entities: [{name: A, id: 11, parent: 12}, {name: B, id: 12, parent: 11}]");
        f.load("Entities: [{name: A, id: 11}, {name: B, id: 12, parent: 11}]");
        f.root(11); f.child(12, 11);
        REQUIRE(f.get(11)->child_ids.size() == 1);
        CHECK(f.get(11)->child_ids[0] == id(12));
        CHECK(f.manager.get_hierarchy().size() == 1);
        CHECK_FALSE(f.manager.is_dirty());
    }
}

TEST_SUITE("CRI078c2_EditorRealmManager") {
    using namespace EditorCri;
    // QA-006 teaching: Strict native YAML Realm load reconstructs normalized parent-child relations once; malformed reload must retain previous manager model.
    TEST_CASE("Native manager load reconstructs hierarchy once and failed strict load retains the model") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto path=fs::path(temp.path()).parent_path()/"Native.realmy";
        std::string error;
        const auto bytes=encode_native_realm_yaml(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Test}\nEntities: [{name: Child, id: 12, parent: 11}, {name: Root, id: 11}]\n"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out(path,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        EditorRealmManager manager;
        manager.load_realm_from_file(path.string());
        REQUIRE(manager.get_realm_size()==2);
        auto* root=manager.get_archetype(id(11));
        REQUIRE(root);
        REQUIRE(root->child_ids.size()==1);
        CHECK(root->child_ids[0]==id(12));
        REQUIRE(manager.get_hierarchy().size()==1);
        REQUIRE(manager.get_hierarchy()[0]->children.size()==1);
        const auto* snapshot=manager.get_snapshot();
        {std::ofstream out(path,std::ios::binary|std::ios::trunc);out<<"Entities: []\n";}
        manager.load_realm_from_file(path.string());
        CHECK(manager.get_realm_size()==2);
        CHECK(manager.get_archetype(id(11))==root);
        CHECK(manager.get_snapshot()==snapshot);
    }
}

TEST_SUITE("CRI078c3_EditorRealmManager") {
    using namespace EditorCri;
    // QA-006 teaching: Strict native binary Realm load has the same transactional/no-replace behavior while preserving authored identity.
    TEST_CASE("Binary manager load reconstructs hierarchy once and failed strict load retains the model") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto path=fs::path(temp.path()).parent_path()/"Binary.realm";
        std::string error;
        const auto bytes=encode_native_realm_binary(YAML::Load(
            "RealmFileVersion: 1.0\nSettings: {name: Test}\nEntities: [{name: Child, id: 12, parent: 11}, {name: Root, id: 11}]\n"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out(path,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        EditorRealmManager manager;
        manager.load_realm_from_file(path.string());
        REQUIRE(manager.get_realm_size()==2);
        auto* root=manager.get_archetype(id(11));
        REQUIRE(root);
        REQUIRE(root->child_ids.size()==1);
        CHECK(root->child_ids[0]==id(12));
        REQUIRE(manager.get_hierarchy().size()==1);
        REQUIRE(manager.get_hierarchy()[0]->children.size()==1);
        const auto* snapshot=manager.get_snapshot();
        {std::ofstream out(path,std::ios::binary|std::ios::trunc);out<<*bytes<<"x";}
        manager.load_realm_from_file(path.string());
        CHECK(manager.get_realm_size()==2);
        CHECK(manager.get_archetype(id(11))==root);
        CHECK(manager.get_snapshot()==snapshot);
    }
}
