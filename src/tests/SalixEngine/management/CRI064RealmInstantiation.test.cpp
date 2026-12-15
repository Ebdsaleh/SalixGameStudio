// QA-006: CRI064RealmDirectory owns an isolated temporary Realm tree and deletes only its own files. RealmManager's runtime instantiation loads a saved Realm into separate owned live Entities.
// The authored Realm and runtime shell are distinct: initialization context, path containment, stable entity GUIDs and byte-preserving failure/cleanup are part of the contract.
// CRI064: runtime Realm instantiation, with exclusively owned test files.
#include <doctest.h>
#include <Salix/assets/AssetManager.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/SimpleGuid.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Transform.h>
#include <Salix/management/RealmManager.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>

namespace {
    namespace fs = std::filesystem;
    class CRI064RealmDirectory final {
    public:
        CRI064RealmDirectory() {
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            const auto parent = fs::temp_directory_path();
            for (unsigned i = 0; i < 100; ++i) {
                auto candidate = parent / ("salix_cri064_" + std::to_string(stamp) + "_" + std::to_string(i));
                if (fs::create_directory(candidate)) {
                    root = std::move(candidate);
                    return;
                }
            }
            throw std::runtime_error("Could not allocate isolated Realm directory");
        }
        ~CRI064RealmDirectory() {
            std::error_code ec;
            fs::remove_all(root, ec);
        }
        CRI064RealmDirectory(const CRI064RealmDirectory&) = delete;
        CRI064RealmDirectory& operator=(const CRI064RealmDirectory&) = delete;
        fs::path root;
    };

    std::string cri064_bytes(const fs::path& path) {
        std::ifstream in(path, std::ios::binary);
        REQUIRE(in.is_open());
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
}

TEST_SUITE("CRI064") {
    // QA-006 teaching: Persist an authored nested Realm, replace an empty active shell with independently owned runtime entities carrying the original GUID/transform, and preserve authored file bytes after update/render/shutdown.
    TEST_CASE("runtime Realm instantiation replaces shell with independent persisted entities") {
        CRI064RealmDirectory dir;
        const auto path = dir.root / "Assets/Realms/Nested/Level.realm";
        fs::create_directories(path.parent_path());
        Salix::Realm authored("OldName", "OldPath.realm");
        auto* entity = authored.create_entity("PersistedEntity");
        REQUIRE(entity != nullptr);
        const auto id = entity->get_id();
        REQUIRE(entity->get_transform() != nullptr);
        entity->get_transform()->set_position(3.0f, 5.0f, 7.0f);
        REQUIRE(authored.save_to_file(path.string()));
        const auto before = cri064_bytes(path);

        Salix::AssetManager assets;
        Salix::InitContext context{};
        context.asset_manager = &assets;
        Salix::RealmManager manager;
        manager.initialize(context);
        auto* shell = manager.create_realm("Start", "Assets/Realms/Nested/Level.realm");
        REQUIRE(shell != nullptr);
        REQUIRE(manager.set_active_realm("Start"));
        CHECK(shell->get_entities().empty());
        REQUIRE(manager.instantiate_active_realm(dir.root.string()));
        auto* runtime = manager.get_active_realm();
        REQUIRE(runtime != nullptr);
        CHECK(runtime->get_name() == "Start");
        CHECK(runtime->get_path() == "Assets/Realms/Nested/Level.realm");
        REQUIRE(runtime->get_entities().size() == 1);
        auto* live = runtime->get_entity_by_id(id);
        REQUIRE(live != nullptr);
        CHECK(live != entity);
        REQUIRE(live->get_transform() != nullptr);
        CHECK(live->get_transform()->get_position().x == doctest::Approx(3.0f));
        CHECK(live->get_transform()->get_position().y == doctest::Approx(5.0f));
        CHECK(live->get_transform()->get_position().z == doctest::Approx(7.0f));
        live->get_transform()->set_position(8.0f, 9.0f, 10.0f);
        CHECK(entity->get_transform()->get_position().x == doctest::Approx(3.0f));
        CHECK(manager.set_active_realm("Start"));
        CHECK(manager.get_active_realm() == runtime);
        CHECK_NOTHROW(manager.update(0.016f));
        CHECK_NOTHROW(manager.render(nullptr));
        manager.shutdown();
        CHECK(manager.get_active_realm() == nullptr);
        CHECK(cri064_bytes(path) == before);
    }

    // QA-006 teaching: Missing AssetManager, missing/incorrect selected Realm registration and duplicate names must reject without changing active shell or creating any files.
    TEST_CASE("runtime Realm instantiation rejects unavailable context and invalid selection") {
        CRI064RealmDirectory dir;
        Salix::RealmManager manager;
        Salix::InitContext context{};
        manager.initialize(context);
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        auto* shell = manager.create_realm("Start", "Assets/Realms/Start.realm");
        REQUIRE(shell != nullptr);
        REQUIRE(manager.set_active_realm("Start"));
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        Salix::AssetManager assets;
        context.asset_manager = &assets;
        manager.initialize(context);
        shell->set_name("NotRegistered");
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        REQUIRE(manager.create_realm("Other", "Other.realm") != nullptr);
        shell->set_name("Other");
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        CHECK(manager.get_active_realm() == shell);
        CHECK(fs::is_empty(dir.root));
    }

    // QA-006 teaching: Reject relative roots, absolute/traversal/bad paths, missing files and malformed runtime JSON before changing active Realm or overwriting its saved bytes.
    TEST_CASE("runtime Realm instantiation rejects invalid paths and failed deserialization") {
        CRI064RealmDirectory dir;
        Salix::AssetManager assets;
        Salix::InitContext context{};
        context.asset_manager = &assets;
        Salix::RealmManager manager;
        manager.initialize(context);
        auto* shell = manager.create_realm("Start", "Assets/Realms/Start.realm");
        REQUIRE(shell != nullptr);
        REQUIRE(manager.set_active_realm("Start"));
        CHECK_FALSE(manager.instantiate_active_realm("relative_root"));
        shell->set_path((dir.root / "Absolute.realm").string());
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        shell->set_path("../Outside.realm");
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        shell->set_path(".");
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        shell->set_path("Assets/Realms/Start.realm");
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        CHECK(manager.get_active_realm() == shell);
        const auto path = dir.root / shell->get_path();
        fs::create_directories(path.parent_path());
        {
            std::ofstream out(path, std::ios::binary);
            REQUIRE(out.is_open());
            out << "{";
            out.close();
            REQUIRE(out.good());
        }
        CHECK_FALSE(manager.instantiate_active_realm(dir.root.string()));
        CHECK(manager.get_active_realm() == shell);
        CHECK(shell->get_entities().empty());
        CHECK(cri064_bytes(path) == "{");
    }
}
