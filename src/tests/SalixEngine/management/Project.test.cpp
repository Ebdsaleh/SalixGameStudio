// QA-006 suite contract: Project owns its RealmManager, derives file/DLL names from project name, and maintains independent realm-name to path metadata. Initialization creates realm shells before optional DLL loading; shutdown releases owned runtime manager. Metadata removal does not delete disk files. The legacy script/plugin load probes are provisional branch tests, not a functioning gameplay scripting subsystem.
#include <doctest.h>
#include <Salix/management/Project.h>
#include <Salix/rendering/IRenderer.h>
#include <map>
#include <string>
#include <Salix/management/RealmManager.h>
#include <Salix/ecs/Realm.h>
#include <Salix/core/InitContext.h>
#include <filesystem>
#include <fstream>
#include <Salix/assets/AssetManager.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/ScriptElement.h>
#include <Salix/scripting/ScriptFactory.h>
#include <Salix/scripting/ScriptLoader.h>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <atomic>
#include <system_error>

TEST_SUITE("Salix::management::ProjectBatch1147") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name() == "TestProject".
    TEST_CASE("default project derives stable development defaults") {
        Salix::Project project;
        CHECK(project.get_name() == "TestProject");
        CHECK(project.get_path() == "Sandbox/TestProject");
        CHECK(project.get_project_file_name() == "TestProject.salixproj");
        CHECK(project.get_engine_version() == "0.1.0-Alpha");
        CHECK(project.get_game_dll_name() == "TestProject.dll");
        CHECK(project.get_starting_realm().empty());
        CHECK(project.get_realm_paths().empty());
        CHECK(project.get_realm_manager() == nullptr);
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name() == "My Game".
    TEST_CASE("named project derives project and DLL filenames without rewriting root path") {
        Salix::Project project("My Game", "D:/Projects/My Game");
        CHECK(project.get_name() == "My Game");
        CHECK(project.get_path() == "D:/Projects/My Game");
        CHECK(project.get_project_file_name() == "My Game.salixproj");
        CHECK(project.get_game_dll_name() == "My Game.dll");
        CHECK(project.get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm() == "Menu".
    TEST_CASE("starting realm assignment replaces only starting realm metadata") {
        Salix::Project project("Game", "Root");
        project.set_starting_realm("Menu");
        CHECK(project.get_starting_realm() == "Menu");
        CHECK(project.get_name() == "Game");
        CHECK(project.get_path() == "Root");
        project.set_starting_realm("World");
        CHECK(project.get_starting_realm() == "World");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): paths.at("Menu") == "Assets/Realms/Menu.realm".
    TEST_CASE("realm paths are indexed by realm name and preserve independent values") {
        Salix::Project project;
        project.add_realm_path("Menu", "Assets/Realms/Menu.realm");
        project.add_realm_path("World", "Assets/Realms/World.realm");
        const auto& paths = project.get_realm_paths();
        REQUIRE(paths.size() == 2);
        CHECK(paths.at("Menu") == "Assets/Realms/Menu.realm");
        CHECK(paths.at("World") == "Assets/Realms/World.realm");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): paths.at("World") == "new.realm".
    TEST_CASE("adding a realm with an existing name replaces its path rather than duplicating the realm") {
        Salix::Project project;
        project.add_realm_path("World", "old.realm");
        project.add_realm_path("World", "new.realm");
        const auto& paths = project.get_realm_paths();
        REQUIRE(paths.size() == 1);
        CHECK(paths.at("World") == "new.realm");
    }

    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("remove realm path removes the matching map value even when file is absent on disk") {
        Salix::Project project;
        const std::string missing = "Batch1147/definitely_missing/World.realm";
        project.add_realm_path("World", missing);
        CHECK(project.remove_realm_path(missing));
        CHECK(project.get_realm_paths().empty());
    }

    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().at("Menu") == "menu.realm".
    TEST_CASE("remove realm path returns false without disturbing unrelated mappings") {
        Salix::Project project;
        project.add_realm_path("Menu", "menu.realm");
        project.add_realm_path("World", "world.realm");
        CHECK_FALSE(project.remove_realm_path("missing.realm"));
        REQUIRE(project.get_realm_paths().size() == 2);
        CHECK(project.get_realm_paths().at("Menu") == "menu.realm");
        CHECK(project.get_realm_paths().at("World") == "world.realm");
    }

    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("load starting realm fails cleanly when no starting realm was configured") {
        Salix::Project project;
        CHECK(project.get_realm_manager() == nullptr);
        CHECK_FALSE(project.load_starting_realm());
        CHECK(project.get_realm_manager() == nullptr);
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK_NOTHROW): project.render(nullptr).
    TEST_CASE("lifecycle update render and shutdown are no-ops before project initialization") {
        Salix::Project project;
        CHECK_NOTHROW(project.update(0.016f));
        CHECK_NOTHROW(project.update(-1.0f));
        CHECK_NOTHROW(project.render(nullptr));
        CHECK_NOTHROW(project.shutdown());
        CHECK(project.get_realm_manager() == nullptr);
    }

    // QA-006 teaching: Default realm generation depends on an initialized manager and selected shell. Where available, the fixture checks materialized starter content under its isolated root; no user project is modified.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("default realm creation is safely ignored until a realm manager exists") {
        Salix::Project project;
        project.add_realm_path("Default", "Default.realm");
        project.set_starting_realm("Default");
        CHECK_NOTHROW(project.create_and_save_default_realm());
        CHECK(project.get_realm_manager() == nullptr);
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_starting_realm() == "Default");
    }
}

TEST_SUITE("Salix::management::ProjectBatch1947") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name().empty().
    TEST_CASE("empty project name still derives filename suffixes deterministically") {
        Salix::Project project("", "Root");
        CHECK(project.get_name().empty());
        CHECK(project.get_path() == "Root");
        CHECK(project.get_project_file_name() == ".salixproj");
        CHECK(project.get_game_dll_name() == ".dll");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("").empty().
    TEST_CASE("realm map accepts empty key and path as explicit metadata") {
        Salix::Project project;
        project.add_realm_path("", "");
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().at("").empty());
    }

    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().begin()->second == path.
    TEST_CASE("removing one duplicated path removes only the first matching realm mapping") {
        Salix::Project project;
        const std::string path = "__batch1947_shared_missing.realm";
        project.add_realm_path("A", path);
        project.add_realm_path("B", path);
        REQUIRE(project.remove_realm_path(path));
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().begin()->second == path);
    }

    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("removing a mapped path succeeds when the physical file exists") {
        const auto path = std::filesystem::temp_directory_path() / "SalixGameStudio_Batch1947_existing.realm";
        { std::ofstream out(path); out << "{}"; }
        Salix::Project project;
        project.add_realm_path("Existing", path.string());
        CHECK(project.remove_realm_path(path.string()));
        CHECK(project.get_realm_paths().empty());
        std::error_code ec; std::filesystem::remove(path, ec);
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager() != nullptr.
    TEST_CASE("initialize constructs a realm manager even when optional services and game DLL are absent") {
        Salix::Project project("Batch1947MissingDllA", "Root");
        Salix::InitContext context{};
        project.initialize(context);
        CHECK(project.get_realm_manager() != nullptr);
        project.shutdown();
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (REQUIRE): project.get_realm_manager() != nullptr.
    TEST_CASE("initialize materializes configured realm shells before missing DLL return") {
        Salix::Project project("Batch1947MissingDllB", "Root");
        project.add_realm_path("Menu", "Assets/Realms/Menu.realm");
        project.set_starting_realm("Menu");
        Salix::InitContext context{};
        project.initialize(context);
        REQUIRE(project.get_realm_manager() != nullptr);
        CHECK(project.load_starting_realm());
        project.shutdown();
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("shutdown after initialization releases owned realm manager") {
        Salix::Project project("Batch1947MissingDllC", "Root");
        Salix::InitContext context{};
        project.initialize(context);
        REQUIRE(project.get_realm_manager() != nullptr);
        project.shutdown();
        CHECK(project.get_realm_manager() == nullptr);
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK_NOTHROW): project.render(nullptr).
    TEST_CASE("update and render remain safe after initialization with no active realm") {
        Salix::Project project("Batch1947MissingDllD", "Root");
        Salix::InitContext context{};
        project.initialize(context);
        CHECK_NOTHROW(project.update(0.5f));
        CHECK_NOTHROW(project.render(nullptr));
        project.shutdown();
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager() != nullptr.
    TEST_CASE("project can be initialized again after a completed shutdown") {
        Salix::Project project("Batch1947MissingDllE", "Root");
        Salix::InitContext context{};
        project.initialize(context);
        project.shutdown();
        REQUIRE(project.get_realm_manager() == nullptr);
        project.initialize(context);
        CHECK(project.get_realm_manager() != nullptr);
        project.shutdown();
    }

    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm() == "Second".
    TEST_CASE("latest starting realm selection is used after initialization") {
        Salix::Project project("Batch1947MissingDllF", "Root");
        project.add_realm_path("First", "First.realm");
        project.add_realm_path("Second", "Second.realm");
        project.set_starting_realm("First");
        project.set_starting_realm("Second");
        Salix::InitContext context{};
        project.initialize(context);
        CHECK(project.get_starting_realm() == "Second");
        CHECK(project.load_starting_realm());
        project.shutdown();
    }
}

TEST_SUITE("Salix::management::ProjectBatch2347") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name()=="TestProject".
    TEST_CASE("batch2347 default project exposes canonical derived file and DLL names") {
        Salix::Project project;
        CHECK(project.get_name()=="TestProject");
        CHECK(project.get_path()=="Sandbox/TestProject");
        CHECK(project.get_project_file_name()=="TestProject.salixproj");
        CHECK(project.get_game_dll_name()=="TestProject.dll");
        CHECK(project.get_engine_version()=="0.1.0-Alpha");
    }
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name()=="Project 2347".
    TEST_CASE("batch2347 custom constructor derives file and DLL names from exact project name") {
        Salix::Project project("Project 2347","D:/Projects/Project 2347");
        CHECK(project.get_name()=="Project 2347");
        CHECK(project.get_path()=="D:/Projects/Project 2347");
        CHECK(project.get_project_file_name()=="Project 2347.salixproj");
        CHECK(project.get_game_dll_name()=="Project 2347.dll");
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): paths.at("Menu")=="Scenes/Menu.realm".
    TEST_CASE("batch2347 realm path insertion stores independent name-to-path entries") {
        Salix::Project project; project.add_realm_path("Menu","Scenes/Menu.realm"); project.add_realm_path("Game","Scenes/Game.realm");
        const auto& paths=project.get_realm_paths(); REQUIRE(paths.size()==2); CHECK(paths.at("Menu")=="Scenes/Menu.realm"); CHECK(paths.at("Game")=="Scenes/Game.realm");
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): paths.at("World")=="New.realm".
    TEST_CASE("batch2347 duplicate realm name replaces only its mapped path") {
        Salix::Project project; project.add_realm_path("World","Old.realm"); project.add_realm_path("Other","Other.realm"); project.add_realm_path("World","New.realm");
        const auto& paths=project.get_realm_paths(); REQUIRE(paths.size()==2); CHECK(paths.at("World")=="New.realm"); CHECK(paths.at("Other")=="Other.realm");
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch2347 removing mapped path succeeds even when backing file is absent") {
        Salix::Project project; const std::string path="Batch2347_missing_realm_path.realm"; project.add_realm_path("Missing",path);
        REQUIRE(project.get_realm_paths().count("Missing")==1); CHECK(project.remove_realm_path(path)); CHECK(project.get_realm_paths().empty());
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().at("Keep")=="Keep.realm".
    TEST_CASE("batch2347 removing unknown path returns false without disturbing map") {
        Salix::Project project; project.add_realm_path("Keep","Keep.realm");
        CHECK_FALSE(project.remove_realm_path("Unknown.realm")); REQUIRE(project.get_realm_paths().size()==1); CHECK(project.get_realm_paths().at("Keep")=="Keep.realm");
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm()=="Menu".
    TEST_CASE("batch2347 starting realm selection replaces complete previous value") {
        Salix::Project project; project.set_starting_realm("Menu"); CHECK(project.get_starting_realm()=="Menu"); project.set_starting_realm("Gameplay"); CHECK(project.get_starting_realm()=="Gameplay"); project.set_starting_realm(""); CHECK(project.get_starting_realm().empty());
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm().empty().
    TEST_CASE("batch2347 load starting realm rejects empty selection before initialization") {
        Salix::Project project; CHECK(project.get_starting_realm().empty()); CHECK_FALSE(project.load_starting_realm());
    }
    // QA-006 teaching: Initialization builds the runtime RealmManager and attempts the library path; the real plugin branch is a provisional loading probe, not proof that gameplay scripting works.
    // Observable (CHECK): manager->get_active_realm()!=nullptr.
    TEST_CASE("batch2347 initialization materializes configured realm shells before DLL load result") {
        Salix::Project project("Batch2347MissingDll","Root2347"); project.add_realm_path("Menu","Menu.realm"); project.add_realm_path("Game","Game.realm"); Salix::InitContext context{};
        project.initialize(context); auto* manager=project.get_realm_manager(); REQUIRE(manager!=nullptr); CHECK(manager->set_active_realm("Menu")); CHECK(manager->get_active_realm()!=nullptr); CHECK(manager->get_active_realm()->get_path()=="Menu.realm"); project.shutdown();
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK_NOTHROW): project.render(nullptr).
    TEST_CASE("batch2347 shutdown is idempotent and update render stay safe afterward") {
        Salix::Project project("Batch2347MissingDll2","Root2347"); Salix::InitContext context{}; project.initialize(context); REQUIRE(project.get_realm_manager()!=nullptr);
        project.shutdown(); CHECK(project.get_realm_manager()==nullptr); CHECK_NOTHROW(project.shutdown()); CHECK_NOTHROW(project.update(-1.f)); CHECK_NOTHROW(project.render(nullptr));
    }
}

TEST_SUITE("Salix::management::ProjectBatch2547") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name().empty().
    TEST_CASE("batch2547 empty project name derives empty-prefixed filenames without rewriting root") {
        Salix::Project project("","Root2547");
        CHECK(project.get_name().empty()); CHECK(project.get_path()=="Root2547");
        CHECK(project.get_project_file_name()==".salixproj"); CHECK(project.get_game_dll_name()==".dll");
    }
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_project_file_name()=="Game.Name-2547.salixproj".
    TEST_CASE("batch2547 project name punctuation is preserved verbatim in derived filenames") {
        Salix::Project project("Game.Name-2547","D:/Root");
        CHECK(project.get_project_file_name()=="Game.Name-2547.salixproj");
        CHECK(project.get_game_dll_name()=="Game.Name-2547.dll");
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm()=="Realm 2547".
    TEST_CASE("batch2547 repeated starting realm assignment keeps only latest exact string") {
        Salix::Project project; project.set_starting_realm("One"); project.set_starting_realm("Two"); project.set_starting_realm("Realm 2547");
        CHECK(project.get_starting_realm()=="Realm 2547");
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("EmptyPath").empty().
    TEST_CASE("batch2547 realm path map supports empty path values without rejecting metadata") {
        Salix::Project project; project.add_realm_path("EmptyPath","");
        REQUIRE(project.get_realm_paths().count("EmptyPath")==1); CHECK(project.get_realm_paths().at("EmptyPath").empty());
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("")=="NoName.realm".
    TEST_CASE("batch2547 realm path map supports empty realm name as exact key") {
        Salix::Project project; project.add_realm_path("","NoName.realm");
        REQUIRE(project.get_realm_paths().count("")==1); CHECK(project.get_realm_paths().at("")=="NoName.realm");
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().size()==1.
    TEST_CASE("batch2547 removing one of duplicate path values removes exactly one map entry") {
        Salix::Project project; const std::string shared="Batch2547Shared.realm";
        project.add_realm_path("A",shared); project.add_realm_path("B",shared); REQUIRE(project.get_realm_paths().size()==2);
        CHECK(project.remove_realm_path(shared)); CHECK(project.get_realm_paths().size()==1);
        CHECK(project.get_realm_paths().begin()->second==shared);
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch2547 removing same mapped path twice reports success then failure") {
        Salix::Project project; const std::string path="Batch2547Twice.realm"; project.add_realm_path("Only",path);
        CHECK(project.remove_realm_path(path)); CHECK_FALSE(project.remove_realm_path(path)); CHECK(project.get_realm_paths().empty());
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().at("Case")=="Assets/Realm2547.realm".
    TEST_CASE("batch2547 remove path uses exact case-sensitive string matching") {
        Salix::Project project; project.add_realm_path("Case","Assets/Realm2547.realm");
        CHECK_FALSE(project.remove_realm_path("assets/realm2547.realm")); REQUIRE(project.get_realm_paths().size()==1);
        CHECK(project.get_realm_paths().at("Case")=="Assets/Realm2547.realm");
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_name()=="Meta2547".
    TEST_CASE("batch2547 preinitialization lifecycle calls preserve all metadata collections") {
        Salix::Project project("Meta2547","Root2547"); project.set_starting_realm("Start"); project.add_realm_path("Start","Start.realm");
        project.update(123.f); project.render(nullptr); project.shutdown();
        CHECK(project.get_name()=="Meta2547"); CHECK(project.get_path()=="Root2547"); CHECK(project.get_starting_realm()=="Start");
        REQUIRE(project.get_realm_paths().size()==1); CHECK(project.get_realm_manager()==nullptr);
    }
    // QA-006 teaching: Default realm generation depends on an initialized manager and selected shell. Where available, the fixture checks materialized starter content under its isolated root; no user project is modified.
    // Observable (CHECK): project.get_starting_realm()=="Default".
    TEST_CASE("batch2547 create default realm before initialization does not mutate configured realm metadata") {
        Salix::Project project; project.add_realm_path("Default","ConfiguredDefault.realm"); project.set_starting_realm("Default");
        project.create_and_save_default_realm();
        CHECK(project.get_starting_realm()=="Default"); REQUIRE(project.get_realm_paths().size()==1);
        CHECK(project.get_realm_paths().at("Default")=="ConfiguredDefault.realm"); CHECK(project.get_realm_manager()==nullptr);
    }
}

TEST_SUITE("Salix::management::ProjectBatch2647") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name()=="Project-2647".
    TEST_CASE("batch2647 custom project preserves root with spaces and punctuation verbatim") {
        Salix::Project project("Project-2647","D:/My Projects/Project-2647");
        CHECK(project.get_name()=="Project-2647"); CHECK(project.get_path()=="D:/My Projects/Project-2647");
        CHECK(project.get_project_file_name()=="Project-2647.salixproj"); CHECK(project.get_game_dll_name()=="Project-2647.dll");
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): it->first=="Alpha".
    TEST_CASE("batch2647 realm map orders independent keys while preserving exact values") {
        Salix::Project project; project.add_realm_path("Zulu","Z.realm"); project.add_realm_path("Alpha","A.realm"); project.add_realm_path("Middle","M.realm");
        const auto& paths=project.get_realm_paths(); REQUIRE(paths.size()==3);
        auto it=paths.begin(); CHECK(it->first=="Alpha"); ++it; CHECK(it->first=="Middle"); ++it; CHECK(it->first=="Zulu");
    }
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_realm_paths().count("A")==0.
    TEST_CASE("batch2647 duplicate shared paths remove first map entry in key iteration order") {
        Salix::Project project; const std::string shared="Batch2647Shared.realm";
        project.add_realm_path("B",shared); project.add_realm_path("A",shared); REQUIRE(project.get_realm_paths().size()==2);
        REQUIRE(project.remove_realm_path(shared)); REQUIRE(project.get_realm_paths().size()==1);
        CHECK(project.get_realm_paths().count("A")==0); CHECK(project.get_realm_paths().count("B")==1);
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch2647 removing path that exists on disk also removes matching project entry") {
        const auto path=std::filesystem::temp_directory_path()/"SalixGameStudio_Batch2647_Existing.realm";
        { std::ofstream out(path); out<<"realm"; }
        Salix::Project project; project.add_realm_path("Existing",path.string());
        REQUIRE(project.remove_realm_path(path.string())); CHECK(project.get_realm_paths().empty());
        std::error_code ec; std::filesystem::remove(path,ec);
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): manager->get_project_root_path()=="Root/Batch2647".
    TEST_CASE("batch2647 initialization propagates exact project root into RealmManager") {
        Salix::Project project("Batch2647MissingDllRoot","Root/Batch2647"); Salix::InitContext context{};
        project.initialize(context); auto* manager=project.get_realm_manager(); REQUIRE(manager!=nullptr);
        CHECK(manager->get_project_root_path()=="Root/Batch2647"); project.shutdown();
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): manager->get_active_realm()->get_path()=="Scenes/Menu2647.realm".
    TEST_CASE("batch2647 initialization materializes every configured realm shell") {
        Salix::Project project("Batch2647MissingDllShells","Root2647");
        project.add_realm_path("Menu","Scenes/Menu2647.realm"); project.add_realm_path("Game","Scenes/Game2647.realm");
        Salix::InitContext context{}; project.initialize(context); auto* manager=project.get_realm_manager(); REQUIRE(manager!=nullptr);
        REQUIRE(manager->set_active_realm("Menu")); CHECK(manager->get_active_realm()->get_path()=="Scenes/Menu2647.realm");
        REQUIRE(manager->set_active_realm("Game")); CHECK(manager->get_active_realm()->get_path()=="Scenes/Game2647.realm");
        project.shutdown();
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_manager()==nullptr.
    TEST_CASE("batch2647 shutdown preserves configured metadata and realm path map") {
        Salix::Project project("Batch2647MissingDllShutdown","Root2647"); project.set_starting_realm("Main"); project.add_realm_path("Main","Main2647.realm");
        Salix::InitContext context{}; project.initialize(context); project.shutdown();
        CHECK(project.get_realm_manager()==nullptr); CHECK(project.get_name()=="Batch2647MissingDllShutdown"); CHECK(project.get_path()=="Root2647");
        CHECK(project.get_starting_realm()=="Main"); REQUIRE(project.get_realm_paths().size()==1); CHECK(project.get_realm_paths().at("Main")=="Main2647.realm");
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): manager->get_active_realm()->get_path()=="Persistent2647.realm".
    TEST_CASE("batch2647 reinitialization rebuilds realm shells from persistent metadata") {
        Salix::Project project("Batch2647MissingDllReinit","Root2647"); project.add_realm_path("Persistent","Persistent2647.realm");
        Salix::InitContext context{}; project.initialize(context); project.shutdown(); REQUIRE(project.get_realm_manager()==nullptr);
        project.initialize(context); auto* manager=project.get_realm_manager(); REQUIRE(manager!=nullptr); REQUIRE(manager->set_active_realm("Persistent"));
        CHECK(manager->get_active_realm()->get_path()=="Persistent2647.realm"); project.shutdown();
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_realm_manager()->get_active_realm()->get_name()=="Second".
    TEST_CASE("batch2647 latest starting realm can be loaded from rebuilt configured shells") {
        Salix::Project project("Batch2647MissingDllStart","Root2647"); project.add_realm_path("First","First2647.realm"); project.add_realm_path("Second","Second2647.realm");
        project.set_starting_realm("First"); project.set_starting_realm("Second"); Salix::InitContext context{}; project.initialize(context);
        CHECK(project.load_starting_realm()); REQUIRE(project.get_realm_manager()!=nullptr); REQUIRE(project.get_realm_manager()->get_active_realm()!=nullptr);
        CHECK(project.get_realm_manager()->get_active_realm()->get_name()=="Second"); project.shutdown();
    }
    // QA-006 teaching: Default realm generation depends on an initialized manager and selected shell. Where available, the fixture checks materialized starter content under its isolated root; no user project is modified.
    // Observable (CHECK): project.get_realm_manager()==nullptr.
    TEST_CASE("batch2647 default realm creation before initialization is a metadata preserving no-op") {
        Salix::Project project("NoInit2647","Root2647"); project.add_realm_path("Default","Configured2647.realm"); project.set_starting_realm("Default");
        project.create_and_save_default_realm();
        CHECK(project.get_realm_manager()==nullptr); CHECK(project.get_starting_realm()=="Default"); REQUIRE(project.get_realm_paths().size()==1); CHECK(project.get_realm_paths().at("Default")=="Configured2647.realm");
    }
}

TEST_SUITE("Salix::management::ProjectBatch2747") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name()=="TestProject".
    TEST_CASE("batch2747 default project exposes canonical derived file and DLL names") {
        Salix::Project project; CHECK(project.get_name()=="TestProject"); CHECK(project.get_path()=="Sandbox/TestProject");
        CHECK(project.get_project_file_name()=="TestProject.salixproj"); CHECK(project.get_game_dll_name()=="TestProject.dll");
    }
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_project_file_name()=="Game 2747.salixproj".
    TEST_CASE("batch2747 custom project derives file and DLL names directly from project name") {
        Salix::Project project("Game 2747","D:/Projects/Game 2747"); CHECK(project.get_project_file_name()=="Game 2747.salixproj"); CHECK(project.get_game_dll_name()=="Game 2747.dll");
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm().empty().
    TEST_CASE("batch2747 starting realm accepts explicit empty assignment") {
        Salix::Project project; project.set_starting_realm("Realm"); project.set_starting_realm(""); CHECK(project.get_starting_realm().empty());
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("Main")=="New.realm".
    TEST_CASE("batch2747 adding same realm name replaces previous path") {
        Salix::Project project; project.add_realm_path("Main","Old.realm"); project.add_realm_path("Main","New.realm");
        REQUIRE(project.get_realm_paths().size()==1); CHECK(project.get_realm_paths().at("Main")=="New.realm");
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch2747 remove realm path succeeds from map even when disk file is absent") {
        Salix::Project project; const std::string path="Batch2747_missing_but_mapped.realm"; project.add_realm_path("Mapped",path);
        CHECK(project.remove_realm_path(path)); CHECK(project.get_realm_paths().empty());
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().at("Keep")=="Keep2747.realm".
    TEST_CASE("batch2747 remove unknown realm path returns false without mutating other entries") {
        Salix::Project project; project.add_realm_path("Keep","Keep2747.realm");
        CHECK_FALSE(project.remove_realm_path("Missing2747.realm")); REQUIRE(project.get_realm_paths().size()==1); CHECK(project.get_realm_paths().at("Keep")=="Keep2747.realm");
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): manager->get_project_root_path()=="Root2747".
    TEST_CASE("batch2747 initialization with empty context still creates realm manager and root metadata") {
        Salix::Project project("Batch2747MissingDllInit","Root2747"); Salix::InitContext context{}; project.initialize(context);
        auto* manager=project.get_realm_manager(); REQUIRE(manager!=nullptr); CHECK(manager->get_project_root_path()=="Root2747"); project.shutdown();
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK_FALSE): project.load_starting_realm().
    TEST_CASE("batch2747 initialized project with no starting realm rejects starting realm load") {
        Salix::Project project("Batch2747MissingDllEmptyStart","Root2747"); Salix::InitContext context{}; project.initialize(context);
        CHECK_FALSE(project.load_starting_realm()); project.shutdown();
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_realm_manager()->get_active_realm()->get_name()=="Main2747".
    TEST_CASE("batch2747 initialized configured starting realm selects its shell successfully") {
        Salix::Project project("Batch2747MissingDllStart","Root2747"); project.add_realm_path("Main2747","Scenes/Main2747.realm"); project.set_starting_realm("Main2747");
        Salix::InitContext context{}; project.initialize(context); REQUIRE(project.load_starting_realm()); REQUIRE(project.get_realm_manager()!=nullptr);
        REQUIRE(project.get_realm_manager()->get_active_realm()!=nullptr); CHECK(project.get_realm_manager()->get_active_realm()->get_name()=="Main2747"); project.shutdown();
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager()==nullptr.
    TEST_CASE("batch2747 shutdown remains idempotent after initialization") {
        Salix::Project project("Batch2747MissingDllShutdown","Root2747"); Salix::InitContext context{}; project.initialize(context); REQUIRE(project.get_realm_manager()!=nullptr);
        project.shutdown(); CHECK(project.get_realm_manager()==nullptr); CHECK_NOTHROW(project.shutdown()); CHECK(project.get_realm_manager()==nullptr);
    }
}

TEST_SUITE("Salix::management::ProjectBatch2947") {
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("A2947")=="Shared2947.realm".
    TEST_CASE("batch2947 independent realm names may intentionally share the same path") {
        Salix::Project project; project.add_realm_path("A2947","Shared2947.realm"); project.add_realm_path("B2947","Shared2947.realm");
        REQUIRE(project.get_realm_paths().size()==2); CHECK(project.get_realm_paths().at("A2947")=="Shared2947.realm"); CHECK(project.get_realm_paths().at("B2947")=="Shared2947.realm");
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().size()==1.
    TEST_CASE("batch2947 removing shared realm path removes one matching mapping per call") {
        Salix::Project project; project.add_realm_path("A2947","Shared2947.realm"); project.add_realm_path("B2947","Shared2947.realm");
        CHECK(project.remove_realm_path("Shared2947.realm")); CHECK(project.get_realm_paths().size()==1);
        CHECK(project.remove_realm_path("Shared2947.realm")); CHECK(project.get_realm_paths().empty());
    }
    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch2947 removing same unique path twice succeeds then reports absence") {
        Salix::Project project; project.add_realm_path("Only2947","Only2947.realm");
        CHECK(project.remove_realm_path("Only2947.realm")); CHECK_FALSE(project.remove_realm_path("Only2947.realm")); CHECK(project.get_realm_paths().empty());
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_starting_realm()=="Two".
    TEST_CASE("batch2947 starting realm replacement never mutates realm path map") {
        Salix::Project project; project.add_realm_path("One","One.realm"); project.add_realm_path("Two","Two.realm");
        project.set_starting_realm("One"); project.set_starting_realm("Two");
        CHECK(project.get_starting_realm()=="Two"); CHECK(project.get_realm_paths().size()==2);
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): manager->get_active_realm()->get_path()=="Menu2947.realm".
    TEST_CASE("batch2947 initialize rebuilds configured realm shells without altering metadata") {
        Salix::Project project("Batch2947MissingDllInit","Root2947"); project.add_realm_path("Menu2947","Menu2947.realm"); project.add_realm_path("Game2947","Game2947.realm");
        Salix::InitContext context{}; project.initialize(context); auto* manager=project.get_realm_manager(); REQUIRE(manager!=nullptr);
        REQUIRE(manager->set_active_realm("Menu2947")); REQUIRE(manager->get_active_realm()!=nullptr); CHECK(manager->get_active_realm()->get_path()=="Menu2947.realm");
        CHECK(project.get_realm_paths().size()==2); project.shutdown();
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_realm_manager()==manager.
    TEST_CASE("batch2947 initialized missing starting realm returns false without clearing manager") {
        Salix::Project project("Batch2947MissingDllUnknownStart","Root2947"); project.add_realm_path("Known2947","Known2947.realm"); project.set_starting_realm("Unknown2947");
        Salix::InitContext context{}; project.initialize(context); auto* manager=project.get_realm_manager(); REQUIRE(manager!=nullptr);
        CHECK_FALSE(project.load_starting_realm()); CHECK(project.get_realm_manager()==manager); project.shutdown();
    }
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_realm_manager()->get_active_realm()==first.
    TEST_CASE("batch2947 successful starting realm load can be repeated idempotently") {
        Salix::Project project("Batch2947MissingDllRepeatStart","Root2947"); project.add_realm_path("Main2947","Main2947.realm"); project.set_starting_realm("Main2947");
        Salix::InitContext context{}; project.initialize(context); REQUIRE(project.load_starting_realm()); auto* first=project.get_realm_manager()->get_active_realm(); REQUIRE(first!=nullptr);
        REQUIRE(project.load_starting_realm()); CHECK(project.get_realm_manager()->get_active_realm()==first); project.shutdown();
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_manager()==nullptr.
    TEST_CASE("batch2947 shutdown preserves persistent project metadata and realm mappings") {
        Salix::Project project("Batch2947MissingDllShutdown","Root2947"); project.add_realm_path("Main2947","Main2947.realm"); project.set_starting_realm("Main2947"); Salix::InitContext context{};
        project.initialize(context); project.shutdown(); CHECK(project.get_realm_manager()==nullptr); CHECK(project.get_name()=="Batch2947MissingDllShutdown"); CHECK(project.get_path()=="Root2947");
        CHECK(project.get_starting_realm()=="Main2947"); CHECK(project.get_realm_paths().at("Main2947")=="Main2947.realm");
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK_NOTHROW): project.render(nullptr).
    TEST_CASE("batch2947 update and render become harmless again after shutdown") {
        Salix::Project project("Batch2947MissingDllLifecycle","Root2947"); Salix::InitContext context{}; project.initialize(context); project.shutdown();
        CHECK_NOTHROW(project.update(1.0f)); CHECK_NOTHROW(project.render(nullptr)); CHECK(project.get_realm_manager()==nullptr);
    }
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_project_file_name()==project_file.
    TEST_CASE("batch2947 derived filenames remain stable across realm metadata mutations") {
        Salix::Project project("Stable2947","D:/Root2947"); const auto project_file=project.get_project_file_name(); const auto dll=project.get_game_dll_name();
        project.add_realm_path("R","R.realm"); project.set_starting_realm("R"); project.remove_realm_path("R.realm");
        CHECK(project.get_project_file_name()==project_file); CHECK(project.get_game_dll_name()==dll); CHECK(project.get_name()=="Stable2947"); CHECK(project.get_path()=="D:/Root2947");
    }
}

TEST_SUITE("Salix::management::ProjectBatch3347") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name()=="My Project #3347".
    TEST_CASE("batch3347 custom project preserves exact name root and derived filenames together") {
        Salix::Project project("My Project #3347","D:/Projects/My Project #3347"); CHECK(project.get_name()=="My Project #3347"); CHECK(project.get_path()=="D:/Projects/My Project #3347"); CHECK(project.get_project_file_name()=="My Project #3347.salixproj"); CHECK(project.get_game_dll_name()=="My Project #3347.dll");
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("World3347")=="three.realm".
    TEST_CASE("batch3347 adding same realm key repeatedly leaves one latest mapping") {
        Salix::Project project; project.add_realm_path("World3347","one.realm"); project.add_realm_path("World3347","two.realm"); project.add_realm_path("World3347","three.realm");
        REQUIRE(project.get_realm_paths().size()==1); CHECK(project.get_realm_paths().at("World3347")=="three.realm");
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("World")=="upper.realm".
    TEST_CASE("batch3347 case distinct realm keys coexist independently") {
        Salix::Project project; project.add_realm_path("World","upper.realm"); project.add_realm_path("world","lower.realm"); REQUIRE(project.get_realm_paths().size()==2); CHECK(project.get_realm_paths().at("World")=="upper.realm"); CHECK(project.get_realm_paths().at("world")=="lower.realm");
    }
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch3347 path removal remains exact and case sensitive") {
        Salix::Project project; project.add_realm_path("Realm3347","Scenes/Realm3347.realm"); CHECK_FALSE(project.remove_realm_path("scenes/realm3347.realm")); REQUIRE(project.get_realm_paths().size()==1); CHECK(project.remove_realm_path("Scenes/Realm3347.realm")); CHECK(project.get_realm_paths().empty());
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().size()==2.
    TEST_CASE("batch3347 shared path removals consume one mapping per successful call") {
        Salix::Project project; project.add_realm_path("A","shared3347.realm"); project.add_realm_path("B","shared3347.realm"); project.add_realm_path("C","shared3347.realm");
        CHECK(project.remove_realm_path("shared3347.realm")); CHECK(project.get_realm_paths().size()==2); CHECK(project.remove_realm_path("shared3347.realm")); CHECK(project.get_realm_paths().size()==1); CHECK(project.remove_realm_path("shared3347.realm")); CHECK(project.get_realm_paths().empty()); CHECK_FALSE(project.remove_realm_path("shared3347.realm"));
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_starting_realm()==" Realm 3347 ".
    TEST_CASE("batch3347 starting realm accepts whitespace exactly without touching mappings") {
        Salix::Project project; project.add_realm_path("Keep","keep.realm"); project.set_starting_realm("  Realm 3347  "); CHECK(project.get_starting_realm()=="  Realm 3347  "); CHECK(project.get_realm_paths().size()==1);
    }
    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_name()=="Stable3347".
    TEST_CASE("batch3347 preinitialization lifecycle sequence leaves persistent metadata untouched") {
        Salix::Project project("Stable3347","Root3347"); project.add_realm_path("Realm","realm3347.realm"); project.set_starting_realm("Realm");
        project.update(-1.f); project.render(nullptr); project.shutdown(); CHECK(project.get_name()=="Stable3347"); CHECK(project.get_path()=="Root3347"); CHECK(project.get_starting_realm()=="Realm"); CHECK(project.get_realm_paths().size()==1); CHECK(project.get_realm_manager()==nullptr);
    }
    // QA-006 teaching: Default realm generation depends on an initialized manager and selected shell. Where available, the fixture checks materialized starter content under its isolated root; no user project is modified.
    // Observable (CHECK): project.get_realm_manager()==nullptr.
    TEST_CASE("batch3347 default realm creation before initialization remains harmless with empty metadata") {
        Salix::Project project; CHECK_NOTHROW(project.create_and_save_default_realm()); CHECK(project.get_realm_manager()==nullptr); CHECK(project.get_realm_paths().empty()); CHECK(project.get_starting_realm().empty());
    }
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): &project.get_name()==name.
    TEST_CASE("batch3347 metadata getter references remain attached to project storage") {
        Salix::Project project("Ref3347","Root3347"); const std::string* name=&project.get_name(); const std::string* root=&project.get_path(); const std::string* version=&project.get_engine_version();
        project.add_realm_path("A","a.realm"); project.set_starting_realm("A"); CHECK(&project.get_name()==name); CHECK(&project.get_path()==root); CHECK(&project.get_engine_version()==version); CHECK(*name=="Ref3347"); CHECK(*root=="Root3347");
    }
    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): map->size()==2.
    TEST_CASE("batch3347 realm map reference remains stable while entries are inserted and removed") {
        Salix::Project project; const auto* map=&project.get_realm_paths(); project.add_realm_path("A","a3347.realm"); project.add_realm_path("B","b3347.realm"); REQUIRE(&project.get_realm_paths()==map); CHECK(map->size()==2); CHECK(project.remove_realm_path("a3347.realm")); CHECK(&project.get_realm_paths()==map); CHECK(map->size()==1);
    }
}
#include <cereal/archives/json.hpp>
#include <cereal/archives/binary.hpp>
#include <sstream>

TEST_SUITE("Salix::management::ProjectBatch3647") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name().empty().
    TEST_CASE("batch3647 empty custom project name still derives extension only filenames") {
        Salix::Project project("", "");
        CHECK(project.get_name().empty());
        CHECK(project.get_path().empty());
        CHECK(project.get_project_file_name() == ".salixproj");
        CHECK(project.get_game_dll_name() == ".dll");
        CHECK(project.get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_project_file_name() == "Game.v2 #3647.salixproj".
    TEST_CASE("batch3647 punctuation rich project name is preserved in derived filenames") {
        Salix::Project project("Game.v2 #3647", "D:/Root/Game.v2 #3647");
        CHECK(project.get_project_file_name() == "Game.v2 #3647.salixproj");
        CHECK(project.get_game_dll_name() == "Game.v2 #3647.dll");
        CHECK(project.get_name() == "Game.v2 #3647");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().begin()->first.empty().
    TEST_CASE("batch3647 empty realm key and empty path are stored as exact metadata") {
        Salix::Project project;
        project.add_realm_path("", "");
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().begin()->first.empty());
        CHECK(project.get_realm_paths().begin()->second.empty());
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch3647 empty mapped realm path can be removed from project metadata") {
        Salix::Project project;
        project.add_realm_path("Empty3647", "");
        CHECK(project.remove_realm_path(""));
        CHECK(project.get_realm_paths().empty());
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("") == "Second3647.realm".
    TEST_CASE("batch3647 replacing empty realm key preserves single latest mapping") {
        Salix::Project project;
        project.add_realm_path("", "First3647.realm");
        project.add_realm_path("", "Second3647.realm");
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().at("") == "Second3647.realm");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): restored.get_name() == source.get_name().
    TEST_CASE("batch3647 JSON roundtrip preserves default project metadata") {
        Salix::Project source;
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Project restored("Other", "OtherRoot");
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_name() == source.get_name());
        CHECK(restored.get_path() == source.get_path());
        CHECK(restored.get_project_file_name() == source.get_project_file_name());
        CHECK(restored.get_game_dll_name() == source.get_game_dll_name());
        CHECK(restored.get_engine_version() == source.get_engine_version());
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): restored.get_starting_realm() == "Game".
    TEST_CASE("batch3647 JSON roundtrip preserves configured realm map and starting realm") {
        Salix::Project source("Json3647", "Root/Json3647");
        source.add_realm_path("Menu", "Scenes/Menu3647.realm");
        source.add_realm_path("Game", "Scenes/Game3647.realm");
        source.set_starting_realm("Game");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Project restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_starting_realm() == "Game");
        CHECK(restored.get_realm_paths() == source.get_realm_paths());
        CHECK(restored.get_name() == "Json3647");
        CHECK(restored.get_path() == "Root/Json3647");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): restored.get_name() == source.get_name().
    TEST_CASE("batch3647 binary roundtrip preserves custom project metadata exactly") {
        Salix::Project source("Binary3647", "Root/Binary3647");
        source.add_realm_path("Main", "Main3647.realm");
        source.set_starting_realm("Main");
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::Project restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.get_name() == source.get_name());
        CHECK(restored.get_path() == source.get_path());
        CHECK(restored.get_project_file_name() == source.get_project_file_name());
        CHECK(restored.get_game_dll_name() == source.get_game_dll_name());
        CHECK(restored.get_realm_paths() == source.get_realm_paths());
        CHECK(restored.get_starting_realm() == source.get_starting_realm());
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): restored.get_name() == "Source3647".
    TEST_CASE("batch3647 JSON load completely replaces destination persistent realm metadata") {
        Salix::Project source("Source3647", "SourceRoot3647");
        source.add_realm_path("SourceRealm", "Source3647.realm");
        source.set_starting_realm("SourceRealm");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }

        Salix::Project restored("Destination3647", "DestinationRoot3647");
        restored.add_realm_path("OldRealm", "Old3647.realm");
        restored.set_starting_realm("OldRealm");
        { cereal::JSONInputArchive in(stream); in(restored); }

        CHECK(restored.get_name() == "Source3647");
        CHECK(restored.get_path() == "SourceRoot3647");
        REQUIRE(restored.get_realm_paths().size() == 1);
        CHECK(restored.get_realm_paths().count("SourceRealm") == 1);
        CHECK(restored.get_realm_paths().count("OldRealm") == 0);
        CHECK(restored.get_starting_realm() == "SourceRealm");
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): restored.get_realm_manager() == nullptr.
    TEST_CASE("batch3647 serialization never materializes runtime RealmManager state") {
        Salix::Project source("RuntimeLocal3647", "Root3647");
        source.add_realm_path("Main", "Main3647.realm");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Project restored;
        REQUIRE(restored.get_realm_manager() == nullptr);
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_realm_manager() == nullptr);
        CHECK(restored.get_realm_paths() == source.get_realm_paths());
    }
}

TEST_SUITE("Salix::management::ProjectBatch4347") {
    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm().empty().
    TEST_CASE("batch4347 starting realm can be explicitly cleared after assignment") {
        Salix::Project project;
        project.set_starting_realm("World4347");
        project.set_starting_realm("");
        CHECK(project.get_starting_realm().empty());
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name() == "Game_4347.v2!".
    TEST_CASE("batch4347 punctuation rich project name derives filenames verbatim") {
        Salix::Project project("Game_4347.v2!", "Root/4347");
        CHECK(project.get_name() == "Game_4347.v2!");
        CHECK(project.get_project_file_name() == "Game_4347.v2!.salixproj");
        CHECK(project.get_game_dll_name() == "Game_4347.v2!.dll");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): paths.begin()->first == "Alpha4347".
    TEST_CASE("batch4347 realm map preserves ordered independent key value pairs") {
        Salix::Project project;
        project.add_realm_path("Zeta4347", "Z.realm");
        project.add_realm_path("Alpha4347", "A.realm");
        const auto& paths = project.get_realm_paths();
        REQUIRE(paths.size() == 2);
        CHECK(paths.begin()->first == "Alpha4347");
        CHECK(paths.at("Zeta4347") == "Z.realm");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("Menu4347") == "MenuNew.realm".
    TEST_CASE("batch4347 replacing one realm path leaves unrelated mappings unchanged") {
        Salix::Project project;
        project.add_realm_path("Menu4347", "MenuOld.realm");
        project.add_realm_path("World4347", "World.realm");
        project.add_realm_path("Menu4347", "MenuNew.realm");
        REQUIRE(project.get_realm_paths().size() == 2);
        CHECK(project.get_realm_paths().at("Menu4347") == "MenuNew.realm");
        CHECK(project.get_realm_paths().at("World4347") == "World.realm");
    }

    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().count("Menu4347") == 0.
    TEST_CASE("batch4347 removing one mapped path preserves remaining realm metadata") {
        Salix::Project project;
        project.add_realm_path("Menu4347", "Menu4347.realm");
        project.add_realm_path("World4347", "World4347.realm");
        REQUIRE(project.remove_realm_path("Menu4347.realm"));
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().count("Menu4347") == 0);
        CHECK(project.get_realm_paths().at("World4347") == "World4347.realm");
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("batch4347 metadata mutations never materialize runtime realm manager") {
        Salix::Project project("Metadata4347", "Root4347");
        project.set_starting_realm("Main4347");
        project.add_realm_path("Main4347", "Main4347.realm");
        CHECK(project.get_realm_manager() == nullptr);
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("batch4347 shutdown before initialization remains a safe runtime no op") {
        Salix::Project project("Shutdown4347", "Root4347");
        project.add_realm_path("Main4347", "Main4347.realm");
        CHECK_NOTHROW(project.shutdown());
        CHECK(project.get_realm_manager() == nullptr);
        CHECK(project.get_realm_paths().count("Main4347") == 1);
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): restored.get_realm_paths().begin()->first.empty().
    TEST_CASE("batch4347 JSON roundtrip preserves empty realm key and path") {
        Salix::Project source("Json4347", "Root4347");
        source.add_realm_path("", "");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Project restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        REQUIRE(restored.get_realm_paths().size() == 1);
        CHECK(restored.get_realm_paths().begin()->first.empty());
        CHECK(restored.get_realm_paths().begin()->second.empty());
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): restored.get_realm_paths() == source.get_realm_paths().
    TEST_CASE("batch4347 binary roundtrip preserves multiple realm mappings and starting realm") {
        Salix::Project source("Binary4347", "Root/Binary4347");
        source.add_realm_path("Menu", "Scenes/Menu4347.realm");
        source.add_realm_path("Game", "Scenes/Game4347.realm");
        source.set_starting_realm("Game");
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::Project restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.get_realm_paths() == source.get_realm_paths());
        CHECK(restored.get_starting_realm() == "Game");
        CHECK(restored.get_name() == "Binary4347");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): restored.get_project_file_name() == "Source4347.salixproj".
    TEST_CASE("batch4347 JSON load replaces derived filenames with serialized source metadata") {
        Salix::Project source("Source4347", "SourceRoot4347");
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::Project restored("Destination4347", "DestinationRoot4347");
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.get_project_file_name() == "Source4347.salixproj");
        CHECK(restored.get_game_dll_name() == "Source4347.dll");
        CHECK(restored.get_engine_version() == "0.1.0-Alpha");
    }
}

TEST_SUITE("Salix::management::ProjectBatch5247") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name() == "Game 5247".
    TEST_CASE("batch5247 named project preserves root and derives filenames verbatim") {
        Salix::Project project("Game 5247", "D:/Projects/Game 5247");
        CHECK(project.get_name() == "Game 5247");
        CHECK(project.get_path() == "D:/Projects/Game 5247");
        CHECK(project.get_project_file_name() == "Game 5247.salixproj");
        CHECK(project.get_game_dll_name() == "Game 5247.dll");
        CHECK(project.get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name().empty().
    TEST_CASE("batch5247 empty project name still derives suffix-only filenames") {
        Salix::Project project("", "Root5247");
        CHECK(project.get_name().empty());
        CHECK(project.get_path() == "Root5247");
        CHECK(project.get_project_file_name() == ".salixproj");
        CHECK(project.get_game_dll_name() == ".dll");
    }

    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm() == "Menu5247".
    TEST_CASE("batch5247 starting realm may be replaced and explicitly cleared") {
        Salix::Project project;
        project.set_starting_realm("Menu5247");
        CHECK(project.get_starting_realm() == "Menu5247");
        project.set_starting_realm("World5247");
        CHECK(project.get_starting_realm() == "World5247");
        project.set_starting_realm("");
        CHECK(project.get_starting_realm().empty());
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("Menu5247") == "MenuNew5247.realm".
    TEST_CASE("batch5247 replacing one realm key preserves unrelated mappings") {
        Salix::Project project;
        project.add_realm_path("Menu5247", "MenuOld5247.realm");
        project.add_realm_path("World5247", "World5247.realm");
        project.add_realm_path("Menu5247", "MenuNew5247.realm");
        REQUIRE(project.get_realm_paths().size() == 2);
        CHECK(project.get_realm_paths().at("Menu5247") == "MenuNew5247.realm");
        CHECK(project.get_realm_paths().at("World5247") == "World5247.realm");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_realm_paths().at("Keep5247") == "Keep5247.realm".
    TEST_CASE("batch5247 missing realm removal returns false and preserves map") {
        Salix::Project project;
        project.add_realm_path("Keep5247", "Keep5247.realm");
        CHECK_FALSE(project.remove_realm_path("Missing5247.realm"));
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().at("Keep5247") == "Keep5247.realm");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch5247 mapped missing path is removed from metadata despite absent disk file") {
        Salix::Project project;
        project.add_realm_path("Remove5247", "__batch5247_missing__/Remove5247.realm");
        CHECK(project.remove_realm_path("__batch5247_missing__/Remove5247.realm"));
        CHECK(project.get_realm_paths().empty());
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("batch5247 shutdown before initialization preserves persistent metadata") {
        Salix::Project project("Shutdown5247", "Root5247");
        project.set_starting_realm("Main5247");
        project.add_realm_path("Main5247", "Main5247.realm");
        CHECK_NOTHROW(project.shutdown());
        CHECK(project.get_realm_manager() == nullptr);
        CHECK(project.get_starting_realm() == "Main5247");
        CHECK(project.get_realm_paths().at("Main5247") == "Main5247.realm");
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK_NOTHROW): project.render(nullptr).
    TEST_CASE("batch5247 preinitialization update and render remain complete no ops") {
        Salix::Project project("Lifecycle5247", "Root5247");
        project.add_realm_path("Main5247", "Main5247.realm");
        CHECK_NOTHROW(project.update(-5.247f));
        CHECK_NOTHROW(project.render(nullptr));
        CHECK(project.get_realm_manager() == nullptr);
        CHECK(project.get_realm_paths().count("Main5247") == 1);
    }

    // QA-006 teaching: Default realm generation depends on an initialized manager and selected shell. Where available, the fixture checks materialized starter content under its isolated root; no user project is modified.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("batch5247 default realm creation before initialization never materializes runtime manager") {
        Salix::Project project("Default5247", "Root5247");
        project.add_realm_path("Default", "Default5247.realm");
        project.set_starting_realm("Default");
        CHECK_NOTHROW(project.create_and_save_default_realm());
        CHECK(project.get_realm_manager() == nullptr);
        CHECK(project.get_starting_realm() == "Default");
        CHECK(project.get_realm_paths().at("Default") == "Default5247.realm");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): first.get_realm_paths().at("Main") == "First.realm".
    TEST_CASE("batch5247 separate projects retain independent metadata maps and starting realms") {
        Salix::Project first("First5247", "RootA");
        Salix::Project second("Second5247", "RootB");
        first.add_realm_path("Main", "First.realm");
        first.set_starting_realm("Main");
        second.add_realm_path("Main", "Second.realm");
        second.set_starting_realm("Other");
        CHECK(first.get_realm_paths().at("Main") == "First.realm");
        CHECK(second.get_realm_paths().at("Main") == "Second.realm");
        CHECK(first.get_starting_realm() == "Main");
        CHECK(second.get_starting_realm() == "Other");
    }
}

TEST_SUITE("Salix::management::ProjectBatch5747") {
    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name() == "Game 5747".
    TEST_CASE("batch5747 named project derives filenames without rewriting root") {
        Salix::Project project("Game 5747", "D:/Projects/Game 5747");
        CHECK(project.get_name() == "Game 5747");
        CHECK(project.get_path() == "D:/Projects/Game 5747");
        CHECK(project.get_project_file_name() == "Game 5747.salixproj");
        CHECK(project.get_game_dll_name() == "Game 5747.dll");
        CHECK(project.get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): project.get_name().empty().
    TEST_CASE("batch5747 empty project name derives suffix only filenames") {
        Salix::Project project("", "Root5747");
        CHECK(project.get_name().empty());
        CHECK(project.get_path() == "Root5747");
        CHECK(project.get_project_file_name() == ".salixproj");
        CHECK(project.get_game_dll_name() == ".dll");
    }

    // QA-006 teaching: Starting realm is independent metadata until loading selects a registered realm. Replacement/clearing and failure checks preserve the intended project state.
    // Observable (CHECK): project.get_starting_realm() == "World5747".
    TEST_CASE("batch5747 starting realm supports repeated replacement and clearing") {
        Salix::Project project;
        project.set_starting_realm("Menu5747");
        project.set_starting_realm("World5747");
        CHECK(project.get_starting_realm() == "World5747");
        project.set_starting_realm("");
        CHECK(project.get_starting_realm().empty());
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("Menu5747") == "Scenes/Menu5747.realm".
    TEST_CASE("batch5747 independent realm keys retain independent paths") {
        Salix::Project project;
        project.add_realm_path("Menu5747", "Scenes/Menu5747.realm");
        project.add_realm_path("World5747", "Scenes/World5747.realm");
        REQUIRE(project.get_realm_paths().size() == 2);
        CHECK(project.get_realm_paths().at("Menu5747") == "Scenes/Menu5747.realm");
        CHECK(project.get_realm_paths().at("World5747") == "Scenes/World5747.realm");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().at("World5747") == "New5747.realm".
    TEST_CASE("batch5747 existing realm key replacement does not duplicate entry") {
        Salix::Project project;
        project.add_realm_path("World5747", "Old5747.realm");
        project.add_realm_path("World5747", "New5747.realm");
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().at("World5747") == "New5747.realm");
    }

    // QA-006 teaching: Remove by matching path value updates realm metadata only, even when the physical file is absent; an unmatched path leaves mappings intact. It is not disk deletion.
    // Observable (CHECK): project.get_realm_paths().at("Keep5747") == "Keep5747.realm".
    TEST_CASE("batch5747 missing realm path removal preserves all mappings") {
        Salix::Project project;
        project.add_realm_path("Keep5747", "Keep5747.realm");
        CHECK_FALSE(project.remove_realm_path("Missing5747.realm"));
        REQUIRE(project.get_realm_paths().size() == 1);
        CHECK(project.get_realm_paths().at("Keep5747") == "Keep5747.realm");
    }

    // QA-006 teaching: The realm map is keyed by name; assigning an existing key replaces its path, while unrelated keys and separate Project instances retain their own metadata.
    // Observable (CHECK): project.get_realm_paths().empty().
    TEST_CASE("batch5747 mapped absent realm path is removed from metadata") {
        Salix::Project project;
        project.add_realm_path("Remove5747", "__batch5747_missing__/Remove5747.realm");
        CHECK(project.remove_realm_path("__batch5747_missing__/Remove5747.realm"));
        CHECK(project.get_realm_paths().empty());
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK): project.get_realm_manager() == nullptr.
    TEST_CASE("batch5747 shutdown before initialization preserves persistent metadata") {
        Salix::Project project("Shutdown5747", "Root5747");
        project.set_starting_realm("Main5747");
        project.add_realm_path("Main5747", "Main5747.realm");
        CHECK_NOTHROW(project.shutdown());
        CHECK(project.get_realm_manager() == nullptr);
        CHECK(project.get_starting_realm() == "Main5747");
        CHECK(project.get_realm_paths().at("Main5747") == "Main5747.realm");
    }

    // QA-006 teaching: Project owns a unique RealmManager at runtime. Initialization creates configured shells, dispatch is conditional on the manager/selection, and shutdown releases it without erasing persistent project metadata.
    // Observable (CHECK_NOTHROW): project.render(nullptr).
    TEST_CASE("batch5747 preinitialization update and render remain no ops") {
        Salix::Project project("Lifecycle5747", "Root5747");
        project.add_realm_path("Main5747", "Main5747.realm");
        CHECK_NOTHROW(project.update(-5.747f));
        CHECK_NOTHROW(project.render(nullptr));
        CHECK(project.get_realm_manager() == nullptr);
        CHECK(project.get_realm_paths().count("Main5747") == 1);
    }

    // QA-006 teaching: Name/root metadata and derived file/DLL names remain separate values; check the precise derived string or independent field in this case, not existence of a corresponding binary.
    // Observable (CHECK): first.get_realm_paths().at("Main") == "First5747.realm".
    TEST_CASE("batch5747 separate projects retain independent persistent metadata") {
        Salix::Project first("First5747", "RootA5747");
        Salix::Project second("Second5747", "RootB5747");
        first.add_realm_path("Main", "First5747.realm");
        first.set_starting_realm("Main");
        second.add_realm_path("Main", "Second5747.realm");
        second.set_starting_realm("Other5747");
        CHECK(first.get_realm_paths().at("Main") == "First5747.realm");
        CHECK(second.get_realm_paths().at("Main") == "Second5747.realm");
        CHECK(first.get_starting_realm() == "Main");
        CHECK(second.get_starting_realm() == "Other5747");
    }
}



namespace {
class Batch7372ProjectSandbox {
public:
    Batch7372ProjectSandbox() {
        static std::atomic<unsigned long> counter{0};
        std::error_code ec;

        old_cwd = std::filesystem::current_path(ec);
        if (ec) {
            return;
        }

        root = std::filesystem::temp_directory_path(ec);
        if (ec) {
            return;
        }

        root /= "SalixGameStudio_Batch7372_Project_" + std::to_string(++counter);
        std::filesystem::create_directories(root / "src" / "Sandbox" / "TestProject", ec);
        if (ec) {
            return;
        }

        std::filesystem::current_path(root, ec);
        ready = !ec;
    }

    ~Batch7372ProjectSandbox() {
        std::error_code ec;
        if (!old_cwd.empty()) {
            std::filesystem::current_path(old_cwd, ec);
        }
        ec.clear();
        if (!root.empty()) {
            std::filesystem::remove_all(root, ec);
        }
    }

    std::filesystem::path saved_default_realm() const {
        return root / "src" / "Sandbox" / "TestProject" / "Default.realm";
    }

    bool ready = false;
    std::filesystem::path root;
    std::filesystem::path old_cwd;
};
}

TEST_SUITE("Salix::management::ProjectBatch7372") {
    // QA-006 teaching: Default realm generation depends on an initialized manager and selected shell. Where available, the fixture checks materialized starter content under its isolated root; no user project is modified.
    // Observable (CHECK): project.get_realm_manager()->get_active_realm() == nullptr.
    TEST_CASE("batch7372 default realm creation exits safely when initialized project has no Default shell") {
        Batch7372ProjectSandbox sandbox;
        REQUIRE(sandbox.ready);

        Salix::Project project("Batch7372NoDefault", "Root7372");
        Salix::InitContext context{};
        project.initialize(context);

        REQUIRE(project.get_realm_manager() != nullptr);
        CHECK(project.get_realm_manager()->get_active_realm() == nullptr);

        CHECK_NOTHROW(project.create_and_save_default_realm());

        CHECK(project.get_realm_manager()->get_active_realm() == nullptr);
        CHECK_FALSE(std::filesystem::exists(sandbox.saved_default_realm()));
        project.shutdown();
    }

    // QA-006 teaching: Default realm generation depends on an initialized manager and selected shell. Where available, the fixture checks materialized starter content under its isolated root; no user project is modified.
    // Observable (CHECK): realm->get_name() == "Default".
    TEST_CASE("batch7372 default realm creation materializes player content and saves inside isolated sandbox") {
        Batch7372ProjectSandbox sandbox;
        REQUIRE(sandbox.ready);

        MockIRenderer renderer;
        Salix::AssetManager asset_manager;
        asset_manager.initialize(&renderer);

        Salix::InitContext context{};
        context.asset_manager = &asset_manager;
        context.renderer = &renderer;

        Salix::Project project("Batch7372Default", "Root7372");
        project.add_realm_path("Default", "Default.realm");
        project.initialize(context);

        REQUIRE(project.get_realm_manager() != nullptr);
        REQUIRE(project.get_realm_manager()->get_active_realm() == nullptr);

        Salix::ScriptFactory::get().register_script(
            "PlayerMovement",
            [] { return std::make_unique<Salix::ScriptElement>(); });

        project.create_and_save_default_realm();

        Salix::Realm* realm = project.get_realm_manager()->get_active_realm();
        REQUIRE(realm != nullptr);
        CHECK(realm->get_name() == "Default");

        Salix::Entity* player = realm->get_entity_by_name("Player");
        REQUIRE(player != nullptr);
        CHECK(player->get_transform() != nullptr);

        Salix::Sprite2D* sprite = player->get_element<Salix::Sprite2D>();
        REQUIRE(sprite != nullptr);
        CHECK(sprite->get_texture_path() == "Assets/Images/test.png");
        CHECK(sprite->get_texture() != nullptr);
        CHECK(renderer.load_texture_calls == 1);

        CHECK(player->get_element<Salix::ScriptElement>() != nullptr);
        CHECK(std::filesystem::is_regular_file(sandbox.saved_default_realm()));

        project.shutdown();
        asset_manager.shutdown();
    }
}

namespace {
class Batch7377ProjectCwdGuard {
public:
    Batch7377ProjectCwdGuard() {
        std::error_code ec;
        old_cwd = std::filesystem::current_path(ec);
        if (ec) {
            return;
        }

        repo_root = std::filesystem::path(__FILE__);
        for (int i = 0; i < 5; ++i) {
            repo_root = repo_root.parent_path();
        }

        if (!std::filesystem::is_regular_file(repo_root / "CmakeLists.txt", ec)) {
            return;
        }

        std::filesystem::current_path(repo_root, ec);
        ready = !ec;
    }

    ~Batch7377ProjectCwdGuard() {
        std::error_code ec;
        if (!old_cwd.empty()) {
            std::filesystem::current_path(old_cwd, ec);
        }
    }

    bool ready = false;
    std::filesystem::path old_cwd;
    std::filesystem::path repo_root;
};
}

TEST_SUITE("Salix::management::ProjectBatch7377") {
    // QA-006 teaching: Initialization builds the runtime RealmManager and attempts the library path; the real plugin branch is a provisional loading probe, not proof that gameplay scripting works.
    // Observable (CHECK): std::string(probe->get_class_name()) == "ScriptElement".
    TEST_CASE("batch7377 project initialization reaches successful real plugin load branch") {
        Batch7377ProjectCwdGuard cwd;
        REQUIRE(cwd.ready);
        REQUIRE(std::filesystem::is_regular_file(
            cwd.repo_root / "build" / "Debug" / "Batch7376ScriptPlugin.dll"));

        Salix::InitContext context{};
        Salix::Project project("Debug/Batch7376ScriptPlugin", "Root7377");

        project.initialize(context);

        REQUIRE(project.get_realm_manager() != nullptr);
        auto probe = Salix::ScriptFactory::get().create_script("Batch7376FixtureProbe");
        REQUIRE(probe != nullptr);
        CHECK(std::string(probe->get_class_name()) == "ScriptElement");

        Salix::ScriptLoader loader;
        CHECK_NOTHROW(loader.shutdown_plugin());
        project.shutdown();
    }
}
