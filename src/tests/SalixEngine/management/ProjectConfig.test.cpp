// QA-006 teaching: ProjectConfig/ProjectData/BuildSettings and RealmInfo are value graphs with cereal JSON/binary archives.
// The stringstream fixtures prove lossless in-memory serialization, not project file I/O, valid on-disk Paths, or runtime Realm activation.
// Real project loading and redirected user-storage behavior remain separate QA gates.
#include <doctest.h>
#include <Salix/management/ProjectConfig.h>
#include <cereal/archives/json.hpp>
#include <cereal/archives/binary.hpp>
#include <sstream>
#include <string>

TEST_SUITE("Salix::management::ProjectConfigBatch1047") {
    // QA-006 teaching: RealmInfo keeps both logical realm name and caller-supplied relative path without resolving filesystem locations.
    TEST_CASE("realm info constructor preserves name and relative path") {
        Salix::RealmInfo info("Battle", "Assets/Scenes/Battle.realm");
        CHECK(info.name == "Battle");
        CHECK(info.path == "Assets/Scenes/Battle.realm");
    }

    // QA-006 teaching: BuildSettings defaults carry the current engine version token and no game DLL name until configured.
    TEST_CASE("build settings defaults expose the engine version and an empty game DLL") {
        Salix::BuildSettings settings;
        CHECK(settings.engine_version == "0.1.0-Alpha");
        CHECK(settings.game_dll_name.empty());
    }

    // QA-006 teaching: ProjectData begins with empty identifying strings and no RealmInfo entries, without manufacturing a starting realm.
    TEST_CASE("project data defaults are empty and contain no realms") {
        Salix::ProjectData data;
        CHECK(data.project_path.empty());
        CHECK(data.project_file_name.empty());
        CHECK(data.project_name.empty());
        CHECK(data.realms.empty());
        CHECK(data.starting_realm.empty());
    }

    // QA-006 teaching: ProjectConfig composes independent ProjectData and BuildSettings defaults rather than flattening their semantics.
    TEST_CASE("project config composes independent project and build defaults") {
        Salix::ProjectConfig config;
        CHECK(config.project_data.realms.empty());
        CHECK(config.project_data.project_name.empty());
        CHECK(config.build_settings.engine_version == "0.1.0-Alpha");
        CHECK(config.build_settings.game_dll_name.empty());
    }

    // QA-006 teaching: Cereal's JSON field name project_file is a compatibility alias for the C++ member; roundtripping must honor the wire name.
    TEST_CASE("JSON serialization uses project_file alias rather than the C++ member name") {
        Salix::ProjectConfig config;
        config.project_data.project_file_name = "game.salixproject";
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(config); }
        const std::string json = stream.str();
        CHECK(json.find("\"project_file\"") != std::string::npos);
        CHECK(json.find("game.salixproject") != std::string::npos);
        CHECK(json.find("project_file_name") == std::string::npos);
    }

    // QA-006 teaching: JSON archive must retain project metadata and realm vector insertion order across serialization/deserialization.
    TEST_CASE("JSON roundtrip preserves project metadata and realm ordering") {
        Salix::ProjectConfig source;
        source.project_data.project_path = "C:/Games/MyGame";
        source.project_data.project_file_name = "MyGame.project";
        source.project_data.project_name = "My Game";
        source.project_data.realms = {
            Salix::RealmInfo("Menu", "Assets/Scenes/Menu.realm"),
            Salix::RealmInfo("Battle", "Assets/Scenes/Battle.realm")
        };
        source.project_data.starting_realm = "Menu";
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        REQUIRE(restored.project_data.realms.size() == 2);
        CHECK(restored.project_data.project_path == source.project_data.project_path);
        CHECK(restored.project_data.project_file_name == source.project_data.project_file_name);
        CHECK(restored.project_data.project_name == source.project_data.project_name);
        CHECK(restored.project_data.realms[0].name == "Menu");
        CHECK(restored.project_data.realms[1].name == "Battle");
        CHECK(restored.project_data.starting_realm == "Menu");
    }

    // QA-006 teaching: Binary archive must retain custom build strings independently from project data fields.
    TEST_CASE("binary roundtrip preserves custom build settings independently of project data") {
        Salix::ProjectConfig source;
        source.project_data.project_name = "Binary Project";
        source.build_settings.engine_version = "9.8.7-Test";
        source.build_settings.game_dll_name = "BinaryGame.dll";
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.project_data.project_name == "Binary Project");
        CHECK(restored.build_settings.engine_version == "9.8.7-Test");
        CHECK(restored.build_settings.game_dll_name == "BinaryGame.dll");
    }

    // QA-006 teaching: An empty realms collection roundtrips without populating implicit RealmInfo placeholders.
    TEST_CASE("empty realm collection survives JSON persistence without inventing entries") {
        Salix::ProjectConfig source;
        source.project_data.project_name = "No Realms Yet";
        source.project_data.starting_realm.clear();
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        restored.project_data.realms.emplace_back("Old", "old.realm");
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.project_data.project_name == "No Realms Yet");
        CHECK(restored.project_data.realms.empty());
        CHECK(restored.project_data.starting_realm.empty());
    }

    // QA-006 teaching: Value-copy of ProjectConfig must own nested strings/vector so changes cannot alias copied project metadata.
    TEST_CASE("copying project config owns independent nested strings and realm vectors") {
        Salix::ProjectConfig original;
        original.project_data.project_name = "Original";
        original.project_data.realms.emplace_back("World", "World.realm");
        Salix::ProjectConfig copy = original;
        copy.project_data.project_name = "Copy";
        copy.project_data.realms[0].name = "Changed";
        copy.project_data.realms.emplace_back("Extra", "Extra.realm");
        CHECK(original.project_data.project_name == "Original");
        REQUIRE(original.project_data.realms.size() == 1);
        CHECK(original.project_data.realms[0].name == "World");
        CHECK(copy.project_data.realms.size() == 2);
    }

    // QA-006 teaching: Deserializing into an existing object must replace stale project and build values, not merge prior fields.
    TEST_CASE("deserialization replaces preexisting destination project and build state") {
        Salix::ProjectConfig source;
        source.project_data.project_name = "Loaded";
        source.project_data.realms.emplace_back("LoadedRealm", "loaded.realm");
        source.build_settings.game_dll_name = "Loaded.dll";
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }

        Salix::ProjectConfig destination;
        destination.project_data.project_name = "Stale";
        destination.project_data.realms.emplace_back("StaleRealm", "stale.realm");
        destination.build_settings.game_dll_name = "Stale.dll";
        { cereal::BinaryInputArchive in(stream); in(destination); }

        CHECK(destination.project_data.project_name == "Loaded");
        REQUIRE(destination.project_data.realms.size() == 1);
        CHECK(destination.project_data.realms[0].name == "LoadedRealm");
        CHECK(destination.build_settings.game_dll_name == "Loaded.dll");
    }
}


TEST_SUITE("Salix::management::ProjectConfigBatch2047") {
    // QA-006 teaching: Default RealmInfo stores two independent empty strings for name and path.
    TEST_CASE("realm info default construction owns two empty strings") {
        Salix::RealmInfo info;
        CHECK(info.name.empty());
        CHECK(info.path.empty());
    }

    // QA-006 teaching: Copying RealmInfo must copy owned name/path storage rather than retain caller references.
    TEST_CASE("realm info copies keep name and path storage independent") {
        Salix::RealmInfo original("Hub", "Assets/Realms/Hub.realm");
        Salix::RealmInfo copy = original;
        copy.name = "Arena";
        copy.path = "Assets/Realms/Arena.realm";
        CHECK(original.name == "Hub");
        CHECK(original.path == "Assets/Realms/Hub.realm");
        CHECK(copy.name == "Arena");
        CHECK(copy.path == "Assets/Realms/Arena.realm");
    }

    // QA-006 teaching: Different BuildSettings instances must not share mutable engine-version or DLL-name strings.
    TEST_CASE("fresh build settings instances do not share mutable strings") {
        Salix::BuildSettings first;
        Salix::BuildSettings second;
        first.engine_version = "Custom-A";
        first.game_dll_name = "First.dll";
        CHECK(second.engine_version == "0.1.0-Alpha");
        CHECK(second.game_dll_name.empty());
    }

    // QA-006 teaching: ProjectData permits duplicate realm display names with different paths; insertion order is retained without validation here.
    TEST_CASE("project data permits duplicate realm names with distinct paths and stable order") {
        Salix::ProjectData data;
        data.realms.emplace_back("Level", "A/Level.realm");
        data.realms.emplace_back("Level", "B/Level.realm");
        REQUIRE(data.realms.size() == 2);
        CHECK(data.realms[0].name == "Level");
        CHECK(data.realms[0].path == "A/Level.realm");
        CHECK(data.realms[1].name == "Level");
        CHECK(data.realms[1].path == "B/Level.realm");
    }

    // QA-006 teaching: starting_realm is independent metadata and need not be resolved to a present RealmInfo during simple value construction.
    TEST_CASE("starting realm remains independent of whether a matching realm entry exists") {
        Salix::ProjectData data;
        data.starting_realm = "MissingRealm";
        CHECK(data.realms.empty());
        CHECK(data.starting_realm == "MissingRealm");
    }

    // QA-006 teaching: Copy assignment duplicates nested realm vector contents and strings rather than retaining aliases.
    TEST_CASE("project config copy assignment deep copies nested realm storage") {
        Salix::ProjectConfig source;
        source.project_data.project_name = "Source";
        source.project_data.realms.emplace_back("World", "World.realm");
        source.build_settings.game_dll_name = "Source.dll";
        Salix::ProjectConfig destination;
        destination = source;
        source.project_data.project_name = "Mutated";
        source.project_data.realms[0].path = "Changed.realm";
        source.build_settings.game_dll_name = "Changed.dll";
        CHECK(destination.project_data.project_name == "Source");
        REQUIRE(destination.project_data.realms.size() == 1);
        CHECK(destination.project_data.realms[0].path == "World.realm");
        CHECK(destination.build_settings.game_dll_name == "Source.dll");
    }

    // QA-006 teaching: JSON preserves explicitly empty path/start labels: emptiness is meaningful metadata, not an invitation to invent defaults.
    TEST_CASE("JSON roundtrip preserves an explicitly empty realm path and empty starting realm") {
        Salix::ProjectConfig source;
        source.project_data.project_name = "Sparse";
        source.project_data.realms.emplace_back("Placeholder", "");
        source.project_data.starting_realm.clear();
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        REQUIRE(restored.project_data.realms.size() == 1);
        CHECK(restored.project_data.realms[0].name == "Placeholder");
        CHECK(restored.project_data.realms[0].path.empty());
        CHECK(restored.project_data.starting_realm.empty());
    }

    // QA-006 teaching: Spaces/punctuation in JSON project metadata must survive archive roundtrip without unintended normalization.
    TEST_CASE("JSON roundtrip preserves spaces punctuation and nested project metadata") {
        Salix::ProjectConfig source;
        source.project_data.project_path = "C:/Projects/Salix Test #1";
        source.project_data.project_file_name = "Salix Test.project";
        source.project_data.project_name = "Salix: Test #1";
        source.build_settings.game_dll_name = "Game Build.dll";
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.project_data.project_path == source.project_data.project_path);
        CHECK(restored.project_data.project_file_name == source.project_data.project_file_name);
        CHECK(restored.project_data.project_name == source.project_data.project_name);
        CHECK(restored.build_settings.game_dll_name == source.build_settings.game_dll_name);
    }

    // QA-006 teaching: Binary load must replace stale engine version and old realms together to prevent cross-project residue.
    TEST_CASE("binary deserialization replaces stale engine version and realm collection together") {
        Salix::ProjectConfig source;
        source.build_settings.engine_version = "2.0.0-Test";
        source.project_data.realms.emplace_back("Fresh", "Fresh.realm");
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::ProjectConfig destination;
        destination.build_settings.engine_version = "stale";
        destination.project_data.realms.emplace_back("OldA", "OldA.realm");
        destination.project_data.realms.emplace_back("OldB", "OldB.realm");
        { cereal::BinaryInputArchive in(stream); in(destination); }
        CHECK(destination.build_settings.engine_version == "2.0.0-Test");
        REQUIRE(destination.project_data.realms.size() == 1);
        CHECK(destination.project_data.realms[0].name == "Fresh");
    }

    // QA-006 teaching: Deliberately empty build settings survive binary archive without falling back to old destination data.
    TEST_CASE("binary roundtrip preserves deliberately empty build setting strings") {
        Salix::ProjectConfig source;
        source.build_settings.engine_version.clear();
        source.build_settings.game_dll_name.clear();
        source.project_data.project_name = "EmptyBuildStrings";
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        restored.build_settings.engine_version = "stale";
        restored.build_settings.game_dll_name = "stale.dll";
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.build_settings.engine_version.empty());
        CHECK(restored.build_settings.game_dll_name.empty());
        CHECK(restored.project_data.project_name == "EmptyBuildStrings");
    }
}

TEST_SUITE("Salix::management::ProjectConfigBatch6447") {
    // QA-006 teaching: An explicitly empty RealmInfo constructor pair remains empty rather than using placeholder strings.
    TEST_CASE("batch6447 empty RealmInfo constructor arguments remain empty") {
        const Salix::RealmInfo info("", "");
        CHECK(info.name.empty());
        CHECK(info.path.empty());
    }

    // QA-006 teaching: Mutating a copied source realm path later cannot retroactively alter an earlier value copy.
    TEST_CASE("batch6447 RealmInfo copy remains independent after source path mutation") {
        Salix::RealmInfo source("Realm6447", "A.realm");
        Salix::RealmInfo copy = source;
        source.path = "Changed.realm";
        CHECK(copy.name == "Realm6447");
        CHECK(copy.path == "A.realm");
    }

    // QA-006 teaching: Engine version and game DLL build fields can be changed independently without cross-field rewrites.
    TEST_CASE("batch6447 BuildSettings fields remain independently mutable") {
        Salix::BuildSettings settings;
        settings.engine_version = "6.4.4.7";
        CHECK(settings.game_dll_name.empty());
        settings.game_dll_name = "Game6447.dll";
        CHECK(settings.engine_version == "6.4.4.7");
        CHECK(settings.game_dll_name == "Game6447.dll");
    }

    // QA-006 teaching: Project path, file name, display name and start realm are independent stored strings.
    TEST_CASE("batch6447 ProjectData path fields remain independently mutable") {
        Salix::ProjectData data;
        data.project_path = "Root6447";
        data.project_file_name = "Project6447.salixproj";
        data.project_name = "Project6447";
        data.starting_realm = "Start6447";
        CHECK(data.project_path == "Root6447");
        CHECK(data.project_file_name == "Project6447.salixproj");
        CHECK(data.project_name == "Project6447");
        CHECK(data.starting_realm == "Start6447");
    }

    // QA-006 teaching: Realm collection order is authored data; the simple vector does not sort or deduplicate.
    TEST_CASE("batch6447 realm vector preserves insertion order") {
        Salix::ProjectData data;
        data.realms.emplace_back("First6447", "First.realm");
        data.realms.emplace_back("Second6447", "Second.realm");
        REQUIRE(data.realms.size() == 2);
        CHECK(data.realms[0].name == "First6447");
        CHECK(data.realms[1].name == "Second6447");
    }

    // QA-006 teaching: Clearing the realms vector must not silently rewrite stored starting-realm text.
    TEST_CASE("batch6447 clearing realm vector leaves starting realm text untouched") {
        Salix::ProjectData data;
        data.realms.emplace_back("Start6447", "Start.realm");
        data.starting_realm = "Start6447";
        data.realms.clear();
        CHECK(data.realms.empty());
        CHECK(data.starting_realm == "Start6447");
    }

    // QA-006 teaching: Cereal JSON roundtrip preserves two RealmInfo entries and original insertion order.
    TEST_CASE("batch6447 JSON roundtrip preserves two ordered realms") {
        Salix::ProjectConfig source;
        source.project_data.realms.emplace_back("A6447", "A.realm");
        source.project_data.realms.emplace_back("B6447", "B.realm");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        REQUIRE(restored.project_data.realms.size() == 2);
        CHECK(restored.project_data.realms[0].name == "A6447");
        CHECK(restored.project_data.realms[1].name == "B6447");
    }

    // QA-006 teaching: An empty ProjectData survives JSON while BuildSettings retains its configured default version.
    TEST_CASE("batch6447 JSON roundtrip preserves empty project metadata") {
        const Salix::ProjectConfig source;
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.project_data.project_path.empty());
        CHECK(restored.project_data.project_name.empty());
        CHECK(restored.project_data.realms.empty());
        CHECK(restored.build_settings.engine_version == "0.1.0-Alpha");
    }

    // QA-006 teaching: Binary archive transports project identity/start realm and game DLL metadata together without dropping fields.
    TEST_CASE("batch6447 binary roundtrip preserves project and build strings together") {
        Salix::ProjectConfig source;
        source.project_data.project_name = "Binary6447";
        source.project_data.starting_realm = "Start6447";
        source.build_settings.game_dll_name = "Binary6447.dll";
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::ProjectConfig restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.project_data.project_name == "Binary6447");
        CHECK(restored.project_data.starting_realm == "Start6447");
        CHECK(restored.build_settings.game_dll_name == "Binary6447.dll");
    }

    // QA-006 teaching: Copy assignment from an empty-realm source must clear an already-populated destination collection.
    TEST_CASE("batch6447 assignment copies empty realm collection over populated destination") {
        Salix::ProjectConfig source;
        source.project_data.project_name = "Empty6447";
        Salix::ProjectConfig destination;
        destination.project_data.realms.emplace_back("Old", "Old.realm");
        destination = source;
        CHECK(destination.project_data.project_name == "Empty6447");
        CHECK(destination.project_data.realms.empty());
    }
}
