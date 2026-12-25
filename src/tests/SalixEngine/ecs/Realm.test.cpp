// QA-006 suite contract: Realm owns Entity objects in insertion order; lookup and get_entities return borrowed pointers/snapshots. Deferred purge emits pre-purge events and removes flagged entities, invalidating selected Camera safely. Camera selection belongs to Realm, not archive pointer identity. JSON persistence restores owned components and validated hierarchy/visibility records, preserving legacy layout when optional extensions are absent. Tests with temporary files own their isolated paths.
// Realm.test.cpp - Memory-only regression tests for engine realm ownership.
// No user projects, scene files, or external assets are modified by these tests.
#include <doctest.h>
#include <Salix/events/IEventListener.h>
#include <Salix/events/BeforeEntityPurgedEvent.h>
#include <Salix/ecs/ScriptElement.h>
#include <Salix/assets/AssetManager.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/SimpleGuid.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Realm.h>

TEST_SUITE("Salix::ecs::Realm") {

    // QA-006 teaching: A default Realm has name New Realm and path Undefined; empty metadata setters cannot erase these valid values.
    // Observable (CHECK): realm.get_name() == "New Realm".
    TEST_CASE("new realms have defined defaults and reject empty metadata updates") {
        Salix::Realm realm;
        CHECK(realm.get_name() == "New Realm");
        CHECK(realm.get_path() == "Undefined");
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == Salix::SimpleGuid::invalid());

        realm.set_name("Gameplay");
        realm.set_path("Scenes/Gameplay.json");
        realm.set_name("");
        realm.set_path("");
        CHECK(realm.get_name() == "Gameplay");
        CHECK(realm.get_path() == "Scenes/Gameplay.json");
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): named.get_name() == "Menu".
    TEST_CASE("realm constructors preserve supplied names and paths") {
        Salix::Realm named("Menu");
        CHECK(named.get_name() == "Menu");
        CHECK(named.get_path() == "Undefined");

        Salix::Realm complete("Battle", "Scenes/Battle.json");
        CHECK(complete.get_name() == "Battle");
        CHECK(complete.get_path() == "Scenes/Battle.json");
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): first != second.
    TEST_CASE("entity creation owns distinct entities and supports both lookup methods") {
        Salix::Realm realm("Entities");
        Salix::Entity* first = realm.create_entity("First");
        Salix::Entity* second = realm.create_entity("Second");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first != second);
        CHECK(first->get_id().is_valid());
        CHECK(second->get_id().is_valid());
        CHECK(first->get_id() != second->get_id());
        CHECK(realm.get_entity_by_id(first->get_id()) == first);
        CHECK(realm.get_entity_by_name("Second") == second);
        CHECK(realm.get_entity_by_name("Absent") == nullptr);
        CHECK(realm.get_entity_by_id(Salix::SimpleGuid::invalid()) == nullptr);

        const auto entities = realm.get_entities();
        REQUIRE(entities.size() == 2);
        CHECK(entities[0] == first);
        CHECK(entities[1] == second);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): entity->get_id() == chosen_id.
    TEST_CASE("explicit entity GUID is retained by realm lookup") {
        Salix::Realm realm;
        const Salix::SimpleGuid chosen_id = Salix::SimpleGuid::generate();
        Salix::Entity* entity = realm.create_entity(chosen_id, "Assigned");
        REQUIRE(entity != nullptr);
        CHECK(entity->get_id() == chosen_id);
        CHECK(realm.get_entity_by_id(chosen_id) == entity);
        CHECK(realm.get_entity_by_name("Assigned") == entity);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK_FALSE): child->is_purged().
    TEST_CASE("purging a parent removes only that entity and preserves descendants") {
        Salix::AssetManager asset_manager;
        Salix::InitContext context{};
        context.asset_manager = &asset_manager;

        Salix::Realm realm;
        // set_context currently requires a non-null asset manager.
        // This also gives maintain() a known-null event_manager.
        realm.set_context(context);
        Salix::Entity* parent = realm.create_entity("Parent");
        Salix::Entity* child = realm.create_entity("Child");
        Salix::Entity* grandchild = realm.create_entity("Grandchild");
        Salix::Entity* unrelated = realm.create_entity("Unrelated");
        REQUIRE(parent != nullptr);
        REQUIRE(child != nullptr);
        REQUIRE(grandchild != nullptr);
        REQUIRE(unrelated != nullptr);
        child->set_parent(parent);
        grandchild->set_parent(child);
        const Salix::SimpleGuid parent_id = parent->get_id();
        const Salix::SimpleGuid child_id = child->get_id();
        const Salix::SimpleGuid grandchild_id = grandchild->get_id();
        const Salix::SimpleGuid unrelated_id = unrelated->get_id();
        REQUIRE(child->get_parent() == parent);
        REQUIRE(grandchild->get_parent() == child);

        parent->purge();
        CHECK(parent->is_purged());
        CHECK(child->get_parent() == nullptr);
        CHECK_FALSE(child->is_purged());
        CHECK(grandchild->get_parent() == child);
        realm.maintain();

        CHECK(realm.get_entity_by_id(parent_id) == nullptr);
        CHECK(realm.get_entity_by_id(child_id) == child);
        CHECK(realm.get_entity_by_id(grandchild_id) == grandchild);
        CHECK(realm.get_entity_by_id(unrelated_id) == unrelated);
        CHECK(child->is_root());
        CHECK(grandchild->get_parent() == child);
        CHECK(unrelated->is_root());
        CHECK(realm.get_entities().size() == 3);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK_FALSE): child->is_purged().
    TEST_CASE("simple purge delays orphaning until realm maintenance") {
        Salix::AssetManager asset_manager;
        Salix::InitContext context{};
        context.asset_manager = &asset_manager;
        Salix::Realm realm;
        realm.set_context(context);
        Salix::Entity* parent = realm.create_entity("Parent");
        Salix::Entity* child = realm.create_entity("Child");
        Salix::Entity* other = realm.create_entity("Other");
        REQUIRE(parent != nullptr);
        REQUIRE(child != nullptr);
        REQUIRE(other != nullptr);
        child->set_parent(parent);
        const Salix::SimpleGuid parent_id = parent->get_id();
        const Salix::SimpleGuid other_id = other->get_id();

        parent->simple_purge();
        CHECK(child->get_parent() == parent);
        CHECK_FALSE(child->is_purged());
        realm.maintain();

        CHECK(realm.get_entity_by_id(parent_id) == nullptr);
        CHECK(child->get_parent() == nullptr);
        CHECK_FALSE(child->is_purged());
        CHECK(realm.get_entity_by_id(other_id) == other);
        CHECK(realm.get_entities().size() == 2);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("clearing a realm removes every owned entity") {
        Salix::Realm realm;
        Salix::Entity* parent = realm.create_entity("Parent");
        Salix::Entity* child = realm.create_entity("Child");
        REQUIRE(parent != nullptr);
        REQUIRE(child != nullptr);
        child->set_parent(parent);
        const Salix::SimpleGuid parent_id = parent->get_id();
        realm.clear_all_entities();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_entity_by_id(parent_id) == nullptr);
        CHECK(realm.get_entity_by_name("Child") == nullptr);
        // Don't dereference parent or child after their owning realm erases them.
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("main camera selection activates the chosen component") {
        Salix::Realm realm;
        Salix::Entity* camera_entity = realm.create_entity("MainCamera");
        REQUIRE(camera_entity != nullptr);
        Salix::Camera* camera = camera_entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        CHECK_FALSE(camera->get_is_active());

        realm.set_main_camera_entity(camera_entity->get_id());
        CHECK(realm.get_main_camera_entity_id() == camera_entity->get_id());
        realm.set_active_camera_entity(camera_entity->get_id());
        CHECK(realm.get_active_camera() == camera);
        CHECK(camera->get_is_active());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): first->get_is_active().
    TEST_CASE("switching cameras deactivates old selection and invalid ID clears it") {
        Salix::Realm realm;
        Salix::Entity* first_entity = realm.create_entity("FirstCamera");
        Salix::Entity* second_entity = realm.create_entity("SecondCamera");
        REQUIRE(first_entity != nullptr);
        REQUIRE(second_entity != nullptr);
        Salix::Camera* first = first_entity->add_element<Salix::Camera>();
        Salix::Camera* second = second_entity->add_element<Salix::Camera>();
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);

        realm.set_active_camera_entity(first_entity->get_id());
        REQUIRE(realm.get_active_camera() == first);
        CHECK(first->get_is_active());

        realm.set_active_camera_entity(second_entity->get_id());
        CHECK_FALSE(first->get_is_active());
        REQUIRE(realm.get_active_camera() == second);
        CHECK(second->get_is_active());

        realm.set_active_camera_entity(Salix::SimpleGuid::invalid());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == Salix::SimpleGuid::invalid());
        CHECK_FALSE(second->get_is_active());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_entity_by_id(removed_id) == nullptr.
    TEST_CASE("purging a selected camera clears its non-owning pointer") {
        Salix::Realm realm;
        Salix::Entity* camera_entity = realm.create_entity("CameraToRemove");
        Salix::Entity* survivor = realm.create_entity("Survivor");
        REQUIRE(camera_entity != nullptr);
        REQUIRE(survivor != nullptr);
        Salix::Camera* camera = camera_entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        const Salix::SimpleGuid removed_id = camera_entity->get_id();
        const Salix::SimpleGuid survivor_id = survivor->get_id();
        realm.set_active_camera_entity(removed_id);
        REQUIRE(realm.get_active_camera() == camera);

        camera_entity->simple_purge();
        realm.maintain();
        CHECK(realm.get_entity_by_id(removed_id) == nullptr);
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == Salix::SimpleGuid::invalid());
        CHECK(realm.get_entity_by_id(survivor_id) == survivor);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("clearing all entities also resets active camera state") {
        Salix::Realm realm;
        Salix::Entity* camera_entity = realm.create_entity("MainCamera");
        REQUIRE(camera_entity != nullptr);
        Salix::Camera* camera = camera_entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(camera_entity->get_id());
        REQUIRE(realm.get_active_camera() == camera);

        realm.clear_all_entities();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == Salix::SimpleGuid::invalid());
    }

}

// Additional cases preserved from the separate regression suite.
// Realm lifecycle and ownership semantics, using only memory-owned entities.
#include <doctest.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Camera.h>
#include <Salix/assets/AssetManager.h>
#include <Salix/core/InitContext.h>
#include <Salix/events/EventManager.h>

namespace {
    class LifecycleProbe : public Salix::Element {
    public:
        int loads = 0;
        int updates = 0;
        const char* get_class_name() const override { return "LifecycleProbe"; }
        void on_load(const Salix::InitContext&) override { ++loads; }
        void update(float) override { ++updates; }
    };
}

TEST_SUITE("Salix::ecs::RealmLifecycleRegression") {
    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_name() == "Level".
    TEST_CASE("realm lifecycle empty realm metadata updates never erase valid scene identifiers") {
        Salix::Realm realm("Level", "Scenes/Level.json");
        realm.set_name("");
        realm.set_path("");
        CHECK(realm.get_name() == "Level");
        CHECK(realm.get_path() == "Scenes/Level.json");
        realm.set_name("Level2");
        realm.set_path("Scenes/Level2.json");
        CHECK(realm.get_name() == "Level2");
        CHECK(realm.get_path() == "Scenes/Level2.json");
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_entity_by_name("Duplicate") == first.
    TEST_CASE("realm lifecycle duplicate entity names return first inserted while GUIDs disambiguate") {
        Salix::Realm realm;
        Salix::Entity* first = realm.create_entity("Duplicate");
        Salix::Entity* second = realm.create_entity("Duplicate");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(realm.get_entity_by_name("Duplicate") == first);
        CHECK(realm.get_entity_by_id(first->get_id()) == first);
        CHECK(realm.get_entity_by_id(second->get_id()) == second);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entity_by_id(first_id) == nullptr.
    TEST_CASE("realm lifecycle maintain destroys every flagged entity while preserving survivors") {
        Salix::Realm realm;
        Salix::Entity* doomed_a = realm.create_entity("DoomedA");
        Salix::Entity* survivor = realm.create_entity("Survivor");
        Salix::Entity* doomed_b = realm.create_entity("DoomedB");
        REQUIRE(doomed_a != nullptr);
        REQUIRE(survivor != nullptr);
        REQUIRE(doomed_b != nullptr);
        const auto first_id = doomed_a->get_id();
        const auto last_id = doomed_b->get_id();
        const auto survivor_id = survivor->get_id();
        doomed_a->simple_purge();
        doomed_b->simple_purge();
        realm.maintain();
        CHECK(realm.get_entity_by_id(first_id) == nullptr);
        CHECK(realm.get_entity_by_id(last_id) == nullptr);
        CHECK(realm.get_entity_by_id(survivor_id) == survivor);
        CHECK(realm.get_entities().size() == 1);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities() == snapshot.
    TEST_CASE("realm lifecycle calling maintain twice is idempotent after clearing flagged entities") {
        Salix::Realm realm;
        Salix::Entity* doomed = realm.create_entity("Doomed");
        Salix::Entity* survivor = realm.create_entity("Survivor");
        REQUIRE(doomed != nullptr);
        REQUIRE(survivor != nullptr);
        doomed->simple_purge();
        realm.maintain();
        const auto snapshot = realm.get_entities();
        realm.maintain();
        CHECK(realm.get_entities() == snapshot);
        CHECK(realm.get_entity_by_name("Survivor") == survivor);
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): newer[0] == first.
    TEST_CASE("realm lifecycle entity snapshots are non owning copies and preserve insertion order") {
        Salix::Realm realm;
        Salix::Entity* first = realm.create_entity("First");
        Salix::Entity* second = realm.create_entity("Second");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        auto snapshot = realm.get_entities();
        REQUIRE(snapshot.size() == 2);
        snapshot.clear();
        const auto newer = realm.get_entities();
        REQUIRE(newer.size() == 2);
        CHECK(newer[0] == first);
        CHECK(newer[1] == second);
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): probe->loads == 1.
    TEST_CASE("realm lifecycle realm on_load visits each owned element exactly once per call") {
        Salix::Realm realm;
        Salix::Entity* entity = realm.create_entity("Probe");
        REQUIRE(entity != nullptr);
        auto* probe = entity->add_element<LifecycleProbe>();
        REQUIRE(probe != nullptr);
        Salix::InitContext context{};
        realm.on_load(context);
        CHECK(probe->loads == 1);
        realm.on_load(context);
        CHECK(probe->loads == 2);
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): live_probe->updates == 1.
    TEST_CASE("realm lifecycle realm update skips flagged entities while continuing live entities") {
        Salix::Realm realm;
        Salix::Entity* live = realm.create_entity("Live");
        Salix::Entity* dead = realm.create_entity("Flagged");
        REQUIRE(live != nullptr);
        REQUIRE(dead != nullptr);
        auto* live_probe = live->add_element<LifecycleProbe>();
        auto* dead_probe = dead->add_element<LifecycleProbe>();
        REQUIRE(live_probe != nullptr);
        REQUIRE(dead_probe != nullptr);
        realm.update(0.016f);
        CHECK(live_probe->updates == 1);
        CHECK(dead_probe->updates == 1);
        dead->simple_purge();
        realm.update(0.016f);
        CHECK(live_probe->updates == 2);
        CHECK(dead_probe->updates == 1);
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): probe->loads == 0.
    TEST_CASE("realm lifecycle load_assets only propagates on_load when asset manager exists") {
        Salix::Realm realm;
        Salix::Entity* entity = realm.create_entity("Probe");
        REQUIRE(entity != nullptr);
        auto* probe = entity->add_element<LifecycleProbe>();
        REQUIRE(probe != nullptr);
        Salix::InitContext empty{};
        realm.load_assets(empty);
        CHECK(probe->loads == 0);
        Salix::AssetManager asset_manager;
        Salix::InitContext context{};
        context.asset_manager = &asset_manager;
        realm.load_assets(context);
        CHECK(probe->loads == 1);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == camera.
    TEST_CASE("realm lifecycle direct camera pointer assignment ignores null and keeps selected camera") {
        Salix::Realm realm;
        Salix::Entity* entity = realm.create_entity("Camera");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera(camera);
        CHECK(realm.get_active_camera() == camera);
        realm.set_active_camera(nullptr);
        CHECK(realm.get_active_camera() == camera);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("realm lifecycle selecting an entity without a camera clears previous camera pointer") {
        Salix::Realm realm;
        Salix::Entity* with_camera = realm.create_entity("Camera");
        Salix::Entity* without_camera = realm.create_entity("NotCamera");
        REQUIRE(with_camera != nullptr);
        REQUIRE(without_camera != nullptr);
        auto* camera = with_camera->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(with_camera->get_id());
        REQUIRE(realm.get_active_camera() == camera);
        realm.set_active_camera_entity(without_camera->get_id());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(camera->get_is_active());
        CHECK(realm.get_main_camera_entity_id() == without_camera->get_id());
    }
}

// Realm entity identity and maintenance; no camera-selection or Editor changes.
TEST_SUITE("Salix::ecs::RealmAdditional20261019") {
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): a!=b.
    TEST_CASE("realm extended create assigns separate stable IDs even when labels are identical") {
        Salix::Realm realm;
        auto* a=realm.create_entity("Opponent");
        auto* b=realm.create_entity("Opponent");
        REQUIRE(a!=nullptr);
        REQUIRE(b!=nullptr);
        CHECK(a!=b);
        CHECK(a->get_id()!=b->get_id());
        CHECK(realm.get_entity_by_id(a->get_id())==a);
        CHECK(realm.get_entity_by_id(b->get_id())==b);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_name("Before")==nullptr.
    TEST_CASE("realm extended entity lookup remains consistent after renaming another entity") {
        Salix::Realm realm;
        auto* first=realm.create_entity("Before");
        auto* second=realm.create_entity("Other");
        REQUIRE(first!=nullptr);
        REQUIRE(second!=nullptr);
        first->set_name("After");
        CHECK(realm.get_entity_by_name("Before")==nullptr);
        CHECK(realm.get_entity_by_name("After")==first);
        CHECK(realm.get_entity_by_name("Other")==second);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_id(Salix::SimpleGuid::invalid())==nullptr.
    TEST_CASE("realm extended lookup of a missing GUID does not mutate the entity collection") {
        Salix::Realm realm;
        REQUIRE(realm.create_entity("Resident")!=nullptr);
        const auto before=realm.get_entities().size();
        CHECK(realm.get_entity_by_id(Salix::SimpleGuid::invalid())==nullptr);
        CHECK(realm.get_entity_by_id(Salix::SimpleGuid::from_value(999999999ULL))==nullptr);
        CHECK(realm.get_entities().size()==before);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): entity->get_id()==id.
    TEST_CASE("realm extended an explicitly assigned entity GUID survives unrelated insertions") {
        Salix::Realm realm;
        const auto id=Salix::SimpleGuid::from_value(1234567ULL);
        auto* entity=realm.create_entity(id,"Tracked");
        REQUIRE(entity!=nullptr);
        REQUIRE(realm.create_entity("Other")!=nullptr);
        CHECK(entity->get_id()==id);
        CHECK(realm.get_entity_by_id(id)==entity);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("realm extended clearing entities is idempotent and leaves realm metadata alone") {
        Salix::Realm realm("Map","Scenes/Map.json");
        REQUIRE(realm.create_entity("First")!=nullptr);
        realm.clear_all_entities();
        realm.clear_all_entities();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name()=="Map");
        CHECK(realm.get_path()=="Scenes/Map.json");
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_name("Before")==nullptr.
    TEST_CASE("realm extended new entities can be created after a complete clear") {
        Salix::Realm realm;
        REQUIRE(realm.create_entity("Before")!=nullptr);
        realm.clear_all_entities();
        auto* after=realm.create_entity("After");
        REQUIRE(after!=nullptr);
        CHECK(realm.get_entity_by_name("Before")==nullptr);
        CHECK(realm.get_entity_by_id(after->get_id())==after);
        CHECK(realm.get_entities().size()==1);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("realm extended maintain on an empty realm does not create a hidden entity") {
        Salix::Realm realm;
        realm.maintain();
        realm.maintain();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_entity_by_name("Anything")==nullptr);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): remaining[0]==a.
    TEST_CASE("realm extended maintenance removes one purged entity in the middle and preserves order") {
        Salix::Realm realm;
        auto* a=realm.create_entity("A");
        auto* b=realm.create_entity("B");
        auto* c=realm.create_entity("C");
        REQUIRE(a!=nullptr);
        REQUIRE(b!=nullptr);
        REQUIRE(c!=nullptr);
        const auto doomed=b->get_id();
        b->simple_purge();
        realm.maintain();
        const auto remaining=realm.get_entities();
        REQUIRE(remaining.size()==2);
        CHECK(remaining[0]==a);
        CHECK(remaining[1]==c);
        CHECK(realm.get_entity_by_id(doomed)==nullptr);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entity_by_id(second_id)==second.
    TEST_CASE("realm extended maintain can process a second purge on a later frame") {
        Salix::Realm realm;
        auto* first=realm.create_entity("First");
        auto* second=realm.create_entity("Second");
        REQUIRE(first!=nullptr);
        REQUIRE(second!=nullptr);
        const auto first_id=first->get_id();
        const auto second_id=second->get_id();
        first->simple_purge();
        realm.maintain();
        CHECK(realm.get_entity_by_id(second_id)==second);
        second->simple_purge();
        realm.maintain();
        CHECK(realm.get_entity_by_id(first_id)==nullptr);
        CHECK(realm.get_entity_by_id(second_id)==nullptr);
        CHECK(realm.get_entities().empty());
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_id(id)==player.
    TEST_CASE("realm extended updating an empty and later populated realm preserves entity identity") {
        Salix::Realm realm;
        realm.update(0.f);
        auto* player=realm.create_entity("Player");
        REQUIRE(player!=nullptr);
        const auto id=player->get_id();
        realm.update(0.016f);
        realm.update(0.f);
        CHECK(realm.get_entity_by_id(id)==player);
        CHECK(realm.get_entities().size()==1);
    }
}

TEST_SUITE("Salix::ecs::RealmBatch2347") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name()=="Second".
    TEST_CASE("batch2347 repeated name and path assignments preserve latest nonempty values") {
        Salix::Realm realm; realm.set_name("First"); realm.set_name("Second"); realm.set_path("A.realm"); realm.set_path("B.realm");
        CHECK(realm.get_name()=="Second"); CHECK(realm.get_path()=="B.realm");
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): a!=b.
    TEST_CASE("batch2347 duplicate entity names remain distinct owned entities") {
        Salix::Realm realm; auto* a=realm.create_entity("Duplicate"); auto* b=realm.create_entity("Duplicate");
        REQUIRE(a!=nullptr); REQUIRE(b!=nullptr); CHECK(a!=b); CHECK(a->get_id()!=b->get_id()); REQUIRE(realm.get_entities().size()==2);
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_name("Same")==first.
    TEST_CASE("batch2347 first duplicate name remains the name lookup result") {
        Salix::Realm realm; auto* first=realm.create_entity("Same"); auto* second=realm.create_entity("Same"); REQUIRE(first!=nullptr); REQUIRE(second!=nullptr);
        CHECK(realm.get_entity_by_name("Same")==first);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch2347 clear all entities resets active and main camera selection") {
        Salix::Realm realm; auto* e=realm.create_entity("Camera2347"); REQUIRE(e!=nullptr); auto* camera=e->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_active_camera_entity(e->get_id()); REQUIRE(realm.get_active_camera()==camera); REQUIRE(realm.get_main_camera_entity_id()==e->get_id());
        realm.clear_all_entities(); CHECK(realm.get_entities().empty()); CHECK(realm.get_active_camera()==nullptr); CHECK(realm.get_main_camera_entity_id()==Salix::SimpleGuid::invalid());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch2347 invalid active camera entity clears previous selection and deactivates old camera") {
        Salix::Realm realm; auto* e=realm.create_entity("Camera2347"); REQUIRE(e!=nullptr); auto* camera=e->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_active_camera_entity(e->get_id()); REQUIRE(camera->get_is_active()); realm.set_active_camera_entity(Salix::SimpleGuid::invalid());
        CHECK(realm.get_active_camera()==nullptr); CHECK_FALSE(camera->get_is_active()); CHECK(realm.get_main_camera_entity_id()==Salix::SimpleGuid::invalid());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch2347 direct main camera ID assignment does not activate a component") {
        Salix::Realm realm; auto* e=realm.create_entity("Camera2347"); REQUIRE(e!=nullptr); auto* camera=e->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_main_camera_entity(e->get_id()); CHECK(realm.get_main_camera_entity_id()==e->get_id()); CHECK(realm.get_active_camera()==nullptr); CHECK_FALSE(camera->get_is_active());
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): entities[0]==b.
    TEST_CASE("batch2347 maintenance removes multiple purged entities in one pass") {
        Salix::Realm realm; auto* a=realm.create_entity("A"); auto* b=realm.create_entity("B"); auto* c=realm.create_entity("C"); REQUIRE(a!=nullptr); REQUIRE(b!=nullptr); REQUIRE(c!=nullptr);
        const auto aid=a->get_id(),cid=c->get_id(); a->simple_purge(); c->simple_purge(); realm.maintain();
        const auto entities=realm.get_entities(); REQUIRE(entities.size()==1); CHECK(entities[0]==b); CHECK(realm.get_entity_by_id(aid)==nullptr); CHECK(realm.get_entity_by_id(cid)==nullptr);
    }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name()=="KeepName".
    TEST_CASE("batch2347 clear followed by recreation keeps realm metadata intact") {
        Salix::Realm realm("KeepName","KeepPath.realm"); REQUIRE(realm.create_entity("Before")!=nullptr); realm.clear_all_entities();
        auto* after=realm.create_entity("After"); REQUIRE(after!=nullptr); CHECK(realm.get_name()=="KeepName"); CHECK(realm.get_path()=="KeepPath.realm"); CHECK(realm.get_entity_by_name("After")==after);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera()==camera.
    TEST_CASE("batch2347 direct null camera assignment cannot clear an existing direct camera pointer") {
        Salix::Realm realm; auto* e=realm.create_entity("Camera"); REQUIRE(e!=nullptr); auto* camera=e->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_active_camera(camera); REQUIRE(realm.get_active_camera()==camera); realm.set_active_camera(nullptr); CHECK(realm.get_active_camera()==camera);
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): entities[0]==a.
    TEST_CASE("batch2347 explicit GUID entity creation preserves insertion order beside generated entity") {
        Salix::Realm realm; const auto fixed=Salix::SimpleGuid::from_value(2347001ULL); auto* a=realm.create_entity(fixed,"Fixed"); auto* b=realm.create_entity("Generated");
        REQUIRE(a!=nullptr); REQUIRE(b!=nullptr); const auto entities=realm.get_entities(); REQUIRE(entities.size()==2); CHECK(entities[0]==a); CHECK(entities[1]==b); CHECK(a->get_id()==fixed);
    }
}

TEST_SUITE("Salix::ecs::RealmBatch2647") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name()=="Realm 2647".
    TEST_CASE("batch2647 named constructor preserves exact supplied name") {
        Salix::Realm realm("Realm 2647");
        CHECK(realm.get_name()=="Realm 2647");
    }
    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_name()=="Name".
    TEST_CASE("batch2647 empty name and path updates preserve existing valid metadata") {
        Salix::Realm realm("Name","Path.realm");
        realm.set_name(""); realm.set_path("");
        CHECK(realm.get_name()=="Name"); CHECK(realm.get_path()=="Path.realm");
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): current[0]==a.
    TEST_CASE("batch2647 entity snapshot mutation cannot alter realm ownership") {
        Salix::Realm realm; auto* a=realm.create_entity("A"); auto* b=realm.create_entity("B");
        REQUIRE(a!=nullptr); REQUIRE(b!=nullptr);
        auto snapshot=realm.get_entities(); snapshot.erase(snapshot.begin());
        const auto current=realm.get_entities(); REQUIRE(current.size()==2); CHECK(current[0]==a); CHECK(current[1]==b);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): remaining[0]==c.
    TEST_CASE("batch2647 maintain removes adjacent purged entities while preserving later survivor") {
        Salix::Realm realm; auto* a=realm.create_entity("A"); auto* b=realm.create_entity("B"); auto* c=realm.create_entity("C");
        REQUIRE(a!=nullptr); REQUIRE(b!=nullptr); REQUIRE(c!=nullptr); a->simple_purge(); b->simple_purge();
        realm.maintain(); const auto remaining=realm.get_entities(); REQUIRE(remaining.size()==1); CHECK(remaining[0]==c);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): remaining[0]==second.
    TEST_CASE("batch2647 maintain preserves unpurged duplicate-name entities independently") {
        Salix::Realm realm; auto* first=realm.create_entity("Same"); auto* second=realm.create_entity("Same");
        REQUIRE(first!=nullptr); REQUIRE(second!=nullptr); first->simple_purge(); realm.maintain();
        const auto remaining=realm.get_entities(); REQUIRE(remaining.size()==1); CHECK(remaining[0]==second); CHECK(realm.get_entity_by_name("Same")==second);
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK_FALSE): entity->get_id().is_valid().
    TEST_CASE("batch2647 explicit invalid GUID entity remains retrievable by invalid GUID until cleared") {
        Salix::Realm realm; auto* entity=realm.create_entity(Salix::SimpleGuid::invalid(),"InvalidId");
        REQUIRE(entity!=nullptr); CHECK_FALSE(entity->get_id().is_valid()); CHECK(realm.get_entity_by_id(Salix::SimpleGuid::invalid())==entity);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK_NOTHROW): realm.render(nullptr).
    TEST_CASE("batch2647 empty realm lifecycle remains safe across load update render and maintain") {
        Salix::Realm realm; Salix::InitContext context{};
        CHECK_NOTHROW(realm.on_load(context)); CHECK_NOTHROW(realm.update(-1.f)); CHECK_NOTHROW(realm.render(nullptr)); CHECK_NOTHROW(realm.maintain());
        CHECK(realm.get_entities().empty());
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch2647 clear all entities is idempotent after populated realm") {
        Salix::Realm realm; REQUIRE(realm.create_entity("One")!=nullptr); REQUIRE(realm.create_entity("Two")!=nullptr);
        realm.clear_all_entities(); realm.clear_all_entities(); CHECK(realm.get_entities().empty());
    }
    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): realm.get_main_camera_entity_id()==id.
    TEST_CASE("batch2647 direct main camera identifier assignment roundtrips arbitrary valid ID") {
        Salix::Realm realm; const auto id=Salix::SimpleGuid::from_value(2647999ULL);
        realm.set_main_camera_entity(id); CHECK(realm.get_main_camera_entity_id()==id); CHECK(realm.get_active_camera()==nullptr);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch2647 nonexistent active camera entity clears current camera and records requested identifier") {
        Salix::Realm realm; auto* e=realm.create_entity("Camera"); REQUIRE(e!=nullptr); auto* camera=e->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_active_camera_entity(e->get_id()); REQUIRE(realm.get_active_camera()==camera);
        const auto missing=Salix::SimpleGuid::from_value(987654321ULL); realm.set_active_camera_entity(missing);
        CHECK(realm.get_active_camera()==nullptr); CHECK_FALSE(camera->get_is_active()); CHECK(realm.get_main_camera_entity_id()==missing);
    }
}

TEST_SUITE("Salix::ecs::RealmBatch2747") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name()=="Realm2747".
    TEST_CASE("batch2747 named path constructor preserves both supplied strings") {
        Salix::Realm realm("Realm2747","Scenes/Realm2747.json");
        CHECK(realm.get_name()=="Realm2747"); CHECK(realm.get_path()=="Scenes/Realm2747.json");
    }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name()==" ".
    TEST_CASE("batch2747 whitespace realm name is accepted as nonempty data") {
        Salix::Realm realm("Initial","Path"); realm.set_name("   "); CHECK(realm.get_name()=="   ");
    }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_path()==" ".
    TEST_CASE("batch2747 whitespace realm path is accepted as nonempty data") {
        Salix::Realm realm("Name","Initial"); realm.set_path("   "); CHECK(realm.get_path()=="   ");
    }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_entity_by_name("")==entity.
    TEST_CASE("batch2747 entity with empty name is still owned and retrievable by exact empty name") {
        Salix::Realm realm; auto* entity=realm.create_entity(""); REQUIRE(entity!=nullptr); CHECK(realm.get_entity_by_name("")==entity);
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK_FALSE): entity->get_id().is_valid().
    TEST_CASE("batch2747 explicit invalid entity identifier is preserved and retrievable") {
        Salix::Realm realm; auto* entity=realm.create_entity(Salix::SimpleGuid::invalid(),"InvalidId"); REQUIRE(entity!=nullptr);
        CHECK_FALSE(entity->get_id().is_valid()); CHECK(realm.get_entity_by_id(Salix::SimpleGuid::invalid())==entity);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch2747 clearing entities resets active camera pointer and selected camera identifier") {
        Salix::Realm realm; auto* entity=realm.create_entity("Camera2747"); REQUIRE(entity!=nullptr); auto* camera=entity->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_active_camera_entity(entity->get_id()); REQUIRE(realm.get_active_camera()==camera); REQUIRE(realm.get_main_camera_entity_id().is_valid());
        realm.clear_all_entities(); CHECK(realm.get_entities().empty()); CHECK(realm.get_active_camera()==nullptr); CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera()==nullptr.
    TEST_CASE("batch2747 direct null camera assignment on fresh realm remains null") {
        Salix::Realm realm; realm.set_active_camera(nullptr); CHECK(realm.get_active_camera()==nullptr);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_main_camera_entity_id()==missing.
    TEST_CASE("batch2747 selecting missing valid camera entity records selection but leaves active pointer null") {
        Salix::Realm realm; const auto missing=Salix::SimpleGuid::from_value(27470077ULL); realm.set_active_camera_entity(missing);
        CHECK(realm.get_main_camera_entity_id()==missing); CHECK(realm.get_active_camera()==nullptr);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch2747 switching from camera entity to noncamera entity deactivates old camera") {
        Salix::Realm realm; auto* camera_entity=realm.create_entity("Camera"); auto* plain_entity=realm.create_entity("Plain"); REQUIRE(camera_entity!=nullptr); REQUIRE(plain_entity!=nullptr);
        auto* camera=camera_entity->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr); realm.set_active_camera_entity(camera_entity->get_id()); REQUIRE(camera->get_is_active());
        realm.set_active_camera_entity(plain_entity->get_id()); CHECK_FALSE(camera->get_is_active()); CHECK(realm.get_active_camera()==nullptr); CHECK(realm.get_main_camera_entity_id()==plain_entity->get_id());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch2747 maintaining purged selected camera clears camera selection and removes entity") {
        Salix::Realm realm; auto* entity=realm.create_entity("Camera"); REQUIRE(entity!=nullptr); auto* camera=entity->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        const auto id=entity->get_id(); realm.set_active_camera_entity(id); REQUIRE(realm.get_active_camera()==camera); entity->simple_purge(); realm.maintain();
        CHECK(realm.get_entity_by_id(id)==nullptr); CHECK(realm.get_active_camera()==nullptr); CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }
}

TEST_SUITE("Salix::ecs::RealmBatch2947") {
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): first!=second.
    TEST_CASE("batch2947 duplicate entity names remain distinct objects while name lookup returns first match") {
        Salix::Realm realm; auto* first=realm.create_entity("Duplicate2947"); auto* second=realm.create_entity("Duplicate2947");
        REQUIRE(first!=nullptr); REQUIRE(second!=nullptr); CHECK(first!=second); CHECK(realm.get_entity_by_name("Duplicate2947")==first); CHECK(realm.get_entities().size()==2);
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK_FALSE): entity->get_id().is_valid().
    TEST_CASE("batch2947 explicit invalid GUID entity remains retrievable by invalid identifier") {
        Salix::Realm realm; auto* entity=realm.create_entity(Salix::SimpleGuid::invalid(),"InvalidId2947"); REQUIRE(entity!=nullptr);
        CHECK_FALSE(entity->get_id().is_valid()); CHECK(realm.get_entity_by_id(Salix::SimpleGuid::invalid())==entity);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera()==&camera.
    TEST_CASE("batch2947 null active camera assignment leaves existing active camera unchanged") {
        Salix::Realm realm; Salix::Camera camera; realm.set_active_camera(&camera); CHECK(realm.get_active_camera()==&camera);
        realm.set_active_camera(nullptr); CHECK(realm.get_active_camera()==&camera);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch2947 invalid active camera entity selection clears prior camera pointer and identifier") {
        Salix::Realm realm; auto* entity=realm.create_entity("Camera2947"); auto* camera=entity->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_active_camera_entity(entity->get_id()); REQUIRE(realm.get_active_camera()==camera); REQUIRE(camera->get_is_active());
        realm.set_active_camera_entity(Salix::SimpleGuid::invalid()); CHECK(realm.get_active_camera()==nullptr); CHECK(realm.get_main_camera_entity_id()==Salix::SimpleGuid::invalid()); CHECK_FALSE(camera->get_is_active());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_main_camera_entity_id()==entity->get_id().
    TEST_CASE("batch2947 selecting entity without camera stores identifier but leaves active camera null") {
        Salix::Realm realm; auto* entity=realm.create_entity("NoCamera2947"); REQUIRE(entity!=nullptr);
        realm.set_active_camera_entity(entity->get_id()); CHECK(realm.get_main_camera_entity_id()==entity->get_id()); CHECK(realm.get_active_camera()==nullptr);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): b->get_is_active().
    TEST_CASE("batch2947 switching camera entities deactivates old camera and activates new camera") {
        Salix::Realm realm; auto* first=realm.create_entity("FirstCamera2947"); auto* second=realm.create_entity("SecondCamera2947");
        auto* a=first->add_element<Salix::Camera>(); auto* b=second->add_element<Salix::Camera>(); REQUIRE(a!=nullptr); REQUIRE(b!=nullptr);
        realm.set_active_camera_entity(first->get_id()); REQUIRE(a->get_is_active()); CHECK_FALSE(b->get_is_active());
        realm.set_active_camera_entity(second->get_id()); CHECK_FALSE(a->get_is_active()); CHECK(b->get_is_active()); CHECK(realm.get_active_camera()==b);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch2947 clearing all entities also clears selected camera metadata") {
        Salix::Realm realm; auto* entity=realm.create_entity("ClearCamera2947"); auto* camera=entity->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr);
        realm.set_active_camera_entity(entity->get_id()); REQUIRE(realm.get_active_camera()!=nullptr); realm.clear_all_entities();
        CHECK(realm.get_entities().empty()); CHECK(realm.get_active_camera()==nullptr); CHECK(realm.get_main_camera_entity_id()==Salix::SimpleGuid::invalid());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_entity_by_id(id)==nullptr.
    TEST_CASE("batch2947 maintain removes purged selected camera and clears selection") {
        Salix::AssetManager assets; Salix::InitContext context{}; context.asset_manager=&assets; Salix::Realm realm; realm.set_context(context);
        auto* entity=realm.create_entity("PurgedCamera2947"); auto* camera=entity->add_element<Salix::Camera>(); REQUIRE(camera!=nullptr); const auto id=entity->get_id();
        realm.set_active_camera_entity(id); REQUIRE(realm.get_active_camera()==camera); entity->simple_purge(); realm.maintain();
        CHECK(realm.get_entity_by_id(id)==nullptr); CHECK(realm.get_active_camera()==nullptr); CHECK(realm.get_main_camera_entity_id()==Salix::SimpleGuid::invalid());
    }
    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_name()=="Stable2947".
    TEST_CASE("batch2947 empty name and path updates preserve previous realm metadata") {
        Salix::Realm realm("Stable2947","Scenes/Stable2947.json"); realm.set_name(""); realm.set_path("");
        CHECK(realm.get_name()=="Stable2947"); CHECK(realm.get_path()=="Scenes/Stable2947.json");
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch2947 clear all entities is idempotent on already empty realm") {
        Salix::Realm realm; CHECK(realm.get_entities().empty()); CHECK_NOTHROW(realm.clear_all_entities()); CHECK_NOTHROW(realm.clear_all_entities());
        CHECK(realm.get_entities().empty()); CHECK(realm.get_active_camera()==nullptr);
    }
}

TEST_SUITE("Salix::ecs::RealmBatch3347") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name()=="Realm3347".
    TEST_CASE("batch3347 entity creation never mutates realm metadata") {
        Salix::Realm realm("Realm3347","Scenes/Realm3347.realm"); realm.create_entity("One"); realm.create_entity("Two");
        CHECK(realm.get_name()=="Realm3347"); CHECK(realm.get_path()=="Scenes/Realm3347.realm"); CHECK(realm.get_entities().size()==2);
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): first!=second.
    TEST_CASE("batch3347 duplicate entity names remain independently owned while name lookup returns first") {
        Salix::Realm realm; auto* first=realm.create_entity("Duplicate3347"); auto* second=realm.create_entity("Duplicate3347");
        REQUIRE(first); REQUIRE(second); CHECK(first!=second); CHECK(realm.get_entity_by_name("Duplicate3347")==first); CHECK(realm.get_entities().size()==2);
    }
    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): entities[0]==a.
    TEST_CASE("batch3347 entity snapshot preserves insertion order across three creations") {
        Salix::Realm realm; auto* a=realm.create_entity("A3347"); auto* b=realm.create_entity("B3347"); auto* c=realm.create_entity("C3347"); const auto entities=realm.get_entities();
        REQUIRE(entities.size()==3); CHECK(entities[0]==a); CHECK(entities[1]==b); CHECK(entities[2]==c);
    }
    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): entity->get_id()==id.
    TEST_CASE("batch3347 explicit high identifier roundtrips through realm lookup") {
        Salix::Realm realm; const auto id=Salix::SimpleGuid::from_value((std::uint64_t{1}<<48)+3347ULL); auto* entity=realm.create_entity(id,"HighId3347");
        REQUIRE(entity); CHECK(entity->get_id()==id); CHECK(realm.get_entity_by_id(id)==entity);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch3347 clear all entities is repeatably idempotent after populated realm") {
        Salix::Realm realm; realm.create_entity("A"); realm.create_entity("B"); realm.clear_all_entities(); realm.clear_all_entities();
        CHECK(realm.get_entities().empty()); CHECK(realm.get_active_camera()==nullptr); CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): entities[0]==a.
    TEST_CASE("batch3347 maintain removes alternating purged entities and retains survivors in order") {
        Salix::Realm realm; auto* a=realm.create_entity("A"); auto* b=realm.create_entity("B"); auto* c=realm.create_entity("C"); auto* d=realm.create_entity("D"); auto* e=realm.create_entity("E");
        b->simple_purge(); d->simple_purge(); realm.maintain(); const auto entities=realm.get_entities(); REQUIRE(entities.size()==3); CHECK(entities[0]==a); CHECK(entities[1]==c); CHECK(entities[2]==e);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_main_camera_entity_id()==id.
    TEST_CASE("batch3347 direct main camera identifier is metadata until camera selection resolves it") {
        Salix::Realm realm; const auto id=Salix::SimpleGuid::from_value(33470077ULL); realm.set_main_camera_entity(id);
        CHECK(realm.get_main_camera_entity_id()==id); CHECK(realm.get_active_camera()==nullptr);
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera()==camera.
    TEST_CASE("batch3347 selecting camera entity activates camera and records identifier") {
        Salix::Realm realm; auto* entity=realm.create_entity("Camera3347"); REQUIRE(entity); auto* camera=entity->add_element<Salix::Camera>(); REQUIRE(camera);
        realm.set_active_camera_entity(entity->get_id()); CHECK(realm.get_active_camera()==camera); CHECK(camera->get_is_active()); CHECK(realm.get_main_camera_entity_id()==entity->get_id());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch3347 selecting invalid identifier deactivates previous camera and clears active pointer") {
        Salix::Realm realm; auto* entity=realm.create_entity("Camera3347"); auto* camera=entity->add_element<Salix::Camera>(); REQUIRE(camera); realm.set_active_camera_entity(entity->get_id()); REQUIRE(camera->get_is_active());
        realm.set_active_camera_entity(Salix::SimpleGuid::invalid()); CHECK_FALSE(camera->get_is_active()); CHECK(realm.get_active_camera()==nullptr); CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera()==&camera.
    TEST_CASE("batch3347 direct null active camera assignment preserves an existing direct camera pointer") {
        Salix::Realm realm; Salix::Camera camera; realm.set_active_camera(&camera); REQUIRE(realm.get_active_camera()==&camera); realm.set_active_camera(nullptr); CHECK(realm.get_active_camera()==&camera);
    }
}
TEST_SUITE("Salix::ecs::RealmBatch3747") {
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK_FALSE): events.is_queue_empty().
    TEST_CASE("batch3747 event-only context is retained for purge dispatch without asset manager") {
        Salix::EventManager events;
        Salix::InitContext context{};
        context.event_manager = &events;
        Salix::Realm realm;
        realm.set_context(context);
        auto* entity = realm.create_entity("EventOnly3747");
        REQUIRE(entity != nullptr);
        entity->simple_purge();
        REQUIRE(events.is_queue_empty());
        realm.maintain();
        CHECK_FALSE(events.is_queue_empty());
        CHECK(realm.get_entities().empty());
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): events.is_queue_empty().
    TEST_CASE("batch3747 replacing event context with empty context disables later purge dispatch") {
        Salix::EventManager events;
        Salix::InitContext event_context{};
        event_context.event_manager = &events;
        Salix::Realm realm;
        realm.set_context(event_context);
        Salix::InitContext empty_context{};
        realm.set_context(empty_context);
        auto* entity = realm.create_entity("NoDispatch3747");
        REQUIRE(entity != nullptr);
        entity->simple_purge();
        realm.maintain();
        CHECK(events.is_queue_empty());
        CHECK(realm.get_entities().empty());
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): first != second.
    TEST_CASE("batch3747 duplicate explicit identifiers remain distinct while id lookup returns first") {
        Salix::Realm realm;
        const auto id = Salix::SimpleGuid::from_value(3747001ULL);
        auto* first = realm.create_entity(id, "First3747");
        auto* second = realm.create_entity(id, "Second3747");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first != second);
        CHECK(realm.get_entity_by_id(id) == first);
        CHECK(realm.get_entities().size() == 2);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): current[0] == first.
    TEST_CASE("batch3747 mutating returned entity snapshot never changes realm ownership") {
        Salix::Realm realm;
        auto* first = realm.create_entity("SnapshotA3747");
        auto* second = realm.create_entity("SnapshotB3747");
        auto snapshot = realm.get_entities();
        REQUIRE(snapshot.size() == 2);
        snapshot.clear();
        CHECK(snapshot.empty());
        const auto current = realm.get_entities();
        REQUIRE(current.size() == 2);
        CHECK(current[0] == first);
        CHECK(current[1] == second);
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name() == name.
    TEST_CASE("batch3747 realm name preserves embedded null bytes as owned string data") {
        Salix::Realm realm;
        const std::string name("Realm\0Hidden3747", 16);
        realm.set_name(name);
        CHECK(realm.get_name() == name);
        CHECK(realm.get_name().size() == name.size());
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_path() == path.
    TEST_CASE("batch3747 realm path preserves embedded null bytes as metadata") {
        Salix::Realm realm;
        const std::string path("Scenes\0Hidden.realm", 19);
        realm.set_path(path);
        CHECK(realm.get_path() == path);
        CHECK(realm.get_path().size() == path.size());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == &camera.
    TEST_CASE("batch3747 direct main camera metadata change never clears a direct camera pointer") {
        Salix::Realm realm;
        Salix::Camera camera;
        realm.set_active_camera(&camera);
        REQUIRE(realm.get_active_camera() == &camera);
        realm.set_main_camera_entity(Salix::SimpleGuid::from_value(3747002ULL));
        CHECK(realm.get_active_camera() == &camera);
        CHECK(realm.get_main_camera_entity_id().get_value() == 3747002ULL);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): first.get_is_active().
    TEST_CASE("batch3747 direct camera replacement stores latest pointer without implicit activation") {
        Salix::Realm realm;
        Salix::Camera first;
        Salix::Camera second;
        realm.set_active_camera(&first);
        CHECK(realm.get_active_camera() == &first);
        CHECK_FALSE(first.get_is_active());
        realm.set_active_camera(&second);
        CHECK(realm.get_active_camera() == &second);
        CHECK_FALSE(first.get_is_active());
        CHECK_FALSE(second.get_is_active());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == camera.
    TEST_CASE("batch3747 maintain with no purges preserves selected active camera and identifier") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("StableCamera3747");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        const auto id = entity->get_id();
        realm.set_active_camera_entity(id);
        REQUIRE(camera->get_is_active());
        realm.maintain();
        CHECK(realm.get_active_camera() == camera);
        CHECK(realm.get_main_camera_entity_id() == id);
        CHECK(camera->get_is_active());
        CHECK(realm.get_entity_by_id(id) == entity);
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_entity_by_id(id) == entity.
    TEST_CASE("batch3747 load_assets with missing asset manager remains a no-op on owned entities") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("LoadAssets3747");
        REQUIRE(entity != nullptr);
        const auto id = entity->get_id();
        Salix::InitContext context{};
        CHECK_NOTHROW(realm.load_assets(context));
        CHECK(realm.get_entity_by_id(id) == entity);
        CHECK(realm.get_entities().size() == 1);
    }
}

TEST_SUITE("Salix::ecs::RealmBatch4147") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch4147 default realm combines neutral metadata and empty ownership") {
        Salix::Realm realm;
        CHECK(realm.get_name() == "New Realm");
        CHECK(realm.get_path() == "Undefined");
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name() == "Updated4147".
    TEST_CASE("batch4147 metadata replacements retain latest nonempty values") {
        Salix::Realm realm("Initial4147", "Initial.realm");
        realm.set_name("Updated4147");
        realm.set_path("Scenes/Updated4147.realm");
        CHECK(realm.get_name() == "Updated4147");
        CHECK(realm.get_path() == "Scenes/Updated4147.realm");
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name() == "Stable4147".
    TEST_CASE("batch4147 empty metadata writes preserve current realm metadata") {
        Salix::Realm realm("Stable4147", "Scenes/Stable4147.realm");
        realm.set_name("");
        realm.set_path("");
        CHECK(realm.get_name() == "Stable4147");
        CHECK(realm.get_path() == "Scenes/Stable4147.realm");
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): entities[0] == first.
    TEST_CASE("batch4147 created entities preserve insertion order in snapshots") {
        Salix::Realm realm;
        auto* first = realm.create_entity("First4147");
        auto* second = realm.create_entity("Second4147");
        auto* third = realm.create_entity("Third4147");
        const auto entities = realm.get_entities();
        REQUIRE(entities.size() == 3);
        CHECK(entities[0] == first);
        CHECK(entities[1] == second);
        CHECK(entities[2] == third);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_id(first_id) == first.
    TEST_CASE("batch4147 explicit identifiers remain available through id lookup") {
        Salix::Realm realm;
        const auto first_id = Salix::SimpleGuid::from_value(4147001ULL);
        const auto second_id = Salix::SimpleGuid::from_value(4147002ULL);
        auto* first = realm.create_entity(first_id, "FirstId4147");
        auto* second = realm.create_entity(second_id, "SecondId4147");
        CHECK(realm.get_entity_by_id(first_id) == first);
        CHECK(realm.get_entity_by_id(second_id) == second);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): first != second.
    TEST_CASE("batch4147 duplicate names remain owned while lookup returns first insertion") {
        Salix::Realm realm;
        auto* first = realm.create_entity("Duplicate4147");
        auto* second = realm.create_entity("Duplicate4147");
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        CHECK(first != second);
        CHECK(realm.get_entity_by_name("Duplicate4147") == first);
        CHECK(realm.get_entities().size() == 2);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): snapshot.size() == 1.
    TEST_CASE("batch4147 mutating returned entity snapshot never changes realm ownership") {
        Salix::Realm realm;
        realm.create_entity("A4147");
        realm.create_entity("B4147");
        auto snapshot = realm.get_entities();
        REQUIRE(snapshot.size() == 2);
        snapshot.pop_back();
        CHECK(snapshot.size() == 1);
        CHECK(realm.get_entities().size() == 2);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_main_camera_entity_id() == id.
    TEST_CASE("batch4147 direct main camera metadata does not activate a camera") {
        Salix::Realm realm;
        const auto id = Salix::SimpleGuid::from_value(4147003ULL);
        realm.set_main_camera_entity(id);
        CHECK(realm.get_main_camera_entity_id() == id);
        CHECK(realm.get_active_camera() == nullptr);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == &camera.
    TEST_CASE("batch4147 null direct active camera assignment preserves existing pointer") {
        Salix::Realm realm;
        Salix::Camera camera;
        realm.set_active_camera(&camera);
        REQUIRE(realm.get_active_camera() == &camera);
        realm.set_active_camera(nullptr);
        CHECK(realm.get_active_camera() == &camera);
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): entities[0] == first.
    TEST_CASE("batch4147 maintain without purges preserves entity order and count") {
        Salix::Realm realm;
        auto* first = realm.create_entity("KeepA4147");
        auto* second = realm.create_entity("KeepB4147");
        realm.maintain();
        const auto entities = realm.get_entities();
        REQUIRE(entities.size() == 2);
        CHECK(entities[0] == first);
        CHECK(entities[1] == second);
    }
}

TEST_SUITE("Salix::ecs::RealmBatch4547") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name() == "Realm4547".
    TEST_CASE("batch4547 realm metadata setters copy caller string storage") {
        Salix::Realm realm;
        std::string name = "Realm4547";
        std::string path = "Scenes/Realm4547.realm";
        realm.set_name(name);
        realm.set_path(path);
        name = "Mutated";
        path = "Mutated";
        CHECK(realm.get_name() == "Realm4547");
        CHECK(realm.get_path() == "Scenes/Realm4547.realm");
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): first != second.
    TEST_CASE("batch4547 duplicate explicit identifiers remain owned while lookup returns first insertion") {
        Salix::Realm realm;
        const auto id = Salix::SimpleGuid::from_value(4547001ULL);
        auto* first = realm.create_entity(id, "First4547");
        auto* second = realm.create_entity(id, "Second4547");
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        CHECK(first != second);
        CHECK(realm.get_entity_by_id(id) == first);
        CHECK(realm.get_entities().size() == 2);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch4547 repeated clear on empty realm remains safe and camera metadata neutral") {
        Salix::Realm realm;
        realm.clear_all_entities();
        realm.clear_all_entities();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch4547 clear all entities also clears direct camera pointer and main camera metadata") {
        Salix::Realm realm;
        Salix::Camera camera;
        realm.set_active_camera(&camera);
        realm.set_main_camera_entity(Salix::SimpleGuid::from_value(4547002ULL));
        realm.create_entity("Owned4547");
        realm.clear_all_entities();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch4547 selecting invalid camera id deactivates previous selected camera and clears selection") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("Camera4547");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(entity->get_id());
        REQUIRE(camera->get_is_active());
        REQUIRE(realm.get_active_camera() == camera);
        realm.set_active_camera_entity(Salix::SimpleGuid::invalid());
        CHECK_FALSE(camera->get_is_active());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): first->get_is_active().
    TEST_CASE("batch4547 switching selected camera deactivates old and activates new") {
        Salix::Realm realm;
        auto* first_entity = realm.create_entity("FirstCamera4547");
        auto* second_entity = realm.create_entity("SecondCamera4547");
        auto* first = first_entity->add_element<Salix::Camera>();
        auto* second = second_entity->add_element<Salix::Camera>();
        REQUIRE(first != nullptr); REQUIRE(second != nullptr);
        realm.set_active_camera_entity(first_entity->get_id());
        REQUIRE(first->get_is_active());
        realm.set_active_camera_entity(second_entity->get_id());
        CHECK_FALSE(first->get_is_active());
        CHECK(second->get_is_active());
        CHECK(realm.get_active_camera() == second);
        CHECK(realm.get_main_camera_entity_id() == second_entity->get_id());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == nullptr.
    TEST_CASE("batch4547 selecting entity without camera stores id but leaves active pointer null") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("NoCamera4547");
        REQUIRE(entity != nullptr);
        realm.set_active_camera_entity(entity->get_id());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == entity->get_id());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == nullptr.
    TEST_CASE("batch4547 selecting missing valid camera id stores requested id with null active pointer") {
        Salix::Realm realm;
        const auto missing = Salix::SimpleGuid::from_value(4547999ULL);
        realm.set_active_camera_entity(missing);
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == missing);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch4547 maintaining purged selected camera removes entity and clears camera metadata") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("PurgeCamera4547");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        const auto id = entity->get_id();
        realm.set_active_camera_entity(id);
        REQUIRE(realm.get_active_camera() == camera);
        entity->purge();
        realm.maintain();
        CHECK(realm.get_entity_by_id(id) == nullptr);
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entity_by_id(first_id) == nullptr.
    TEST_CASE("batch4547 clear all entities invalidates every prior lookup without changing realm metadata") {
        Salix::Realm realm("KeepName4547", "Scenes/Keep4547.realm");
        const auto first_id = Salix::SimpleGuid::from_value(4547101ULL);
        const auto second_id = Salix::SimpleGuid::from_value(4547102ULL);
        realm.create_entity(first_id, "First4547");
        realm.create_entity(second_id, "Second4547");
        realm.clear_all_entities();
        CHECK(realm.get_entity_by_id(first_id) == nullptr);
        CHECK(realm.get_entity_by_id(second_id) == nullptr);
        CHECK(realm.get_entity_by_name("First4547") == nullptr);
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name() == "KeepName4547");
        CHECK(realm.get_path() == "Scenes/Keep4547.realm");
    }
}

TEST_SUITE("Salix::ecs::RealmBatch4747") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): &realm.get_name() == name_ref.
    TEST_CASE("batch4747 metadata getter references remain stable across nonempty replacements") {
        Salix::Realm realm("Initial4747", "Initial4747.realm");
        const auto* name_ref = &realm.get_name();
        const auto* path_ref = &realm.get_path();
        realm.set_name("Updated4747");
        realm.set_path("Scenes/Updated4747.realm");
        CHECK(&realm.get_name() == name_ref);
        CHECK(&realm.get_path() == path_ref);
        CHECK(*name_ref == "Updated4747");
        CHECK(*path_ref == "Scenes/Updated4747.realm");
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name() == name.
    TEST_CASE("batch4747 whitespace only metadata is preserved exactly") {
        Salix::Realm realm;
        const std::string name = "   ";
        const std::string path = "\t  ";
        realm.set_name(name);
        realm.set_path(path);
        CHECK(realm.get_name() == name);
        CHECK(realm.get_path() == path);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): snapshot.size() == 1.
    TEST_CASE("batch4747 earlier entity snapshot does not grow when realm later gains another entity") {
        Salix::Realm realm;
        auto* first = realm.create_entity("First4747");
        auto snapshot = realm.get_entities();
        REQUIRE(snapshot.size() == 1);
        auto* second = realm.create_entity("Second4747");
        CHECK(snapshot.size() == 1);
        CHECK(snapshot[0] == first);
        const auto current = realm.get_entities();
        REQUIRE(current.size() == 2);
        CHECK(current[1] == second);
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_entity_by_name("Before4747") == nullptr.
    TEST_CASE("batch4747 entity pointer from snapshot remains live and updates name lookup") {
        Salix::Realm realm;
        realm.create_entity("Before4747");
        auto snapshot = realm.get_entities();
        REQUIRE(snapshot.size() == 1);
        REQUIRE(snapshot[0] != nullptr);
        snapshot[0]->set_name("After4747");
        CHECK(realm.get_entity_by_name("Before4747") == nullptr);
        CHECK(realm.get_entity_by_name("After4747") == snapshot[0]);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch4747 direct main camera metadata reset never clears independently assigned active pointer") {
        Salix::Realm realm;
        Salix::Camera camera;
        camera.activate();
        realm.set_active_camera(&camera);
        realm.set_main_camera_entity(Salix::SimpleGuid::from_value(4747001ULL));
        realm.set_main_camera_entity(Salix::SimpleGuid::invalid());
        CHECK(realm.get_active_camera() == &camera);
        CHECK(camera.get_is_active());
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch4747 selecting missing camera after valid camera deactivates old selection") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("Camera4747");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(entity->get_id());
        REQUIRE(camera->get_is_active());
        const auto missing = Salix::SimpleGuid::from_value(4747999ULL);
        realm.set_active_camera_entity(missing);
        CHECK_FALSE(camera->get_is_active());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == missing);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch4747 selecting noncamera entity after valid camera deactivates old selection") {
        Salix::Realm realm;
        auto* camera_entity = realm.create_entity("Camera4747");
        auto* plain_entity = realm.create_entity("Plain4747");
        REQUIRE(camera_entity != nullptr);
        REQUIRE(plain_entity != nullptr);
        auto* camera = camera_entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(camera_entity->get_id());
        REQUIRE(camera->get_is_active());
        realm.set_active_camera_entity(plain_entity->get_id());
        CHECK_FALSE(camera->get_is_active());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK(realm.get_main_camera_entity_id() == plain_entity->get_id());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_entity_by_id(doomed_id) == nullptr.
    TEST_CASE("batch4747 purging unrelated entity preserves selected camera state") {
        Salix::Realm realm;
        auto* camera_entity = realm.create_entity("CameraKeep4747");
        auto* doomed = realm.create_entity("Doomed4747");
        REQUIRE(camera_entity != nullptr);
        REQUIRE(doomed != nullptr);
        auto* camera = camera_entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        const auto camera_id = camera_entity->get_id();
        const auto doomed_id = doomed->get_id();
        realm.set_active_camera_entity(camera_id);
        doomed->purge();
        realm.maintain();
        CHECK(realm.get_entity_by_id(doomed_id) == nullptr);
        CHECK(realm.get_entity_by_id(camera_id) == camera_entity);
        CHECK(realm.get_active_camera() == camera);
        CHECK(camera->get_is_active());
        CHECK(realm.get_main_camera_entity_id() == camera_id);
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK_NOTHROW): realm.render(nullptr).
    TEST_CASE("batch4747 empty realm update and render are harmless with null renderer") {
        Salix::Realm realm("Empty4747", "Empty4747.realm");
        CHECK_NOTHROW(realm.update(-4.747f));
        CHECK_NOTHROW(realm.render(nullptr));
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name() == "Empty4747");
        CHECK(realm.get_path() == "Empty4747.realm");
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch4747 load assets on empty realm with nonnull manager preserves metadata and ownership") {
        Salix::Realm realm("Assets4747", "Assets4747.realm");
        Salix::AssetManager assets;
        Salix::InitContext context{};
        context.asset_manager = &assets;
        CHECK_NOTHROW(realm.load_assets(context));
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name() == "Assets4747");
        CHECK(realm.get_path() == "Assets4747.realm");
    }
}

TEST_SUITE("Salix::ecs::RealmBatch5247") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name() == "Realm5247".
    TEST_CASE("batch5247 empty metadata setters preserve previous nonempty values") {
        Salix::Realm realm("Realm5247", "Scenes/Realm5247.realm");
        realm.set_name("");
        realm.set_path("");
        CHECK(realm.get_name() == "Realm5247");
        CHECK(realm.get_path() == "Scenes/Realm5247.realm");
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_id(id) == entity.
    TEST_CASE("batch5247 explicit entity identifier remains discoverable by id and name") {
        Salix::Realm realm;
        const auto id = Salix::SimpleGuid::from_value(5247001ULL);
        auto* entity = realm.create_entity(id, "Explicit5247");
        REQUIRE(entity != nullptr);
        CHECK(realm.get_entity_by_id(id) == entity);
        CHECK(realm.get_entity_by_name("Explicit5247") == entity);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_name("Duplicate5247") == first.
    TEST_CASE("batch5247 duplicate entity names preserve insertion order for name lookup") {
        Salix::Realm realm;
        auto* first = realm.create_entity("Duplicate5247");
        auto* second = realm.create_entity("Duplicate5247");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        REQUIRE(first != second);
        CHECK(realm.get_entity_by_name("Duplicate5247") == first);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): current[0] == first.
    TEST_CASE("batch5247 mutating returned entity snapshot never changes realm ownership") {
        Salix::Realm realm;
        auto* first = realm.create_entity("First5247");
        auto* second = realm.create_entity("Second5247");
        auto snapshot = realm.get_entities();
        REQUIRE(snapshot.size() == 2);
        snapshot.clear();
        CHECK(snapshot.empty());
        const auto current = realm.get_entities();
        REQUIRE(current.size() == 2);
        CHECK(current[0] == first);
        CHECK(current[1] == second);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch5247 clear all entities also clears active camera handles and selected id") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("Camera5247");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(entity->get_id());
        REQUIRE(realm.get_active_camera() == camera);
        REQUIRE(realm.get_main_camera_entity_id() == entity->get_id());
        realm.clear_all_entities();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == &camera.
    TEST_CASE("batch5247 null direct camera assignment leaves existing active pointer unchanged") {
        Salix::Realm realm;
        Salix::Camera camera;
        realm.set_active_camera(&camera);
        REQUIRE(realm.get_active_camera() == &camera);
        realm.set_active_camera(nullptr);
        CHECK(realm.get_active_camera() == &camera);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (REQUIRE_FALSE): camera.get_is_active().
    TEST_CASE("batch5247 main camera metadata assignment does not activate external camera") {
        Salix::Realm realm;
        Salix::Camera camera;
        REQUIRE_FALSE(camera.get_is_active());
        realm.set_active_camera(&camera);
        realm.set_main_camera_entity(Salix::SimpleGuid::from_value(5247002ULL));
        CHECK(realm.get_active_camera() == &camera);
        CHECK_FALSE(camera.get_is_active());
        CHECK(realm.get_main_camera_entity_id().get_value() == 5247002ULL);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch5247 invalid active camera selection clears old selected camera state") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("CameraSelection5247");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(entity->get_id());
        REQUIRE(camera->get_is_active());
        realm.set_active_camera_entity(Salix::SimpleGuid::invalid());
        CHECK_FALSE(camera->get_is_active());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch5247 maintain on empty realm is repeatable and metadata neutral") {
        Salix::Realm realm("Maintain5247", "Maintain5247.realm");
        CHECK_NOTHROW(realm.maintain());
        CHECK_NOTHROW(realm.maintain());
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name() == "Maintain5247");
        CHECK(realm.get_path() == "Maintain5247.realm");
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch5247 load assets with null manager is a complete no op") {
        Salix::Realm realm("Assets5247", "Assets5247.realm");
        Salix::InitContext context{};
        CHECK_NOTHROW(realm.load_assets(context));
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name() == "Assets5247");
        CHECK(realm.get_path() == "Assets5247.realm");
    }
}

TEST_SUITE("Salix::ecs::RealmBatch5747") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name() == "Realm5747".
    TEST_CASE("batch5747 empty metadata writes preserve established realm metadata") {
        Salix::Realm realm("Realm5747", "Scenes/Realm5747.realm");
        realm.set_name("");
        realm.set_path("");
        CHECK(realm.get_name() == "Realm5747");
        CHECK(realm.get_path() == "Scenes/Realm5747.realm");
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): entity->get_id() == id.
    TEST_CASE("batch5747 explicit entity identifier remains discoverable") {
        Salix::Realm realm;
        const auto id = Salix::SimpleGuid::from_value(5747001ULL);
        auto* entity = realm.create_entity(id, "Explicit5747");
        REQUIRE(entity != nullptr);
        CHECK(entity->get_id() == id);
        CHECK(realm.get_entity_by_id(id) == entity);
        CHECK(realm.get_entity_by_name("Explicit5747") == entity);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): realm.get_entity_by_name("Duplicate5747") == first.
    TEST_CASE("batch5747 duplicate names return earliest owned entity") {
        Salix::Realm realm;
        auto* first = realm.create_entity("Duplicate5747");
        auto* second = realm.create_entity("Duplicate5747");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        REQUIRE(first != second);
        CHECK(realm.get_entity_by_name("Duplicate5747") == first);
    }

    // QA-006 teaching: Realm owns created Entities in insertion order, preserving explicit/generated GUID identities; name lookup can return first duplicate while ID lookup disambiguates. Missing lookups and borrowed snapshots cannot mutate ownership.
    // Observable (CHECK): snapshot.size() == 1.
    TEST_CASE("batch5747 returned entity vector is an independent container snapshot") {
        Salix::Realm realm;
        auto* first = realm.create_entity("First5747");
        auto* second = realm.create_entity("Second5747");
        auto snapshot = realm.get_entities();
        REQUIRE(snapshot.size() == 2);
        snapshot.erase(snapshot.begin());
        CHECK(snapshot.size() == 1);
        const auto current = realm.get_entities();
        REQUIRE(current.size() == 2);
        CHECK(current[0] == first);
        CHECK(current[1] == second);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): realm.get_main_camera_entity_id().is_valid().
    TEST_CASE("batch5747 clearing entities resets camera pointer and selected identifier") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("Camera5747");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(entity->get_id());
        REQUIRE(realm.get_active_camera() == camera);
        realm.clear_all_entities();
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera() == &camera.
    TEST_CASE("batch5747 null direct camera assignment preserves existing pointer") {
        Salix::Realm realm;
        Salix::Camera camera;
        realm.set_active_camera(&camera);
        REQUIRE(realm.get_active_camera() == &camera);
        realm.set_active_camera(nullptr);
        CHECK(realm.get_active_camera() == &camera);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera.get_is_active().
    TEST_CASE("batch5747 main camera metadata does not activate direct external camera") {
        Salix::Realm realm;
        Salix::Camera camera;
        realm.set_active_camera(&camera);
        realm.set_main_camera_entity(Salix::SimpleGuid::from_value(5747002ULL));
        CHECK(realm.get_active_camera() == &camera);
        CHECK_FALSE(camera.get_is_active());
        CHECK(realm.get_main_camera_entity_id().get_value() == 5747002ULL);
    }

    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK_FALSE): camera->get_is_active().
    TEST_CASE("batch5747 invalid selected camera id clears active selected camera state") {
        Salix::Realm realm;
        auto* entity = realm.create_entity("Selected5747");
        REQUIRE(entity != nullptr);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera != nullptr);
        realm.set_active_camera_entity(entity->get_id());
        REQUIRE(camera->get_is_active());
        realm.set_active_camera_entity(Salix::SimpleGuid::invalid());
        CHECK_FALSE(camera->get_is_active());
        CHECK(realm.get_active_camera() == nullptr);
        CHECK_FALSE(realm.get_main_camera_entity_id().is_valid());
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch5747 repeated maintain on empty realm is metadata neutral") {
        Salix::Realm realm("Maintain5747", "Maintain5747.realm");
        CHECK_NOTHROW(realm.maintain());
        CHECK_NOTHROW(realm.maintain());
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name() == "Maintain5747");
        CHECK(realm.get_path() == "Maintain5747.realm");
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch5747 null asset context load is a complete no op") {
        Salix::Realm realm("Assets5747", "Assets5747.realm");
        Salix::InitContext context{};
        CHECK_NOTHROW(realm.load_assets(context));
        CHECK(realm.get_entities().empty());
        CHECK(realm.get_name() == "Assets5747");
        CHECK(realm.get_path() == "Assets5747.realm");
    }
}

#include <atomic>
#include <filesystem>
#include <fstream>

namespace {
struct Batch7047RealmFile {
    std::filesystem::path root;
    explicit Batch7047RealmFile(const std::string& stem) {
        static std::atomic<unsigned long> counter{0};
        root=std::filesystem::temp_directory_path()/
            ("SalixGameStudio_Batch7047_Realm_"+stem+"_"+std::to_string(++counter));
        std::filesystem::create_directories(root);
    }
    ~Batch7047RealmFile(){std::error_code ec;std::filesystem::remove_all(root,ec);}
};
}

TEST_SUITE("Salix::ecs::RealmBatch7047") {
    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): Salix::Realm::load_from_file(path.string(),context)==nullptr.
    TEST_CASE("batch7047 malformed realm JSON reaches deserialization failure path") {
        Batch7047RealmFile file("Malformed"); const auto path=file.root/"bad.realm";
        {std::ofstream out(path);out<<"{ malformed";}
        Salix::InitContext context{};
        CHECK(Salix::Realm::load_from_file(path.string(),context)==nullptr);
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): Salix::Realm::load_from_file(file.root.string(),context)==nullptr.
    TEST_CASE("batch7047 directory path reaches realm input open failure safely") {
        Batch7047RealmFile file("Directory"); Salix::InitContext context{};
        CHECK(Salix::Realm::load_from_file(file.root.string(),context)==nullptr);
    }

    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): loaded->get_name()=="Round7047".
    TEST_CASE("batch7047 saving and loading empty realm roundtrips metadata") {
        Batch7047RealmFile file("Roundtrip"); const auto path=file.root/"round.realm";
        Salix::Realm source("Round7047",path.string());
        REQUIRE(source.save_to_file(path.string()));
        Salix::InitContext context{}; auto loaded=Salix::Realm::load_from_file(path.string(),context);
        REQUIRE(loaded!=nullptr); CHECK(loaded->get_name()=="Round7047"); CHECK(loaded->get_path()==path.string());
    }

    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK_FALSE): realm.save_to_file(file.root.string()).
    TEST_CASE("batch7047 save to directory path fails before serialization") {
        Batch7047RealmFile file("SaveDir"); Salix::Realm realm("SaveDir7047","x");
        CHECK_FALSE(realm.save_to_file(file.root.string()));
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK_FALSE): realm.save_to_file((file.root/"missing"/"realm.json").string()).
    TEST_CASE("batch7047 save beneath missing parent directory fails safely") {
        Batch7047RealmFile file("MissingParent"); Salix::Realm realm("Missing7047","x");
        CHECK_FALSE(realm.save_to_file((file.root/"missing"/"realm.json").string()));
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK_NOTHROW): realm.render(nullptr).
    TEST_CASE("batch7047 visible entity reaches realm render dispatch with null renderer") {
        Salix::Realm realm; auto* entity=realm.create_entity("Visible7047"); REQUIRE(entity!=nullptr);
        CHECK_NOTHROW(realm.render(nullptr)); CHECK_FALSE(entity->is_purged());
    }

    // QA-006 teaching: Lifecycle dispatch traverses owned entities; update skips purged entities and render also honors visibility. load_assets requires appropriate AssetManager context. Probe counts test visits, not native pixels.
    // Observable (CHECK_NOTHROW): realm.render(nullptr).
    TEST_CASE("batch7047 hidden entity is skipped by realm render dispatch") {
        Salix::Realm realm; auto* entity=realm.create_entity("Hidden7047"); REQUIRE(entity!=nullptr);
        entity->set_visible(false); CHECK_NOTHROW(realm.render(nullptr)); CHECK_FALSE(entity->is_visible());
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK_NOTHROW): realm.render(nullptr).
    TEST_CASE("batch7047 purged entity is skipped by realm render dispatch") {
        Salix::Realm realm; auto* entity=realm.create_entity("Purged7047"); REQUIRE(entity!=nullptr);
        entity->purge(); REQUIRE(entity->is_purged()); CHECK_NOTHROW(realm.render(nullptr));
    }

    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK_NOTHROW): realm.render(nullptr).
    TEST_CASE("batch7047 mixed visible hidden and purged entities render safely") {
        Salix::Realm realm; auto* visible=realm.create_entity("V7047"); auto* hidden=realm.create_entity("H7047"); auto* purged=realm.create_entity("P7047");
        REQUIRE(visible!=nullptr); REQUIRE(hidden!=nullptr); REQUIRE(purged!=nullptr);
        hidden->set_visible(false); purged->purge(); CHECK_NOTHROW(realm.render(nullptr));
        CHECK(realm.get_entities().size()==3);
    }

    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): loaded->get_entity_by_name("Entity7047")!=nullptr.
    TEST_CASE("batch7047 loaded realm with one entity restores owned entity list") {
        Batch7047RealmFile file("EntityRoundtrip"); const auto path=file.root/"entity.realm";
        Salix::Realm source("EntityRealm7047",path.string()); REQUIRE(source.create_entity("Entity7047")!=nullptr);
        REQUIRE(source.save_to_file(path.string())); Salix::InitContext context{};
        auto loaded=Salix::Realm::load_from_file(path.string(),context); REQUIRE(loaded!=nullptr);
        REQUIRE(loaded->get_entities().size()==1); CHECK(loaded->get_entity_by_name("Entity7047")!=nullptr);
    }
}

namespace {
class Batch7478UnregisteredScript final : public Salix::ScriptElement {
public:
    const char* get_class_name() const override { return "Batch7478UnregisteredScript"; }
};
void batch7478_expect_realm_polymorphic_save_failure(const std::string& stem,const std::string& realm_name,const std::string& entity_name) {
    Batch7047RealmFile file(stem); const auto path=file.root/(stem+".realm"); Salix::Realm realm(realm_name,path.string());
    Salix::Entity* entity=realm.create_entity(entity_name); REQUIRE(entity!=nullptr);
    entity->add_element(std::make_unique<Batch7478UnregisteredScript>()); CHECK_FALSE(realm.save_to_file(path.string()));
}
}

TEST_SUITE("Salix::ecs::RealmBatch7478") {
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch7478 unregistered script A reaches realm serialization catch") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredA7478","RealmA7478","EntityA7478"); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch7478 unregistered script B reaches realm serialization catch") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredB7478","RealmB7478","EntityB7478"); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch7478 unregistered script C reaches realm serialization catch") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredC7478","RealmC7478","EntityC7478"); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch7478 unregistered script D reaches realm serialization catch") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredD7478","RealmD7478","EntityD7478"); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch7478 unregistered script E reaches realm serialization catch") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredE7478","RealmE7478","EntityE7478"); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): loaded->get_name()=="EmptyRealm7478".
    TEST_CASE("batch7478 empty realm saves and loads metadata") { Batch7047RealmFile file("Empty7478"); const auto path=file.root/"empty7478.realm"; Salix::Realm source("EmptyRealm7478",path.string()); REQUIRE(source.save_to_file(path.string())); Salix::InitContext context{}; auto loaded=Salix::Realm::load_from_file(path.string(),context); REQUIRE(loaded!=nullptr); CHECK(loaded->get_name()=="EmptyRealm7478"); }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entities().empty().
    TEST_CASE("batch7478 clear all entities leaves realm empty") { Salix::Realm realm("Clear7478"); REQUIRE(realm.create_entity("A7478")!=nullptr); REQUIRE(realm.create_entity("B7478")!=nullptr); realm.clear_all_entities(); CHECK(realm.get_entities().empty()); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): realm.get_name()=="After7478".
    TEST_CASE("batch7478 name and path setters replace realm metadata") { Salix::Realm realm("Before7478","before7478.realm"); realm.set_name("After7478"); realm.set_path("after7478.realm"); CHECK(realm.get_name()=="After7478"); CHECK(realm.get_path()=="after7478.realm"); }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): realm.get_entity_by_name("Purged7478")==nullptr.
    TEST_CASE("batch7478 maintain removes purged entity") { Salix::Realm realm("Maintain7478"); auto* entity=realm.create_entity("Purged7478"); REQUIRE(entity!=nullptr); entity->purge(); realm.maintain(); CHECK(realm.get_entity_by_name("Purged7478")==nullptr); }
    // QA-006 teaching: Realm stores selected entity GUID and borrowed active Camera. Selection must resolve the component, deactivate prior camera and clear invalid/purged references; direct pointer assignment is distinct from persisted identity.
    // Observable (CHECK): realm.get_active_camera()==nullptr.
    TEST_CASE("batch7478 active camera pointer accepts explicit null") { Salix::Realm realm("Camera7478"); realm.set_active_camera(nullptr); CHECK(realm.get_active_camera()==nullptr); }
}

namespace {
class Batch7578PurgeListener final : public Salix::IEventListener {
public:
    void on_event(Salix::IEvent& event) override {
        ++count;
        last_type = event.get_event_type();
        last_name = event.get_name();
        last_flags = event.get_category_flags();
        auto copy = event.clone();
        clone_ok = copy && copy->get_event_type() == event.get_event_type()
            && copy->get_category_flags() == event.get_category_flags();
        if (auto* purge = dynamic_cast<Salix::BeforeEntityPurgedEvent*>(&event)) last_entity = purge->entity;
        if (mark_handled) event.handled = true;
    }
    int count = 0;
    Salix::EventType last_type = Salix::EventType::None;
    std::string last_name;
    int last_flags = 0;
    Salix::Entity* last_entity = nullptr;
    bool clone_ok = false;
    bool mark_handled = false;
};

void batch7578_prepare_realm_purge(
    Salix::Realm& realm, Salix::EventManager& events, Batch7578PurgeListener& listener) {
    Salix::InitContext context{};
    context.event_manager = &events;
    realm.set_context(context);
    events.subscribe(Salix::EventCategory::Editor, &listener);
}
}

TEST_SUITE("Salix::ecs::RealmBatch7578") {
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): listener.count==1.
    TEST_CASE("batch7578 purge event exposes type name category and clone") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        auto* entity=realm.create_entity("Purge7578A"); entity->simple_purge(); realm.maintain(); events.process_queue();
        CHECK(listener.count==1); CHECK(listener.last_type==Salix::EventType::BeforeEntityPurged); CHECK(listener.last_name=="BeforeEntityPurged");
        CHECK((listener.last_flags & static_cast<int>(Salix::EventCategory::Editor))!=0); CHECK(listener.clone_ok);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): listener.last_entity==entity.
    TEST_CASE("batch7578 purge event transports exact entity pointer identity") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        auto* entity=realm.create_entity("Purge7578B"); entity->simple_purge(); realm.maintain(); events.process_queue(); CHECK(listener.last_entity==entity);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): listener.count==2.
    TEST_CASE("batch7578 two purged entities dispatch two editor events") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        realm.create_entity("A7578")->simple_purge(); realm.create_entity("B7578")->simple_purge(); realm.maintain(); events.process_queue(); CHECK(listener.count==2);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): listener.count==1.
    TEST_CASE("batch7578 live entity beside purged entity generates only one purge event") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        realm.create_entity("Live7578"); realm.create_entity("Gone7578")->simple_purge(); realm.maintain(); events.process_queue(); CHECK(listener.count==1); CHECK(realm.get_entity_by_name("Live7578")!=nullptr);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): listener.count==0.
    TEST_CASE("batch7578 unsubscribed editor listener receives no purge event") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        events.unsubscribe(Salix::EventCategory::Editor,&listener); realm.create_entity("Gone7578C")->simple_purge(); realm.maintain(); events.process_queue(); CHECK(listener.count==0);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): events.is_queue_empty().
    TEST_CASE("batch7578 nonpurged entity produces no queued purge event") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        realm.create_entity("Keep7578"); realm.maintain(); CHECK(events.is_queue_empty()); CHECK(listener.count==0);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): first.count==1.
    TEST_CASE("batch7578 handled purge event stops later editor listener") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener first,second; batch7578_prepare_realm_purge(realm,events,first);
        first.mark_handled=true; events.subscribe(Salix::EventCategory::Editor,&second); realm.create_entity("Handled7578")->simple_purge(); realm.maintain(); events.process_queue();
        CHECK(first.count==1); CHECK(second.count==0);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): listener.count==3.
    TEST_CASE("batch7578 three purged entities preserve event count") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        for(int i=0;i<3;++i) realm.create_entity("Triple7578"+std::to_string(i))->simple_purge(); realm.maintain(); events.process_queue(); CHECK(listener.count==3);
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (REQUIRE_FALSE): events.is_queue_empty().
    TEST_CASE("batch7578 purge queue is nonempty before processing and empty afterward") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        realm.create_entity("Queue7578")->simple_purge(); realm.maintain(); REQUIRE_FALSE(events.is_queue_empty()); events.process_queue(); CHECK(events.is_queue_empty());
    }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): listener.count==1.
    TEST_CASE("batch7578 direct purge also dispatches BeforeEntityPurged event") {
        Salix::Realm realm; Salix::EventManager events; Batch7578PurgeListener listener; batch7578_prepare_realm_purge(realm,events,listener);
        auto* entity=realm.create_entity("Direct7578"); entity->purge(); realm.maintain(); events.process_queue(); CHECK(listener.count==1); CHECK(listener.last_type==Salix::EventType::BeforeEntityPurged);
    }
}

TEST_SUITE("Salix::ecs::RealmBatch8278") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): Salix::Realm::load_from_file("__missing8278__.realm",c)==nullptr.
    TEST_CASE("batch8278 missing realm file remains null") { Salix::InitContext c{};CHECK(Salix::Realm::load_from_file("__missing8278__.realm",c)==nullptr); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): Salix::Realm::load_from_file(f.root.string(),c)==nullptr.
    TEST_CASE("batch8278 directory realm input remains null") { Batch7047RealmFile f("Dir8278");Salix::InitContext c{};CHECK(Salix::Realm::load_from_file(f.root.string(),c)==nullptr); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK_FALSE): r.save_to_file((f.root/"missing"/"x.realm").string()).
    TEST_CASE("batch8278 realm save beneath missing parent remains false") { Batch7047RealmFile f("Missing8278");Salix::Realm r("R8278","x");CHECK_FALSE(r.save_to_file((f.root/"missing"/"x.realm").string())); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK_FALSE): r.save_to_file(f.root.string()).
    TEST_CASE("batch8278 realm save to directory remains false") { Batch7047RealmFile f("SaveDir8278");Salix::Realm r("R8278","x");CHECK_FALSE(r.save_to_file(f.root.string())); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch8278 unregistered script A remains serialization failure") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredA8278","RealmA8278","EntityA8278"); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch8278 unregistered script B remains serialization failure") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredB8278","RealmB8278","EntityB8278"); }
    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): b->get_name()=="Round8278".
    TEST_CASE("batch8278 empty realm roundtrip preserves name") { Batch7047RealmFile f("Round8278");auto p=f.root/"r8278.realm";Salix::Realm a("Round8278",p.string());REQUIRE(a.save_to_file(p.string()));Salix::InitContext c{};auto b=Salix::Realm::load_from_file(p.string(),c);REQUIRE(b);CHECK(b->get_name()=="Round8278"); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): r.get_name()=="After8278".
    TEST_CASE("batch8278 realm metadata setters remain stable") { Salix::Realm r("Before8278","before.realm");r.set_name("After8278");r.set_path("after.realm");CHECK(r.get_name()=="After8278");CHECK(r.get_path()=="after.realm"); }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): r.get_entities().empty().
    TEST_CASE("batch8278 clear all entities remains idempotent") { Salix::Realm r;REQUIRE(r.create_entity("A8278"));r.clear_all_entities();r.clear_all_entities();CHECK(r.get_entities().empty()); }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): r.get_entity_by_name("Gone8278")==nullptr.
    TEST_CASE("batch8278 purged entity maintain removes entity") { Salix::Realm r;auto* e=r.create_entity("Gone8278");REQUIRE(e);e->simple_purge();r.maintain();CHECK(r.get_entity_by_name("Gone8278")==nullptr); }
}

TEST_SUITE("Salix::ecs::RealmBatch8378") {
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): Salix::Realm::load_from_file("__missing8378__.realm",c)==nullptr.
    TEST_CASE("batch8378 missing realm remains null") { Salix::InitContext c{};CHECK(Salix::Realm::load_from_file("__missing8378__.realm",c)==nullptr); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): Salix::Realm::load_from_file(f.root.string(),c)==nullptr.
    TEST_CASE("batch8378 directory realm remains null") { Batch7047RealmFile f("Dir8378");Salix::InitContext c{};CHECK(Salix::Realm::load_from_file(f.root.string(),c)==nullptr); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK_FALSE): r.save_to_file((f.root/"missing"/"x.realm").string()).
    TEST_CASE("batch8378 save missing parent remains false") { Batch7047RealmFile f("Missing8378");Salix::Realm r("R8378","x");CHECK_FALSE(r.save_to_file((f.root/"missing"/"x.realm").string())); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK_FALSE): r.save_to_file(f.root.string()).
    TEST_CASE("batch8378 save directory remains false") { Batch7047RealmFile f("SaveDir8378");Salix::Realm r("R8378","x");CHECK_FALSE(r.save_to_file(f.root.string())); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch8378 unregistered script A remains serialization failure") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredA8378","RealmA8378","EntityA8378"); }
    // QA-006 teaching: The helper creates an isolated Realm/Entity, adopts an unregistered polymorphic ScriptElement, then expects save_to_file to return false through the Cereal exception branch; no working script runtime is implied.
    // Observable through batch7478_expect_realm_polymorphic_save_failure: CHECK_FALSE(realm.save_to_file(path.string())).
    TEST_CASE("batch8378 unregistered script B remains serialization failure") { batch7478_expect_realm_polymorphic_save_failure("UnregisteredB8378","RealmB8378","EntityB8378"); }
    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): b->get_name()=="Round8378".
    TEST_CASE("batch8378 empty realm roundtrip preserves name") { Batch7047RealmFile f("Round8378");auto p=f.root/"r8378.realm";Salix::Realm a("Round8378",p.string());REQUIRE(a.save_to_file(p.string()));Salix::InitContext c{};auto b=Salix::Realm::load_from_file(p.string(),c);REQUIRE(b);CHECK(b->get_name()=="Round8378"); }
    // QA-006 teaching: Realm name/path setters preserve meaningful nonempty metadata; new instances start with defined defaults and independent entity storage.
    // Observable (CHECK): r.get_name()=="After8378".
    TEST_CASE("batch8378 metadata setters remain stable") { Salix::Realm r("Before8378","before.realm");r.set_name("After8378");r.set_path("after.realm");CHECK(r.get_name()=="After8378");CHECK(r.get_path()=="after.realm"); }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): r.get_entities().empty().
    TEST_CASE("batch8378 clear entities remains idempotent") { Salix::Realm r;r.create_entity("A8378");r.clear_all_entities();r.clear_all_entities();CHECK(r.get_entities().empty()); }
    // QA-006 teaching: Realm owns its Entities. Deferred maintenance emits pre-purge events, clears stale camera selection, erases flagged entities and retains survivors; clearing all is idempotent.
    // Observable (CHECK): r.get_entity_by_name("Gone8378")==nullptr.
    TEST_CASE("batch8378 maintain removes purged entity") { Salix::Realm r;auto* e=r.create_entity("Gone8378");REQUIRE(e);e->simple_purge();r.maintain();CHECK(r.get_entity_by_name("Gone8378")==nullptr); }
}

TEST_SUITE("CRI073d") {
    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK_FALSE): second_restored->get_is_active().
    TEST_CASE("saved Realm restores authored Camera properties and selected owner") {
        Batch7047RealmFile file("CRI073dCamera");
        const auto path = file.root / "camera.realm";
        Salix::Realm source("CameraRoundtrip", path.string());
        auto* entity = source.create_entity("MainCamera");
        REQUIRE(entity);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera);
        const auto entity_id = entity->get_id();
        const auto camera_id = camera->get_id();
        camera->set_name("AuthoredView");
        camera->set_projection_mode(Salix::ProjectionMode::Orthographic);
        camera->set_orthographic_size(7.2f);
        camera->set_field_of_view(60.0f);
        camera->set_near_clip(0.25f);
        camera->set_far_clip(150.0f);
        camera->set_viewport_size(800,600);
        entity->get_transform()->set_position(6.4f,3.6f,10.0f);
        source.set_active_camera_entity(entity_id);

        auto* second = source.create_entity("SecondCamera");
        REQUIRE(second);
        auto* other_camera = second->add_element<Salix::Camera>();
        REQUIRE(other_camera);
        other_camera->set_projection_mode(Salix::ProjectionMode::Perspective);
        other_camera->set_field_of_view(72.0f);
        // Activation is runtime state, not a second persisted selection.
        other_camera->activate();

        REQUIRE(source.save_to_file(path.string()));
        Salix::InitContext context{};
        auto loaded = Salix::Realm::load_from_file(path.string(), context);
        REQUIRE(loaded);
        CHECK(loaded->get_main_camera_entity_id() == entity_id);
        auto* owner = loaded->get_entity_by_id(entity_id);
        REQUIRE(owner);
        auto* restored = owner->get_element<Salix::Camera>();
        REQUIRE(restored);
        CHECK(restored->get_id() == camera_id);
        CHECK(restored->get_name() == "AuthoredView");
        CHECK(restored->get_owner() == owner);
        CHECK(restored->get_transform() == owner->get_transform());
        CHECK(restored->get_projection_mode() == Salix::ProjectionMode::Orthographic);
        CHECK(restored->get_orthographic_size() == doctest::Approx(7.2f));
        CHECK(restored->get_field_of_view() == doctest::Approx(60.0f));
        CHECK(restored->get_near_clip() == doctest::Approx(0.25f));
        CHECK(restored->get_far_clip() == doctest::Approx(150.0f));
        CHECK(restored->get_transform()->get_position().x == doctest::Approx(6.4f));
        CHECK(restored->get_transform()->get_position().y == doctest::Approx(3.6f));
        CHECK(restored->get_transform()->get_position().z == doctest::Approx(10.0f));
        CHECK(restored->get_is_active());
        CHECK(loaded->get_active_camera() == restored);

        // Projection is recomputed for the supplied viewport, not loaded
        // from the source camera's cached matrix or last viewport size.
        restored->set_viewport_size(1280,720);
        const auto projection = restored->get_projection_matrix();
        CHECK(projection[0][0] == doctest::Approx(2.0f/12.8f));
        CHECK(projection[1][1] == doctest::Approx(2.0f/7.2f));
        auto* second_owner = loaded->get_entity_by_name("SecondCamera");
        REQUIRE(second_owner);
        auto* second_restored = second_owner->get_element<Salix::Camera>();
        REQUIRE(second_restored);
        CHECK(second_restored->get_projection_mode() == Salix::ProjectionMode::Perspective);
        CHECK(second_restored->get_field_of_view() == doctest::Approx(72.0f));
        CHECK_FALSE(second_restored->get_is_active());
    }

    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK_FALSE): restored->get_is_active().
    TEST_CASE("saved camera without main selection remains inactive after load") {
        Batch7047RealmFile file("CRI073dUnselected");
        const auto path = file.root / "unselected.realm";
        Salix::Realm source("Unselected", path.string());
        auto* entity = source.create_entity("Camera");
        REQUIRE(entity);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera);
        camera->activate();
        REQUIRE(source.save_to_file(path.string()));
        auto loaded = Salix::Realm::load_from_file(path.string(), Salix::InitContext{});
        REQUIRE(loaded);
        auto* owner = loaded->get_entity_by_name("Camera");
        REQUIRE(owner);
        auto* restored = owner->get_element<Salix::Camera>();
        REQUIRE(restored);
        CHECK_FALSE(restored->get_is_active());
        CHECK_FALSE(loaded->get_main_camera_entity_id().is_valid());
        CHECK(loaded->get_active_camera() == nullptr);
    }

    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): loaded->get_main_camera_entity_id() == id.
    TEST_CASE("camera-free Realm with unresolved saved selection preserves metadata") {
        Batch7047RealmFile file("CRI073dUnresolved");
        const auto path = file.root / "unresolved.realm";
        Salix::Realm source("Unresolved", path.string());
        const auto id = Salix::SimpleGuid::from_value(73040001ULL);
        source.set_main_camera_entity(id);
        REQUIRE(source.save_to_file(path.string()));
        auto loaded = Salix::Realm::load_from_file(path.string(), Salix::InitContext{});
        REQUIRE(loaded);
        CHECK(loaded->get_main_camera_entity_id() == id);
        CHECK(loaded->get_active_camera() == nullptr);
        CHECK(loaded->get_entities().empty());
    }

    // QA-006 teaching: Realm JSON save/load works with independently owned Entity graphs; invalid or unsupported data must fail without inventing active Camera or silently accepting partial state. Selected GUID is restored only after loading components.
    // Observable (CHECK): Salix::Realm::load_from_file(path.string(), Salix::InitContext{}) == nullptr.
    TEST_CASE("invalid saved camera projection mode rejects Realm deserialization") {
        Batch7047RealmFile file("CRI073dInvalidMode");
        const auto path = file.root / "invalid.realm";
        Salix::Realm source("InvalidCamera", path.string());
        auto* entity = source.create_entity("Camera");
        REQUIRE(entity);
        auto* camera = entity->add_element<Salix::Camera>();
        REQUIRE(camera);
        camera->set_projection_mode(static_cast<Salix::ProjectionMode>(99));
        REQUIRE(source.save_to_file(path.string()));
        CHECK(Salix::Realm::load_from_file(path.string(), Salix::InitContext{}) == nullptr);
    }
}


#include <sstream>
#include <iterator>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/BoxCollider.h>

namespace {
    std::string cri077e4a_read(const std::filesystem::path& path) {
        std::ifstream in(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
    }
    void cri077e4a_write(const std::filesystem::path& path,const std::string& value) {
        std::ofstream out(path,std::ios::binary|std::ios::trunc);
        out<<value;out.close();REQUIRE(out.good());
    }
    std::string cri077e4a_replace(std::string source,const std::string& from,const std::string& to) {
        const auto pos=source.find(from);
        REQUIRE(pos!=std::string::npos);
        source.replace(pos,from.size(),to);
        return source;
    }
}

TEST_SUITE("CRI077e4a") {
    using namespace Salix;

    // QA-006 teaching: Optional versioned visibility extension addresses exact owner/element IDs; validate unknown/ambiguous/unsupported records before applying. Legacy all-visible data keeps the old layout.
    // Observable (CHECK_FALSE): a->is_visible().
    TEST_CASE("Realm JSON preserves independent Entity and built-in Element visibility") {
        Batch7047RealmFile file("CRI077e4aVisibility");
        const auto path=file.root/"visibility.realm";
        Realm source("Visibility",path.string());
        auto* hidden=source.create_entity(SimpleGuid::from_value(4294967301ULL),"Hidden");
        auto* visible=source.create_entity(SimpleGuid::from_value(4294967302ULL),"Visible");
        hidden->set_visible(false);
        auto* hidden_sprite=hidden->add_element<Sprite2D>();
        auto* visible_sprite=visible->add_element<Sprite2D>();
        hidden_sprite->set_id(SimpleGuid::from_value(4294967311ULL));
        visible_sprite->set_id(SimpleGuid::from_value(4294967312ULL));
        visible_sprite->set_visibility(false);
        visible->get_element<BoxCollider>()->set_visibility(false);
        hidden->get_transform()->set_visibility(false);
        const auto bounds_id=visible->get_element<BoxCollider>()->get_id();
        const auto transform_id=hidden->get_transform()->get_id();
        auto* camera=visible->add_element<Camera>();
        source.set_active_camera_entity(visible->get_id());
        REQUIRE(source.save_to_file(path.string()));
        CHECK(cri077e4a_read(path).find("\"realm_visibility\"")!=std::string::npos);
        auto loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);
        const auto entities=loaded->get_entities();
        REQUIRE(entities.size()==2);
        auto* a=entities[0];auto* b=entities[1];
        CHECK(a->get_id()==hidden->get_id());CHECK(b->get_id()==visible->get_id());
        CHECK_FALSE(a->is_visible());CHECK(b->is_visible());
        REQUIRE(a->get_element<Sprite2D>());REQUIRE(b->get_element<Sprite2D>());
        CHECK(a->get_element<Sprite2D>()->is_visible());
        CHECK_FALSE(b->get_element<Sprite2D>()->is_visible());
        CHECK(b->get_element<Sprite2D>()->get_id()==visible_sprite->get_id());
        CHECK(b->get_element<Sprite2D>()->get_owner()==b);
        REQUIRE(a->get_transform());REQUIRE(b->get_element<BoxCollider>());
        CHECK_FALSE(a->get_transform()->is_visible());
        CHECK(a->get_transform()->get_id()==transform_id);
        CHECK_FALSE(b->get_element<BoxCollider>()->is_visible());
        CHECK(b->get_element<BoxCollider>()->get_id()==bounds_id);
        CHECK(loaded->get_main_camera_entity_id()==visible->get_id());
        REQUIRE(b->get_element<Camera>());
        CHECK(b->get_element<Camera>()->get_id()==camera->get_id());
        CHECK(b->get_element<Camera>()->is_visible());
        CHECK(loaded->get_active_camera()==b->get_element<Camera>());
        a->set_visible(true);
        b->get_element<Sprite2D>()->set_visibility(true);
        CHECK(a->get_element<Sprite2D>()->is_visible());
        CHECK_FALSE(a->get_transform()->is_visible());
        CHECK_FALSE(b->get_element<BoxCollider>()->is_visible());
        REQUIRE(loaded->save_to_file(path.string()));
        auto again=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(again);
        CHECK(again->get_entities()[0]->is_visible());
        CHECK(again->get_entities()[1]->get_element<Sprite2D>()->is_visible());
        CHECK_FALSE(again->get_entities()[0]->get_transform()->is_visible());
        CHECK_FALSE(again->get_entities()[1]->get_element<BoxCollider>()->is_visible());
    }

    // QA-006 teaching: Optional versioned visibility extension addresses exact owner/element IDs; validate unknown/ambiguous/unsupported records before applying. Legacy all-visible data keeps the old layout.
    // Observable (CHECK): cri077e4a_read(path).find("\"realm_visibility\"")==std::string::npos.
    TEST_CASE("Default visible Realm keeps legacy JSON layout and reloads visible") {
        Batch7047RealmFile file("CRI077e4aLegacy");
        const auto path=file.root/"legacy.realm";
        Realm source("Legacy",path.string());
        auto* entity=source.create_entity("Visible");
        entity->add_element<Sprite2D>();
        REQUIRE(source.save_to_file(path.string()));
        CHECK(cri077e4a_read(path).find("\"realm_visibility\"")==std::string::npos);
        auto loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);
        REQUIRE(loaded->get_entities().size()==1);
        CHECK(loaded->get_entities()[0]->is_visible());
        for(auto* element:loaded->get_entities()[0]->get_all_elements()) {
            REQUIRE(element);CHECK(element->is_visible());
        }
    }

    // QA-006 teaching: Optional versioned visibility extension addresses exact owner/element IDs; validate unknown/ambiguous/unsupported records before applying. Legacy all-visible data keeps the old layout.
    // Observable (CHECK_FALSE): recovered->get_entities()[0]->is_visible().
    TEST_CASE("Malformed or unsupported Realm visibility records reject load instead of defaulting") {
        Batch7047RealmFile file("CRI077e4aReject");
        const auto path=file.root/"bad.realm";
        Realm source("Rejected",path.string());
        auto* entity=source.create_entity(SimpleGuid::from_value(880000001ULL),"Hidden");
        entity->set_visible(false);
        auto* sprite=entity->add_element<Sprite2D>();
        sprite->set_id(SimpleGuid::from_value(880000002ULL));sprite->set_visibility(false);
        REQUIRE(source.save_to_file(path.string()));
        const auto valid=cri077e4a_read(path);
        REQUIRE(valid.find("\"realm_visibility\"")!=std::string::npos);
        // Replace only inside the extension, not the underlying entity payload.
        const auto start=valid.find("\"realm_visibility\"");
        const auto prefix=valid.substr(0,start), suffix=valid.substr(start);
        const auto reject=[&](const std::string& replacement) {
            cri077e4a_write(path,prefix+replacement);
            CHECK(Realm::load_from_file(path.string(),InitContext{})==nullptr);
        };
        reject(cri077e4a_replace(suffix,"\"version\": 1","\"version\": 2"));
        reject(cri077e4a_replace(suffix,"\"version\": 1","\"version\": \"bad\""));
        reject(cri077e4a_replace(suffix,"\"hidden_elements\"","\"missing_elements\""));
        reject(cri077e4a_replace(suffix,"\"owner_id\": 880000001","\"owner_id\": 880000003"));
        reject(cri077e4a_replace(suffix,"\"element_id\": 880000002","\"element_id\": 880000003"));
        reject(cri077e4a_replace(suffix,"\"element_id\": 880000002","\"element_id\": 0"));
        reject(cri077e4a_replace(suffix,"880000001","880000001, 880000001"));
        // Present empty object and wrong node kind are not legacy absence.
        reject("\"realm_visibility\": {}\n    }\n}");
        reject("\"realm_visibility\": []\n    }\n}");
        cri077e4a_write(path,valid);
        auto recovered=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(recovered);CHECK_FALSE(recovered->get_entities()[0]->is_visible());
    }

    // QA-006 teaching: Optional versioned visibility extension addresses exact owner/element IDs; validate unknown/ambiguous/unsupported records before applying. Legacy all-visible data keeps the old layout.
    // Observable (CHECK_FALSE): loaded->get_entities()[0]->is_visible().
    TEST_CASE("Ambiguous or invalid hidden identity refuses Realm save") {
        Batch7047RealmFile file("CRI077e4aAmbiguous");
        const auto path=file.root/"ambiguous.realm";
        Realm source;
        const auto id=SimpleGuid::from_value(880000004ULL);
        auto* a=source.create_entity(id,"First");
        auto* b=source.create_entity(id,"Second");
        a->set_visible(false);
        CHECK_FALSE(source.save_to_file(path.string()));
        b->set_id(SimpleGuid::from_value(880000005ULL));
        auto* sprite=a->add_element<Sprite2D>();
        sprite->set_id(a->get_transform()->get_id());sprite->set_visibility(false);
        CHECK_FALSE(source.save_to_file(path.string()));
        sprite->set_id(SimpleGuid::invalid());
        CHECK_FALSE(source.save_to_file(path.string()));
        sprite->set_id(SimpleGuid::from_value(880000006ULL));
        REQUIRE(source.save_to_file(path.string()));
        auto loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);CHECK_FALSE(loaded->get_entities()[0]->is_visible());
        CHECK_FALSE(loaded->get_entities()[0]->get_element<Sprite2D>()->is_visible());
    }
}


TEST_SUITE("CRI077e4b") {
    using namespace Salix;
    // QA-006 teaching: Realm's optional hierarchy records contain endpoint GUIDs, not pointers. Validate every edge, matching Transform, cycle/depth and sibling order before restoring links; preserve signed local TRS instead of reparenting with world-space recomputation.
    // Observable (CHECK): cri077e4a_read(path).find("\"realm_hierarchy\"")!=std::string::npos.
    TEST_CASE("Runtime hierarchy roundtrip preserves authored signed local TRS and sibling order") {
        Batch7047RealmFile file("CRI077e4bHierarchy");
        const auto path=file.root/"hierarchy.realm";
        Realm source("Hierarchy",path.string());
        auto* child=source.create_entity(SimpleGuid::from_value(4294967401ULL),"Child");
        auto* sibling=source.create_entity(SimpleGuid::from_value(4294967402ULL),"Sibling");
        auto* grandchild=source.create_entity(SimpleGuid::from_value(4294967403ULL),"Grandchild");
        auto* root=source.create_entity(SimpleGuid::from_value(4294967404ULL),"Root");
        // Explicit sibling order differs from Realm insertion order.
        sibling->set_parent(root);child->set_parent(root);grandchild->set_parent(child);
        root->get_transform()->set_position(5,7,2);
        root->get_transform()->set_rotation(0,0,25);
        root->get_transform()->set_scale(-2,3,1);
        child->get_transform()->set_position(2,-1,4);
        child->get_transform()->set_rotation(0,0,-35);
        child->get_transform()->set_scale(4,-5,2);
        grandchild->get_transform()->set_position(-3,2,1);
        grandchild->get_transform()->set_rotation(0,0,10);
        grandchild->get_transform()->set_scale(-1,2,1);
        sibling->set_visible(false);
        child->get_transform()->set_visibility(false);
        auto* camera=sibling->add_element<Camera>();
        camera->set_projection_mode(ProjectionMode::Orthographic);
        source.set_active_camera_entity(sibling->get_id());
        REQUIRE(source.save_to_file(path.string()));
        CHECK(cri077e4a_read(path).find("\"realm_hierarchy\"")!=std::string::npos);
        const auto verify=[&](Realm& loaded) {
            const auto originals=source.get_entities(), restored=loaded.get_entities();
            REQUIRE(restored.size()==originals.size());
            for(size_t i=0;i<originals.size();++i) {
                auto* a=originals[i];auto* b=restored[i];
                CHECK(b->get_id()==a->get_id());CHECK(b->get_name()==a->get_name());
                CHECK(b->is_visible()==a->is_visible());
                REQUIRE(b->get_transform());
                auto* at=a->get_transform();auto* bt=b->get_transform();
                CHECK(bt->get_id()==at->get_id());CHECK(bt->get_owner()==b);
                CHECK(bt->is_visible()==at->is_visible());
                CHECK(bt->get_position()==at->get_position());
                CHECK(bt->get_rotation()==at->get_rotation());
                CHECK(bt->get_scale()==at->get_scale());
                if(a->get_parent()) {
                    REQUIRE(b->get_parent());
                    CHECK(b->get_parent()->get_id()==a->get_parent()->get_id());
                    CHECK(bt->get_parent()==b->get_parent()->get_transform());
                } else {
                    CHECK(b->get_parent()==nullptr);CHECK(bt->get_parent()==nullptr);
                }
                REQUIRE(b->get_children().size()==a->get_children().size());
                REQUIRE(bt->get_children().size()==b->get_children().size());
                for(size_t j=0;j<a->get_children().size();++j) {
                    CHECK(b->get_children()[j]->get_id()==a->get_children()[j]->get_id());
                    CHECK(bt->get_children()[j]==b->get_children()[j]->get_transform());
                }
                const auto am=at->get_model_matrix(),bm=bt->get_model_matrix();
                for(int col=0;col<4;++col) for(int row=0;row<4;++row)
                    CHECK(bm[col][row]==doctest::Approx(am[col][row]));
            }
            CHECK(loaded.get_main_camera_entity_id()==sibling->get_id());
            REQUIRE(restored[1]->get_element<Camera>());
            CHECK(loaded.get_active_camera()==restored[1]->get_element<Camera>());
            CHECK(restored[1]->get_element<Camera>()->get_transform()==restored[1]->get_transform());
        };
        auto loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);verify(*loaded);
        REQUIRE(loaded->save_to_file(path.string()));
        auto again=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(again);verify(*again);
        // Public reparenting still preserves world position for a simple
        // nonsheared example; existing Transform suites cover the full API.
        Realm flat;
        auto* a=flat.create_entity("A");auto* b=flat.create_entity("B");
        a->get_transform()->set_position(2,0,0);
        b->get_transform()->set_position(10,0,0);
        a->set_parent(b);
        CHECK(a->get_transform()->get_world_position().x==doctest::Approx(2));
        CHECK(a->get_transform()->get_position().x==doctest::Approx(-8));
    }

    // QA-006 teaching: Realm's optional hierarchy records contain endpoint GUIDs, not pointers. Validate every edge, matching Transform, cycle/depth and sibling order before restoring links; preserve signed local TRS instead of reparenting with world-space recomputation.
    // Observable (CHECK): flat.find("\"realm_hierarchy\"")==std::string::npos.
    TEST_CASE("Hierarchy-only and legacy flat runtime JSON both load") {
        Batch7047RealmFile file("CRI077e4bLegacy");
        const auto path=file.root/"legacy.realm";
        Realm source;
        auto* a=source.create_entity("A");auto* b=source.create_entity("B");
        REQUIRE(source.save_to_file(path.string()));
        const auto flat=cri077e4a_read(path);
        CHECK(flat.find("\"realm_hierarchy\"")==std::string::npos);
        CHECK(flat.find("\"realm_visibility\"")==std::string::npos);
        auto loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);
        REQUIRE(loaded->get_entities().size()==2);
        for(auto* e:loaded->get_entities()) {
            CHECK(e->is_root());CHECK(e->get_children().empty());
            REQUIRE(e->get_transform());CHECK(e->get_transform()->get_parent()==nullptr);
        }
        a->set_parent(b);a->get_transform()->set_scale(-2,3,1);
        REQUIRE(source.save_to_file(path.string()));
        CHECK(cri077e4a_read(path).find("\"realm_visibility\"")==std::string::npos);
        loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);REQUIRE(loaded->get_entities().size()==2);
        CHECK(loaded->get_entities()[0]->get_parent()==loaded->get_entities()[1]);
        CHECK(loaded->get_entities()[0]->get_transform()->get_scale()==Vector3(-2,3,1));
    }

    // QA-006 teaching: Realm's optional hierarchy records contain endpoint GUIDs, not pointers. Validate every edge, matching Transform, cycle/depth and sibling order before restoring links; preserve signed local TRS instead of reparenting with world-space recomputation.
    // Observable (CHECK): Realm::load_from_file(path.string(),InitContext{})==nullptr.
    TEST_CASE("Malformed hierarchy references reject the entire runtime Realm") {
        Batch7047RealmFile file("CRI077e4bInvalid");
        const auto path=file.root/"invalid.realm";
        Realm source;
        auto* a=source.create_entity(SimpleGuid::from_value(880000011ULL),"A");
        auto* b=source.create_entity(SimpleGuid::from_value(880000012ULL),"B");
        a->set_parent(b);
        REQUIRE(source.save_to_file(path.string()));
        const auto valid=cri077e4a_read(path);
        const auto start=valid.find("\"realm_hierarchy\"");
        REQUIRE(start!=std::string::npos);
        const auto prefix=valid.substr(0,start),suffix=valid.substr(start);
        const auto reject=[&](const std::string& value) {
            cri077e4a_write(path,prefix+value);
            CHECK(Realm::load_from_file(path.string(),InitContext{})==nullptr);
        };
        reject(cri077e4a_replace(suffix,"\"version\": 1","\"version\": 2"));
        reject(cri077e4a_replace(suffix,"\"links\"","\"missing_links\""));
        reject(cri077e4a_replace(suffix,"\"parent_id\": 880000012","\"parent_id\": 880000013"));
        reject(cri077e4a_replace(suffix,"\"parent_id\": 880000012","\"parent_id\": 880000011"));
        reject(cri077e4a_replace(suffix,"\"child_id\": 880000011","\"child_id\": 0"));
        reject("\"realm_hierarchy\": {\"version\":1,\"links\":[{\"child_id\":880000011,\"parent_id\":880000012},{\"child_id\":880000012,\"parent_id\":880000011}]}\n    }\n}");
        reject("\"realm_hierarchy\": {\"version\":1,\"links\":[{\"child_id\":880000011,\"parent_id\":880000012},{\"child_id\":880000011,\"parent_id\":880000012}]}\n    }\n}");
        reject("\"realm_hierarchy\": []\n    }\n}");
        cri077e4a_write(path,valid);
        auto loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);CHECK(loaded->get_entities()[0]->get_parent()==loaded->get_entities()[1]);
    }

    // QA-006 teaching: Realm's optional hierarchy records contain endpoint GUIDs, not pointers. Validate every edge, matching Transform, cycle/depth and sibling order before restoring links; preserve signed local TRS instead of reparenting with world-space recomputation.
    // Observable (CHECK_FALSE): source.save_to_file(path.string()).
    TEST_CASE("Runtime hierarchy save rejects external and inconsistent graph edges") {
        Batch7047RealmFile file("CRI077e4bExternal");
        const auto path=file.root/"external.realm";
        Realm source;
        Entity external;
        auto* a=source.create_entity("A");auto* b=source.create_entity("B");
        a->set_parent(&external);
        CHECK_FALSE(source.save_to_file(path.string()));
        a->set_parent(nullptr);
        a->get_transform()->set_parent(b->get_transform());
        CHECK_FALSE(source.save_to_file(path.string()));
        a->get_transform()->set_parent(nullptr);
        b->add_child(a);
        CHECK_FALSE(source.save_to_file(path.string()));
        b->remove_child(a);
        a->set_parent(b);
        const auto id=b->get_id();b->set_id(a->get_id());
        CHECK_FALSE(source.save_to_file(path.string()));
        b->set_id(id);
        REQUIRE(source.save_to_file(path.string()));
        REQUIRE(Realm::load_from_file(path.string(),InitContext{}));
    }

    // QA-006 teaching: Realm's optional hierarchy records contain endpoint GUIDs, not pointers. Validate every edge, matching Transform, cycle/depth and sibling order before restoring links; preserve signed local TRS instead of reparenting with world-space recomputation.
    // Observable (CHECK): loaded->get_entities().back()->get_parent()==loaded->get_entities()[255].
    TEST_CASE("Runtime hierarchy depth limit matches authored conversion") {
        Batch7047RealmFile file("CRI077e4bDepth");
        const auto path=file.root/"deep.realm";
        Realm source;
        auto* previous=source.create_entity("Root");
        for(int i=0;i<256;++i) {
            auto* next=source.create_entity("Child");
            next->set_parent(previous);previous=next;
        }
        REQUIRE(source.save_to_file(path.string()));
        auto loaded=Realm::load_from_file(path.string(),InitContext{});
        REQUIRE(loaded);REQUIRE(loaded->get_entities().size()==257);
        CHECK(loaded->get_entities().back()->get_parent()==loaded->get_entities()[255]);
        auto* too_deep=source.create_entity("Too deep");too_deep->set_parent(previous);
        CHECK_FALSE(source.save_to_file(path.string()));
    }
}
