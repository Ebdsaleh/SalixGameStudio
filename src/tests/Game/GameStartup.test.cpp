// QA-006 educational contract: the exported Game.dll factory and GameState consume an explicitly selected project/Realm; they must not fabricate or mutate authored source data.
// StartupEngineStub is deliberately not a running Engine; isolated temporary project roots, captured errors and injected asset/renderer services characterize rejection and rollback.
// Later native SDL/OpenGL cases truly initialize renderers and assert saved runtime sprite presentation. These cross-DLL Game/Editor/Renderer fixtures are integration behavior, not a claim of fresh native execution or universal GPU support.
// File byte and g_project_root_path sentinels protect user authored Realms, persistent selections and root-lease cleanup across failure/exit.
// CRI060: characterize the public Game.dll boundary without opening a project.
#include <doctest.h>
#include <Game/GameAPI.h>
#include <Editor/management/AuthoredRealmBuilder.h>
#include <Salix/management/ProjectDescriptor.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineInterface.h>
#include <Salix/assets/AssetManager.h>
#include <Salix/management/ProjectConfig.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/Project.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Camera.h>
#include <Salix/rendering/PlanarPresentationPass.h>
#include <Salix/rendering/sdl/SDLRenderer.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/window/WindowConfig.h>
#include <cstdlib>
#include <Tests/SalixEngine/mocking/rendering/MockIRenderer.h>
#include <cereal/archives/json.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {
    using namespace Salix;

    // A valid EngineInterface object, not an initialized application or renderer.
    class StartupEngineStub final : public EngineInterface {
    public:
        void switch_state(AppStateType) override { ++transition_calls; }
        void set_mode(EngineMode value) override { mode = value; }
        EngineMode get_mode() const override { return mode; }
        bool is_running() const override { return running; }
        const bool is_running(bool value) override { running = value; return running; }
        float get_time_scale() const override { return time_scale; }
        void set_time_scale(float value) override { time_scale = value; }

        int transition_calls = 0;
        EngineMode mode = EngineMode::Game;
        bool running = false;
        float time_scale = 1.0f;
    };

    class ErrorCapture final {
    public:
        ErrorCapture() : previous(std::cerr.rdbuf(buffer.rdbuf())) {}
        ~ErrorCapture() { std::cerr.rdbuf(previous); }
        ErrorCapture(const ErrorCapture&) = delete;
        ErrorCapture& operator=(const ErrorCapture&) = delete;
        std::string str() const { return buffer.str(); }
    private:
        std::ostringstream buffer;
        std::streambuf* previous;
    };
}

TEST_SUITE("CRI060") {
    // QA-006 teaching: Game-mode factory calls return distinct owned IAppState allocations; destroying one must not invalidate the other or require startup to call safe lifecycle methods.
    TEST_CASE("Game DLL factory returns separately owned game states") {
        std::unique_ptr<Salix::IAppState> first(create_game_state(Salix::AppStateType::Game));
        std::unique_ptr<Salix::IAppState> second(create_game_state(Salix::AppStateType::Game));
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        CHECK(first.get() != second.get());
        first.reset();
        CHECK_NOTHROW(second->update(0.016f));
        CHECK_NOTHROW(second->render(nullptr));
        CHECK_NOTHROW(second->on_exit());
    }

    // QA-006 teaching: Factory must reject None, Launch, Editor, Options and unsupported enum values rather than construct a GameState for other DLL owners.
    TEST_CASE("Game DLL factory rejects non-game and unknown state types") {
        const Salix::AppStateType unsupported[] = {
            Salix::AppStateType::None, Salix::AppStateType::Launch,
            Salix::AppStateType::Editor, Salix::AppStateType::Options,
            static_cast<Salix::AppStateType>(-1)
        };
        for (const auto type : unsupported) {
            std::unique_ptr<Salix::IAppState> state(create_game_state(type));
            CHECK(state == nullptr);
        }
    }

    // QA-006 teaching: Before on_enter, update/render/repeated exit are harmless and cannot change the process-wide project root.
    TEST_CASE("Inactive game state tolerates update render and repeated exit") {
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        const auto root_before = Salix::g_project_root_path;
        CHECK_NOTHROW(state->update(0.0f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK(Salix::g_project_root_path == root_before);
    }

    // QA-006 teaching: Startup with missing EngineInterface fails early, reports exact dependency and leaves global project root untouched.
    TEST_CASE("Missing engine rejects startup before changing project root") {
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        Salix::InitContext context{};
        const auto root_before = Salix::g_project_root_path;
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("Engine is null") != std::string::npos);
        CHECK(Salix::g_project_root_path == root_before);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
    }

    // QA-006 teaching: A context with Engine but no AssetManager also fails without committing an active Game session or changing root.
    TEST_CASE("Missing asset manager rejects startup before changing project root") {
        StartupEngineStub engine;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        Salix::InitContext context{};
        context.engine = &engine;
        context.engine_mode = Salix::EngineMode::Game;
        const auto root_before = Salix::g_project_root_path;
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("AssetManager is null") != std::string::npos);
        CHECK(Salix::g_project_root_path == root_before);
        CHECK(engine.transition_calls == 0);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
    }
}

namespace {
    // Keep the test process in an exclusively owned directory while the
    // legacy native-plugin loader still resolves DLL paths from the CWD.
    // The selected project descriptor is passed explicitly, not derived from CWD.
    class IsolatedStartupDirectory final {
    public:
        IsolatedStartupDirectory()
            : original_cwd(std::filesystem::current_path()),
              original_root(Salix::g_project_root_path) {
            namespace fs = std::filesystem;
            const auto parent = fs::temp_directory_path();
            const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
            for (unsigned i = 0; i < 100; ++i) {
                const auto candidate = parent / ("salix_cri061_" + std::to_string(stamp)
                    + "_" + std::to_string(i));
                if (fs::create_directory(candidate)) {
                    owned = candidate;
                    break;
                }
            }
            if (owned.empty()) throw std::runtime_error("Could not allocate isolated test directory");
            try {
                fs::current_path(owned);
            } catch (...) {
                std::error_code ec;
                fs::remove(owned, ec);
                throw;
            }
        }

        ~IsolatedStartupDirectory() {
            Salix::g_project_root_path.swap(original_root);
            std::error_code ec;
            std::filesystem::current_path(original_cwd, ec);
            // Never remove a directory if we could not leave it.
            if (!ec) std::filesystem::remove_all(owned, ec);
        }

        IsolatedStartupDirectory(const IsolatedStartupDirectory&) = delete;
        IsolatedStartupDirectory& operator=(const IsolatedStartupDirectory&) = delete;

        std::filesystem::path descriptor() const {
            return owned / "Selected Project" / "CustomGame.salixproj";
        }
        const std::filesystem::path& root() const { return owned; }

    private:
        std::filesystem::path original_cwd;
        std::filesystem::path original_root;
        std::filesystem::path owned;
    };
}

TEST_SUITE("CRI061") {
    // QA-006 teaching: A selected descriptor path that does not exist must not cause the Game DLL to invent project metadata/files.
    TEST_CASE("Game startup missing descriptor does not create project data") {
        IsolatedStartupDirectory directory;
        StartupEngineStub engine;
        Salix::AssetManager assets;
        Salix::ProjectManager selection;
        selection.set_project_to_load(directory.descriptor().string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        REQUIRE_FALSE(std::filesystem::exists(directory.descriptor()));
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("Could not load project from file") != std::string::npos);
        CHECK(errors.str().find("Project descriptor is not a regular file") != std::string::npos);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->on_exit());
        CHECK(std::filesystem::is_empty(directory.root()));
    }

    // QA-006 teaching: Malformed selected project bytes remain exactly unchanged; failure must not rewrite or auto-repair a user's descriptor.
    TEST_CASE("Game startup malformed descriptor preserves original project bytes") {
        IsolatedStartupDirectory directory;
        const auto path = directory.descriptor();
        std::filesystem::create_directories(path.parent_path());
        const std::string malformed = "{";
        {
            std::ofstream output(path, std::ios::binary);
            REQUIRE(output.is_open());
            output << malformed;
            output.close();
            REQUIRE(output.good());
        }
        StartupEngineStub engine;
        Salix::AssetManager assets;
        Salix::ProjectManager selection;
        selection.set_project_to_load(directory.descriptor().string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("Failed to deserialize project config") != std::string::npos);
        CHECK(errors.str().find("Could not load project from file") != std::string::npos);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->on_exit());
        std::ifstream input(path, std::ios::binary);
        REQUIRE(input.is_open());
        const std::string actual((std::istreambuf_iterator<char>(input)),
                                  std::istreambuf_iterator<char>());
        CHECK(actual == malformed);
        CHECK(std::distance(std::filesystem::directory_iterator(path.parent_path()),
                            std::filesystem::directory_iterator()) == 1);
    }
}

TEST_SUITE("CRI062") {
    // QA-006 teaching: An absent configured starting Realm must not overwrite an existing authored Default realm as a fallback.
    TEST_CASE("Missing configured starting realm must not overwrite authored Default realm") {
        IsolatedStartupDirectory directory;
        const auto descriptor = directory.descriptor();
        const auto project_root = descriptor.parent_path();
        const auto authored_realm = project_root / "Assets" / "Realms" / "Default.realm";
        const std::string authored_bytes = "CRI062 authored realm sentinel: do not overwrite\n";
        std::filesystem::create_directories(authored_realm.parent_path());
        {
            std::ofstream output(authored_realm, std::ios::binary);
            REQUIRE(output.is_open());
            output << authored_bytes;
            output.close();
            REQUIRE(output.good());
        }
        // Syntactically valid descriptor with invalid starting Realm reference.
        // Shared validation must reject before native activation.
        Salix::ProjectConfig config;
        config.project_data.project_path = project_root.string();
        config.project_data.project_file_name = descriptor.filename().string();
        config.project_data.project_name = "__CRI062_NoPlugin__";
        config.project_data.starting_realm = "AbsentStartingRealm";
        config.project_data.realms.emplace_back("Default", "Assets/Realms/Default.realm");
        config.build_settings.game_dll_name = "__CRI062_NoPlugin__.dll";
        {
            std::ofstream output(descriptor);
            REQUIRE(output.is_open());
            {
                cereal::JSONOutputArchive archive(output);
                archive(config);
            }
            output.close();
            REQUIRE(output.good());
        }
        const auto read_bytes = [](const std::filesystem::path& file) {
            std::ifstream input(file, std::ios::binary);
            REQUIRE(input.is_open());
            return std::string(std::istreambuf_iterator<char>(input),
                               std::istreambuf_iterator<char>());
        };
        const std::string descriptor_before = read_bytes(descriptor);
        REQUIRE_FALSE(std::filesystem::exists(directory.root() / "build" / "__CRI062_NoPlugin__.dll"));

        StartupEngineStub engine;
        Salix::AssetManager assets;
        Salix::ProjectManager selection;
        selection.set_project_to_load(directory.descriptor().string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("Unknown starting realm") != std::string::npos);
        CHECK(errors.str().find("Could not load project from file") != std::string::npos);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->on_exit());
        CHECK(read_bytes(authored_realm) == authored_bytes);
        CHECK(read_bytes(descriptor) == descriptor_before);
        CHECK(std::distance(std::filesystem::directory_iterator(authored_realm.parent_path()),
                            std::filesystem::directory_iterator()) == 1);
    }
}


TEST_SUITE("CRI063") {
    // QA-006 teaching: Missing ProjectManager or a nonabsolute selection is invalid startup input; do not fall back to the process current directory.
    TEST_CASE("Game startup rejects absent selection manager or nonabsolute selection") {
        IsolatedStartupDirectory directory;
        StartupEngineStub engine;
        Salix::AssetManager assets;
        Salix::ProjectManager selection;
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.engine_mode = Salix::EngineMode::Game;
        const auto root_before = Salix::g_project_root_path;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("No project selection manager") != std::string::npos);
        context.project_manager = &selection;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("An absolute project descriptor path is required") != std::string::npos);
        selection.set_project_to_load("relative.salixproj");
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(Salix::g_project_root_path == root_before);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK(std::filesystem::is_empty(directory.root()));
    }

    // QA-006 teaching: Game must read the explicit ProjectManager-selected descriptor, not any historical Sandbox path.
    TEST_CASE("Game startup reads selected descriptor rather than legacy sandbox path") {
        IsolatedStartupDirectory directory;
        const auto root_before = Salix::g_project_root_path;
        const auto selected = directory.descriptor();
        std::filesystem::create_directories(selected.parent_path());
        { std::ofstream out(selected); out << "{"; }
        REQUIRE(std::filesystem::is_regular_file(selected));
        StartupEngineStub engine;
        Salix::AssetManager assets;
        Salix::ProjectManager selection;
        selection.set_project_to_load(selected.string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        ErrorCapture errors;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("Failed to deserialize project config") != std::string::npos);
        CHECK(errors.str().find("Path does not exist") == std::string::npos);
        CHECK(errors.str().find(selected.filename().string()) != std::string::npos);
        CHECK(Salix::g_project_root_path == root_before);
        CHECK(selection.get_project_to_load() == selected.string());
        CHECK(selection.get_active_project() == nullptr);
        CHECK_NOTHROW(state->on_exit());
    }
}

namespace {
    void write_cri064_descriptor(const IsolatedStartupDirectory& directory) {
        const auto descriptor = directory.descriptor();
        std::filesystem::create_directories(descriptor.parent_path());
        Salix::ProjectConfig config;
        // Deliberately stale saved root: Game's explicit selection is authoritative.
        config.project_data.project_path = (directory.root() / "Old Location").string();
        config.project_data.project_file_name = descriptor.filename().string();
        config.project_data.project_name = "__CRI064_NoPlugin__";
        config.project_data.starting_realm = "Start";
        config.project_data.realms.emplace_back("Start", "Assets/Realms/Nested/Level.realm");
        config.build_settings.game_dll_name = "__CRI064_NoPlugin__.dll";
        std::ofstream output(descriptor);
        REQUIRE(output.is_open());
        {
            cereal::JSONOutputArchive archive(output);
            archive(config);
        }
        output.close();
        REQUIRE(output.good());
    }

    std::string cri064_read_bytes(const std::filesystem::path& path) {
        std::ifstream input(path, std::ios::binary);
        REQUIRE(input.is_open());
        return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    }

    class OutputCapture064 final {
    public:
        OutputCapture064() : previous(std::cout.rdbuf(buffer.rdbuf())) {}
        ~OutputCapture064() { std::cout.rdbuf(previous); }
        OutputCapture064(const OutputCapture064&) = delete;
        OutputCapture064& operator=(const OutputCapture064&) = delete;
        std::string str() const { return buffer.str(); }
    private:
        std::ostringstream buffer;
        std::streambuf* previous;
    };
}

TEST_SUITE("CRI064") {
    // QA-006 teaching: Missing or malformed selected Realm is rejected in both negative subcases without writing a substitute file or descriptor.
    TEST_CASE("Game startup rejects missing or malformed selected realm file without writing it") {
        IsolatedStartupDirectory directory;
        write_cri064_descriptor(directory);
        const auto descriptor = directory.descriptor();
        const auto realm_file = descriptor.parent_path() / "Assets/Realms/Nested/Level.realm";
        const auto descriptor_bytes = cri064_read_bytes(descriptor);
        bool malformed = false;
        SUBCASE("missing file") { REQUIRE_FALSE(std::filesystem::exists(realm_file)); }
        SUBCASE("malformed file") {
            malformed = true;
            std::filesystem::create_directories(realm_file.parent_path());
            std::ofstream output(realm_file, std::ios::binary);
            REQUIRE(output.is_open());
            output << "{";
            output.close();
            REQUIRE(output.good());
        }
        StartupEngineStub engine;
        Salix::AssetManager assets;
        Salix::ProjectManager selection;
        selection.set_project_to_load(descriptor.string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        ErrorCapture errors;
        OutputCapture064 output;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(errors.str().find("Could not load starting realm") != std::string::npos);
        CHECK(errors.str().find("Could not select starting realm") == std::string::npos);
        CHECK(output.str().find("Starting Realm instantiated.") == std::string::npos);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK(cri064_read_bytes(descriptor) == descriptor_bytes);
        if (malformed) {
            CHECK(cri064_read_bytes(realm_file) == "{");
        } else {
            CHECK_FALSE(std::filesystem::exists(realm_file));
        }
    }

    // QA-006 teaching: Saved nested Realm path is resolved relative to the selected descriptor and live entities retain persisted authored names/IDs.
    TEST_CASE("Game startup instantiates a saved nested realm relative to selected descriptor") {
        IsolatedStartupDirectory directory;
        write_cri064_descriptor(directory);
        const auto descriptor = directory.descriptor();
        const auto realm_file = descriptor.parent_path() / "Assets/Realms/Nested/Level.realm";
        std::filesystem::create_directories(realm_file.parent_path());
        Salix::Realm authored("SavedName", "OldPath.realm");
        REQUIRE(authored.create_entity("PersistedEntity") != nullptr);
        REQUIRE(authored.save_to_file(realm_file.string()));
        const auto before = cri064_read_bytes(realm_file);
        const auto descriptor_before = cri064_read_bytes(descriptor);
        StartupEngineStub engine;
        Salix::AssetManager assets;
        Salix::ProjectManager selection;
        selection.set_project_to_load(descriptor.string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        ErrorCapture errors;
        OutputCapture064 output;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(output.str().find("Starting Realm instantiated.") != std::string::npos);
        CHECK(errors.str().find("Could not load starting realm") == std::string::npos);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(nullptr));
        CHECK_NOTHROW(state->on_exit());
        CHECK(cri064_read_bytes(realm_file) == before);
        CHECK(cri064_read_bytes(descriptor) == descriptor_before);
        // This fixture intentionally has no native plugin. It validates realm
        // instantiation, not script startup or whole-session readiness.
    }
}

namespace {
    class CRI065TextureRenderer final : public MockIRenderer {
    public:
        enum class Failure { None, Standard, Unknown };
        Failure failure = Failure::None;
        int attempts = 0;

        Salix::ITexture* load_texture(const char* path) override {
            ++attempts;
            // First sprite succeeds. The second exercises real load failure
            // after a partial Realm has been initialized.
            if (attempts == 2) {
                if (failure == Failure::Standard) throw std::runtime_error("CRI065 texture failure");
                if (failure == Failure::Unknown) throw 65;
            }
            return MockIRenderer::load_texture(path);
        }
    };

    void write_cri065_sprite_realm(const IsolatedStartupDirectory& directory) {
        write_cri064_descriptor(directory);
        const auto file = directory.descriptor().parent_path() / "Assets/Realms/Nested/Level.realm";
        std::filesystem::create_directories(file.parent_path());
        Salix::Realm authored("Start", "Assets/Realms/Nested/Level.realm");
        auto* first = authored.create_entity("First");
        auto* second = authored.create_entity("Second");
        REQUIRE(first != nullptr);
        REQUIRE(second != nullptr);
        first->add_element<Salix::Sprite2D>()->set_texture_path("Assets/Images/First.png");
        second->add_element<Salix::Sprite2D>()->set_texture_path("Assets/Images/Second.png");
        REQUIRE(authored.save_to_file(file.string()));
    }
}

TEST_SUITE("CRI065") {
    // QA-006 teaching: An exception during startup must release any incomplete session, restore prior root and preserve descriptor/Realm source bytes.
    TEST_CASE("Game startup exceptions leave no committed session and restore prior root") {
        IsolatedStartupDirectory directory;
        write_cri065_sprite_realm(directory);
        const auto descriptor = directory.descriptor();
        const auto file = descriptor.parent_path() / "Assets/Realms/Nested/Level.realm";
        const auto before = cri064_read_bytes(file);
        const auto descriptor_before = cri064_read_bytes(descriptor);
        const auto root_before = Salix::g_project_root_path;
        StartupEngineStub engine;
        CRI065TextureRenderer renderer;
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        Salix::ProjectManager selection;
        selection.set_project_to_load(descriptor.string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.renderer = &renderer;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::string expected;
        SUBCASE("standard exception") {
            renderer.failure = CRI065TextureRenderer::Failure::Standard;
            expected = "EXCEPTION: CRI065 texture failure";
        }
        SUBCASE("nonstandard exception") {
            renderer.failure = CRI065TextureRenderer::Failure::Unknown;
            expected = "UNKNOWN ERROR during on_enter()";
        }
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        ErrorCapture errors;
        OutputCapture064 output;
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(renderer.attempts == 2);
        CHECK(errors.str().find(expected) != std::string::npos);
        CHECK(output.str().find("Starting Realm instantiated.") == std::string::npos);
        CHECK(Salix::g_project_root_path == root_before);
        CHECK_NOTHROW(state->update(0.016f));
        CHECK_NOTHROW(state->render(&renderer));
        CHECK(renderer.draw_sprite_call_count == 0);
        CHECK_NOTHROW(state->on_exit());
        CHECK_NOTHROW(state->on_exit());
        CHECK(Salix::g_project_root_path == root_before);
        CHECK(cri064_read_bytes(file) == before);
        CHECK(cri064_read_bytes(descriptor) == descriptor_before);
    }

    // QA-006 teaching: Global root lease stays active while the Game session runs and is restored on exit, reentry or object destruction.
    TEST_CASE("Game root lease survives rendering and is restored on exit reentry or destruction") {
        IsolatedStartupDirectory directory;
        write_cri065_sprite_realm(directory);
        const auto descriptor = directory.descriptor();
        const auto file = descriptor.parent_path() / "Assets/Realms/Nested/Level.realm";
        const auto before = cri064_read_bytes(file);
        const auto root_before = Salix::g_project_root_path;
        StartupEngineStub engine;
        CRI065TextureRenderer renderer;
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        Salix::ProjectManager selection;
        selection.set_project_to_load(descriptor.string());
        Salix::InitContext context{};
        context.engine = &engine;
        context.asset_manager = &assets;
        context.renderer = &renderer;
        context.project_manager = &selection;
        context.engine_mode = Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state != nullptr);
        CHECK_NOTHROW(state->on_enter(context));
        CHECK(Salix::g_project_root_path == descriptor.parent_path().lexically_normal());
        CHECK(renderer.attempts == 2);
        CHECK_NOTHROW(state->render(&renderer));
        CHECK(renderer.draw_sprite_call_count == 2);

        SUBCASE("explicit exit") {
            CHECK_NOTHROW(state->on_exit());
            CHECK_NOTHROW(state->on_exit());
        }
        SUBCASE("invalid reentry") {
            selection.set_project_to_load("");
            CHECK_NOTHROW(state->on_enter(context));
        }
        SUBCASE("destruction without explicit exit") {
            state.reset();
        }
        CHECK(Salix::g_project_root_path == root_before);
        if (state) {
            CHECK_NOTHROW(state->update(0.016f));
            CHECK_NOTHROW(state->render(&renderer));
        }
        CHECK(renderer.draw_sprite_call_count == 2);
        CHECK(cri064_read_bytes(file) == before);
    }
}

namespace {
    std::string cri077p2b_yaml(const char* name="__CRI077p2b_NoPlugin__") {
        return std::string("format_version: 1\n"
            "project_data:\n"
            "  project_name: ")+name+"\n"
            "  project_path: StaleLocation\n"
            "  realms: [{name: Start, path: Assets/Realms/Nested/Level.realm}]\n"
            "  starting_realm: Start\n"
            "build_settings: {engine_version: '0.1.0', game_dll_name: IgnoredLegacyPolicy.dll}\n"
            "rendering_settings: {version: 1, intent: Planar2D, logical_width: 640, logical_height: 480, pixels_per_unit: 80, presentation: Fit}\n";
    }

    void cri077p2b_write(const std::filesystem::path& file,const std::string& content) {
        std::filesystem::create_directories(file.parent_path());
        std::ofstream out(file,std::ios::binary);
        out<<content;
        out.close();
        REQUIRE(out.good());
    }
}

TEST_SUITE("CRI077p2b") {
    // QA-006 teaching: YAML project rendering metadata is interpreted into typed settings without losing selection or overriding unrelated project state.
    TEST_CASE("Runtime manager consumes YAML metadata and retains typed rendering settings") {
        IsolatedStartupDirectory directory;
        write_cri065_sprite_realm(directory);
        const auto descriptor=directory.descriptor();
        const auto bytes=cri077p2b_yaml();
        cri077p2b_write(descriptor,bytes);
        const auto old_root=Salix::g_project_root_path;
        StartupEngineStub engine;
        CRI065TextureRenderer renderer;
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        Salix::InitContext context{};
        context.engine=&engine;
        context.asset_manager=&assets;
        context.renderer=&renderer;
        context.engine_mode=Salix::EngineMode::Game;
        Salix::ProjectManager manager;
        manager.initialize(context);
        auto* project=manager.load_runtime_project_from_file(descriptor.string());
        REQUIRE(project);
        CHECK(project==manager.get_active_project());
        CHECK(std::filesystem::path(project->get_path()).lexically_normal()==descriptor.parent_path().lexically_normal());
        CHECK(project->get_name()=="__CRI077p2b_NoPlugin__");
        CHECK(project->get_starting_realm()=="Start");
        CHECK(project->get_realm_paths().at("Start")=="Assets/Realms/Nested/Level.realm");
        CHECK(project->get_rendering_settings().intent==Salix::ProjectRenderingIntent::Planar2D);
        CHECK(project->get_rendering_settings().logical_width==640);
        CHECK(project->get_rendering_settings().logical_height==480);
        CHECK(project->get_rendering_settings().pixels_per_unit==80);
        CHECK(project->get_game_dll_name()=="__CRI077p2b_NoPlugin__.dll");
        CHECK(renderer.attempts==0);
        CHECK(Salix::g_project_root_path==old_root);
        CHECK(cri064_read_bytes(descriptor)==bytes);
        auto* realms=project->get_realm_manager();
        REQUIRE(realms);
        cri077p2b_write(descriptor,cri077p2b_yaml("../outside"));
        CHECK(manager.load_runtime_project_from_file(descriptor.string())==nullptr);
        CHECK(manager.get_active_project()==project);
        CHECK(project->get_realm_manager()==realms);
        manager.shutdown();
    }

    // QA-006 teaching: Legacy and Spatial intent subcases dispatch saved runtime sprites through the appropriate renderer contract, not a fabricated empty Realm.
    TEST_CASE("GameState opens YAML Legacy or Spatial descriptor and submits actual saved runtime sprites") {
        IsolatedStartupDirectory directory;
        write_cri065_sprite_realm(directory);
        const auto descriptor=directory.descriptor();
        const auto realm_file=descriptor.parent_path()/"Assets/Realms/Nested/Level.realm";
        auto bytes=cri077p2b_yaml();
        std::string intent;
        SUBCASE("Legacy") { intent="Legacy"; }
        SUBCASE("Spatial") { intent="Spatial"; }
        bytes.replace(bytes.find("Planar2D"),8,intent);
        cri077p2b_write(descriptor,bytes);
        const auto realm_before=cri064_read_bytes(realm_file);
        const auto root_before=Salix::g_project_root_path;
        StartupEngineStub engine;
        CRI065TextureRenderer renderer;
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        Salix::ProjectManager selection;
        selection.set_project_to_load(descriptor.string());
        Salix::InitContext context{};
        context.engine=&engine;
        context.asset_manager=&assets;
        context.renderer=&renderer;
        context.project_manager=&selection;
        context.engine_mode=Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state);
        OutputCapture064 output;
        state->on_enter(context);
        CHECK(output.str().find("Starting Realm instantiated.")!=std::string::npos);
        CHECK(Salix::g_project_root_path==descriptor.parent_path().lexically_normal());
        CHECK(renderer.attempts==2);
        state->update(.016f);
        state->render(&renderer);
        // Explicit nonplanar intent retains the existing renderer path.
        CHECK(renderer.get_pixels_per_unit()==100);
        CHECK(renderer.draw_sprite_call_count==2);
        state->on_exit();
        CHECK(Salix::g_project_root_path==root_before);
        CHECK(selection.get_active_project()==nullptr);
        CHECK(cri064_read_bytes(descriptor)==bytes);
        CHECK(cri064_read_bytes(realm_file)==realm_before);
    }

    // QA-006 teaching: Authored YAML, JSON-shaped authored data and malformed runtime-envelope subcases must fail before native activation and preserve inputs.
    TEST_CASE("GameState rejects authored or malformed Realm before native activation and preserves files") {
        IsolatedStartupDirectory directory;
        const auto descriptor=directory.descriptor();
        const auto realm_file=descriptor.parent_path()/"Assets/Realms/Nested/Level.realm";
        const auto bytes=cri077p2b_yaml();
        cri077p2b_write(descriptor,bytes);
        std::string authored;
        SUBCASE("block YAML") { authored="Entities: [{name: Ghost, id: 11}]\n"; }
        SUBCASE("JSON-shaped authored data") { authored=R"({"Entities":[]})"; }
        SUBCASE("malformed runtime envelope") { authored=R"({"value0":{"name":"Start","path":"Level.realm","entities":{}}})"; }
        cri077p2b_write(realm_file,authored);
        const auto root_before=Salix::g_project_root_path;
        StartupEngineStub engine;
        CRI065TextureRenderer renderer;
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        Salix::ProjectManager selection;
        selection.set_project_to_load(descriptor.string());
        Salix::InitContext context{};
        context.engine=&engine;
        context.asset_manager=&assets;
        context.renderer=&renderer;
        context.project_manager=&selection;
        context.engine_mode=Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state);
        ErrorCapture errors;
        OutputCapture064 output;
        state->on_enter(context);
        CHECK(errors.str().find("Could not load starting realm")!=std::string::npos);
        CHECK(output.str().find("Project: Loading game script DLL")==std::string::npos);
        CHECK(output.str().find("Starting Realm instantiated.")==std::string::npos);
        CHECK(Salix::g_project_root_path==root_before);
        state->update(.016f);
        state->render(&renderer);
        CHECK(renderer.attempts==0);
        CHECK(renderer.draw_sprite_call_count==0);
        state->on_exit();
        CHECK(cri064_read_bytes(descriptor)==bytes);
        CHECK(cri064_read_bytes(realm_file)==authored);
    }
}

namespace {
    struct Cri077c2SDL {
        std::string previous;
        bool had=false;
        bool ready=false;
        Cri077c2SDL() {
            if (const char* v=SDL_getenv("SDL_VIDEODRIVER")) {had=true;previous=v;}
            SDL_Quit();
#ifdef _WIN32
            SDL_setenv("SDL_VIDEODRIVER","windows",1);
#endif
            ready=SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)==0;
        }
        ~Cri077c2SDL() {
            SDL_Quit();
            if (had) SDL_setenv("SDL_VIDEODRIVER",previous.c_str(),1);
#ifdef _WIN32
            else _putenv_s("SDL_VIDEODRIVER","");
#endif
        }
    };

    std::filesystem::path cri077c2_shader_source() {
        namespace fs=std::filesystem;
        auto root=fs::absolute(fs::path(__FILE__)).parent_path();
        while (root.has_parent_path() && root.parent_path()!=root &&
               !fs::exists(root/"Assets/Shaders")) root=root.parent_path();
        REQUIRE(fs::is_directory(root/"Assets/Shaders"));
        return root/"Assets/Shaders";
    }

    void cri077c2_write_project(const IsolatedStartupDirectory& directory,int camera_kind) {
        auto bytes=cri077p2b_yaml();
        bytes.replace(bytes.find("640"),3,"32");
        bytes.replace(bytes.find("480"),3,"64");
        const std::string old_ppu="pixels_per_unit: 80";
        bytes.replace(bytes.find(old_ppu),old_ppu.size(),"pixels_per_unit: 10");
        cri077p2b_write(directory.descriptor(),bytes);
        const auto root=directory.descriptor().parent_path();
        const auto image=root/"Assets/Images/Green.bmp";
        std::filesystem::create_directories(image.parent_path());
        std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
            SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        REQUIRE(surface);
        REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,0,255,0,255))==0);
        REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        const auto file=root/"Assets/Realms/Nested/Level.realm";
        std::filesystem::create_directories(file.parent_path());
        Salix::Realm realm("Start","Assets/Realms/Nested/Level.realm");
        auto* ghost=realm.create_entity("Ghost");
        ghost->get_transform()->set_position(1.6f,3.2f,0);
        ghost->add_element<Salix::Sprite2D>()->set_texture_path("Assets/Images/Green.bmp");
        if (camera_kind) {
            auto* owner=realm.create_entity("MainCamera");
            owner->get_transform()->set_position(1.6f,3.2f,10);
            auto* camera=owner->add_element<Salix::Camera>();
            camera->set_projection_mode(camera_kind==1?Salix::ProjectionMode::Orthographic:Salix::ProjectionMode::Perspective);
            camera->set_orthographic_size(6.4f);
            realm.set_main_camera_entity(owner->get_id());
        }
        REQUIRE(realm.save_to_file(file.string()));
    }

    template<class Pixel>
    void cri077c2_native_game(const IsolatedStartupDirectory& directory,Salix::IRenderer& renderer,Pixel pixel,int camera_kind,bool exported=false) {
        cri077c2_write_project(directory,camera_kind);
        auto file=directory.descriptor().parent_path()/"Assets/Realms/Nested/Level.realm";
        const auto authored=file;
        const std::string authored_bytes="Entities: []";
        if (exported) {
            file=directory.descriptor().parent_path()/"Assets/Realms/Ghost runtime.json";
            std::filesystem::rename(authored,file);
            cri077p2b_write(authored,authored_bytes);
        }
        const auto before=cri064_read_bytes(file);
        const auto descriptor_before=cri064_read_bytes(directory.descriptor());
        const auto root_before=Salix::g_project_root_path;
        StartupEngineStub engine;
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        Salix::ProjectManager selection;
        if (exported) {
            std::string error;
            REQUIRE(selection.select_runtime_export(directory.descriptor().string(),"Ghost runtime.json",error));
            CHECK(error.empty());
        } else selection.set_project_to_load(directory.descriptor().string());
        Salix::InitContext context{};
        context.engine=&engine;
        context.asset_manager=&assets;
        context.renderer=&renderer;
        context.project_manager=&selection;
        context.engine_mode=Salix::EngineMode::Game;
        renderer.set_pixels_per_unit(23);
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state);
        ErrorCapture errors;
        OutputCapture064 output;
        state->on_enter(context);
        if (camera_kind==2) {
            CHECK(errors.str().find("Starting Realm incompatible with Planar2D")!=std::string::npos);
            CHECK(renderer.get_pixels_per_unit()==23);
            CHECK(Salix::g_project_root_path==root_before);
            CHECK(output.str().find("Starting Realm instantiated.")==std::string::npos);
        } else {
            REQUIRE(output.str().find("Planar2D window session acquired.")!=std::string::npos);
            CHECK(renderer.get_pixels_per_unit()==10);
            CHECK(Salix::g_project_root_path==directory.descriptor().parent_path().lexically_normal());
            const auto snapshot=Salix::measure_planar_window(renderer,32,64);
            REQUIRE(snapshot.has_value());
            const auto& fit=snapshot->fit;
            REQUIRE(fit.origin.x>0);
            renderer.begin_frame();
            state->update(.016f);
            MockIRenderer wrong;
            state->render(&wrong);
            CHECK(wrong.planar_sprite_calls==0);
            CHECK(wrong.draw_sprite_call_count==0);
            state->render(&renderer);
            pixel(fit.origin.x+fit.extent.x/2,fit.origin.y+fit.extent.y/2,0,255,0);
            pixel(0,fit.drawable_extent.y/2,0,0,0);
            renderer.end_frame();
            CHECK(errors.str().find("Planar frame rejected or incomplete")!=std::string::npos);
        }
        state->on_exit();
        state->on_exit();
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(Salix::g_project_root_path==root_before);
        CHECK(selection.get_active_project()==nullptr);
        CHECK(cri064_read_bytes(file)==before);
        CHECK(cri064_read_bytes(directory.descriptor())==descriptor_before);
        if (exported) {
            CHECK(cri064_read_bytes(authored)==authored_bytes);
            CHECK(selection.consume_runtime_export_filename().empty());
        }
    }
}
TEST_SUITE("CRI077c2") {
    // QA-006 teaching: Explicit planar rendering requires compatible backend capability; unsupported renderer must fail rather than silently downgrade presentation.
    TEST_CASE("Explicit planar project rejects unsupported renderer instead of falling back to legacy drawing") {
        IsolatedStartupDirectory directory;
        write_cri065_sprite_realm(directory);
        cri077p2b_write(directory.descriptor(),cri077p2b_yaml());
        StartupEngineStub engine;
        engine.running=true;
        CRI065TextureRenderer renderer;
        Salix::AssetManager assets;
        assets.initialize(&renderer);
        Salix::ProjectManager selection;
        selection.set_project_to_load(directory.descriptor().string());
        Salix::InitContext context{};
        context.engine=&engine;context.asset_manager=&assets;
        context.renderer=&renderer;context.project_manager=&selection;
        context.engine_mode=Salix::EngineMode::Game;
        const auto before=Salix::g_project_root_path;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));
        REQUIRE(state);
        ErrorCapture errors;
        state->on_enter(context);
        CHECK(errors.str().find("Could not acquire planar window session")!=std::string::npos);
        CHECK_FALSE(engine.running);
        CHECK(Salix::g_project_root_path==before);
        CHECK(renderer.attempts==0);
        state->update(.016f);
        state->render(&renderer);
        CHECK(renderer.draw_sprite_call_count==0);
        CHECK(renderer.planar_sprite_calls==0);
        CHECK(renderer.get_pixels_per_unit()==100);
        state->on_exit();
    }

    // QA-006 teaching: Native SDL window integration samples saved planar output and restores logical sizing/presentation state; this uses actual SDL initialization.
    TEST_CASE("Game DLL renders saved planar Realm on native SDL window and restores legacy size") {
        IsolatedStartupDirectory directory;
        Cri077c2SDL sdl; REQUIRE(sdl.ready);
        Salix::SDLRenderer renderer;
        Salix::WindowConfig config;config.title="CRI077c2 SDL";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        auto* native=renderer.get_sdl_renderer();
        REQUIRE(native);
        renderer.on_window_resize(64,48);
        int camera_kind=0;
        SUBCASE("default framing") {camera_kind=0;}
        SUBCASE("selected orthographic camera") {camera_kind=1;}
        SUBCASE("selected perspective rejects") {camera_kind=2;}
        cri077c2_native_game(directory,renderer,[&](int x,int y,int r,int g,int b){
            Uint8 rgba[4]{};
            SDL_Rect sample{x,y,1,1};
            REQUIRE(SDL_RenderReadPixels(native,&sample,SDL_PIXELFORMAT_RGBA32,rgba,4)==0);
            CHECK(std::abs(int(rgba[0])-r)<=2);
            CHECK(std::abs(int(rgba[1])-g)<=2);
            CHECK(std::abs(int(rgba[2])-b)<=2);
        },camera_kind);
        int lw=0,lh=0;
        SDL_RenderGetLogicalSize(native,&lw,&lh);
        CHECK(lw==64);CHECK(lh==48);
    }

    // QA-006 teaching: Native OpenGL integration prepares real shader resources and submits saved planar Realm through the Game DLL, unlike the mock renderer cases.
    TEST_CASE("Game DLL renders saved planar Realm on native OpenGL window") {
        const auto shaders=cri077c2_shader_source();
        IsolatedStartupDirectory directory;
        std::filesystem::create_directories(directory.root()/"Assets/Shaders");
        std::filesystem::copy(shaders,directory.root()/"Assets/Shaders",
            std::filesystem::copy_options::recursive);
        Cri077c2SDL sdl; REQUIRE(sdl.ready);
        Salix::OpenGLRenderer renderer;
        Salix::WindowConfig config;config.title="CRI077c2 GL";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        REQUIRE(read);
        int camera_kind=0;
        SUBCASE("default framing") {camera_kind=0;}
        SUBCASE("selected orthographic camera") {camera_kind=1;}
        SUBCASE("selected perspective rejects") {camera_kind=2;}
        cri077c2_native_game(directory,renderer,[&](int x,int y,int r,int g,int b){
            int dw=0,dh=0;
            SDL_GL_GetDrawableSize(renderer.get_sdl_window(),&dw,&dh);
            unsigned char rgba[4]{};
            read(x,dh-1-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
            CHECK(std::abs(int(rgba[0])-r)<=2);
            CHECK(std::abs(int(rgba[1])-g)<=2);
            CHECK(std::abs(int(rgba[2])-b)<=2);
        },camera_kind);
    }
}


TEST_SUITE("CRI077f2_Game") {
    // QA-006 teaching: An explicitly selected runtime export takes precedence without mutating the authored starting Realm or descriptor.
    TEST_CASE("Game DLL runs explicitly selected runtime export with authored starting Realm untouched") {
        IsolatedStartupDirectory directory;
        Cri077c2SDL sdl;REQUIRE(sdl.ready);
        Salix::SDLRenderer renderer;
        Salix::WindowConfig config;config.title="CRI077f2 export SDL";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        auto* native=renderer.get_sdl_renderer();REQUIRE(native);
        renderer.on_window_resize(64,48);
        cri077c2_native_game(directory,renderer,[&](int x,int y,int r,int g,int b){
            Uint8 rgba[4]{};SDL_Rect sample{x,y,1,1};
            REQUIRE(SDL_RenderReadPixels(native,&sample,SDL_PIXELFORMAT_RGBA32,rgba,4)==0);
            CHECK(std::abs(int(rgba[0])-r)<=2);CHECK(std::abs(int(rgba[1])-g)<=2);CHECK(std::abs(int(rgba[2])-b)<=2);
        },1,true);
        int lw=0,lh=0;SDL_RenderGetLogicalSize(native,&lw,&lh);
        CHECK(lw==64);CHECK(lh==48);
    }

    // QA-006 teaching: If explicit export is removed before entry, fail closed with no implicit fallback or persistent override retained.
    TEST_CASE("Selected export removed before Game entry is rejected without fallback or persistent override") {
        IsolatedStartupDirectory directory;
        cri077c2_write_project(directory,1);
        const auto root=directory.descriptor().parent_path();
        const auto ordinary=root/"Assets/Realms/Nested/Level.realm";
        const auto exported=root/"Assets/Realms/Ghost.json";
        std::filesystem::copy_file(ordinary,exported);
        const auto before=cri064_read_bytes(ordinary);
        const auto descriptor_before=cri064_read_bytes(directory.descriptor());
        const auto global=Salix::g_project_root_path;
        Salix::ProjectManager selection;std::string error;
        REQUIRE(selection.select_runtime_export(directory.descriptor().string(),"Ghost.json",error));
        REQUIRE(std::filesystem::remove(exported));
        StartupEngineStub engine;
        CRI065TextureRenderer renderer;Salix::AssetManager assets;assets.initialize(&renderer);
        Salix::InitContext context{};context.engine=&engine;context.asset_manager=&assets;
        context.project_manager=&selection;context.renderer=&renderer;context.engine_mode=Salix::EngineMode::Game;
        std::unique_ptr<Salix::IAppState> state(create_game_state(Salix::AppStateType::Game));REQUIRE(state);
        ErrorCapture errors;OutputCapture064 output;
        state->on_enter(context);
        CHECK(errors.str().find("Could not load project from file")!=std::string::npos);
        CHECK(output.str().find("Starting Realm instantiated.")==std::string::npos);
        CHECK(renderer.attempts==0);CHECK(Salix::g_project_root_path==global);
        CHECK(selection.consume_runtime_export_filename().empty());
        CHECK(cri064_read_bytes(ordinary)==before);
        CHECK(cri064_read_bytes(directory.descriptor())==descriptor_before);
        state->on_exit();
    }
}


namespace {
    template<class Pixel>
    void cri077f3_published_game(const IsolatedStartupDirectory& directory,
        Salix::IRenderer& renderer, Pixel pixel) {
        namespace fs=std::filesystem;
        using namespace Salix;
        const auto descriptor=directory.descriptor();
        const auto root=descriptor.parent_path();
        const auto authored=root/"Assets/Realms/Nested/Level.realm";
        const auto artifact=root/"Assets/Realms/Ghost runtime.json";
        const auto image=root/"Assets/Images/Green.bmp";
        auto bytes=cri077p2b_yaml();
        bytes.replace(bytes.find("640"),3,"32");
        bytes.replace(bytes.find("480"),3,"64");
        const std::string old_ppu="pixels_per_unit: 80";
        bytes.replace(bytes.find(old_ppu),old_ppu.size(),"pixels_per_unit: 10");
        cri077p2b_write(descriptor,bytes);
        // A child before its parent in authored traversal; the child is
        // centered only if the serialized hierarchy survives Game load.
        // A higher-layer hidden black sprite would obscure the green sample
        // if its authored entity visibility were lost.
        const std::string source=R"yaml(Settings: {name: Ghost Integration}
Entities:
  - {id: 12, name: Ghost, parent: 11, elements: {Transform: {id: 24, scale: {x: -1, y: 1, z: 1}}, BoxCollider: {id: 25}, Sprite2D: {id: 26, texture_path: Assets/Images/Green.bmp, width: 8, height: 8}}}
  - {id: 11, name: Anchor, elements: {Transform: {id: 21, position: {x: 1.6, y: 3.2, z: 0}}, BoxCollider: {id: 22}}}
  - {id: 13, name: Camera, elements: {Transform: {id: 31, position: {x: 1.6, y: 3.2, z: 10}}, BoxCollider: {id: 32}, Camera: {id: 33, active: true, projection_mode: Orthographic, orthographic_size: 6.4}}}
  - {id: 14, name: Hidden, visible: false, parent: 11, elements: {Transform: {id: 41}, BoxCollider: {id: 42}, Sprite2D: {id: 43, texture_path: Assets/Images/Green.bmp, color: {r: 0, g: 0, b: 0, a: 1}, sorting_layer: 10}}}
)yaml";
        cri077p2b_write(authored,source);
        fs::create_directories(image.parent_path());
        {
            std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface(
                SDL_CreateRGBSurfaceWithFormat(0,8,8,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
            REQUIRE(surface);
            REQUIRE(SDL_FillRect(surface.get(),nullptr,SDL_MapRGBA(surface->format,0,255,0,255))==0);
            REQUIRE(SDL_SaveBMP(surface.get(),image.string().c_str())==0);
        }
        const auto image_bytes=cri064_read_bytes(image);
        const auto original_root=g_project_root_path;
        const auto cwd=fs::current_path();
        ProjectConfig config;
        fs::path selected_source;
        std::string error;
        REQUIRE(read_editor_project_selection(descriptor,config,selected_source,error));
        REQUIRE(selected_source.lexically_normal()==authored.lexically_normal());
        renderer.set_pixels_per_unit(23);
        // Call the exported Editor DLL publication operation used by f1,
        // not Realm::save_to_file or a runtime-generated substitute.
        const auto published=publish_planar_realm_for_conversion(
            selected_source.string(),root.string(),config.rendering_settings,
            renderer,artifact.string());
        INFO(published.error);
        REQUIRE(published.published);
        CHECK(published.error.empty());CHECK(published.cleanup_warning.empty());
        REQUIRE(fs::is_regular_file(artifact));
        CHECK(fs::file_size(artifact)==published.bytes_written);
        const auto published_bytes=cri064_read_bytes(artifact);
        CHECK(g_project_root_path==original_root);CHECK(fs::current_path()==cwd);
        CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(cri064_read_bytes(authored)==source);
        CHECK(cri064_read_bytes(descriptor)==bytes);
        CHECK(cri064_read_bytes(image)==image_bytes);

        StartupEngineStub engine;engine.running=true;
        AssetManager assets;assets.initialize(&renderer);
        ProjectManager selection;
        REQUIRE(selection.select_runtime_export(descriptor.string(),"Ghost runtime.json",error));
        CHECK(error.empty());
        CHECK(selection.get_active_project()==nullptr);
        InitContext context{};
        context.engine=&engine;context.asset_manager=&assets;context.renderer=&renderer;
        context.project_manager=&selection;context.engine_mode=EngineMode::Game;
        std::unique_ptr<IAppState> state(create_game_state(AppStateType::Game));
        REQUIRE(state);
        ErrorCapture errors;
        OutputCapture064 output;
        state->on_enter(context);
        INFO(errors.str());INFO(output.str());
        REQUIRE(output.str().find("Starting Realm instantiated.")!=std::string::npos);
        REQUIRE(output.str().find("Planar2D window session acquired.")!=std::string::npos);
        CHECK(engine.running);CHECK(renderer.get_pixels_per_unit()==10);
        CHECK(g_project_root_path==root.lexically_normal());
        const auto measured=measure_planar_window(renderer,32,64);
        REQUIRE(measured);
        const auto& fit=measured->fit;
        REQUIRE(fit.origin.x>0);
        renderer.begin_frame();
        state->update(.016f);
        state->render(&renderer);
        pixel(fit.origin.x+fit.extent.x/2,fit.origin.y+fit.extent.y/2,0,255,0);
        pixel(0,fit.drawable_extent.y/2,0,0,0);
        renderer.end_frame();
        CHECK(errors.str().find("Planar frame rejected or incomplete")==std::string::npos);
        state->on_exit();state->on_exit();
        CHECK(engine.running);CHECK(renderer.get_pixels_per_unit()==23);
        CHECK(g_project_root_path==original_root);CHECK(fs::current_path()==cwd);
        CHECK(selection.get_active_project()==nullptr);
        CHECK(selection.consume_runtime_export_filename().empty());
        CHECK(cri064_read_bytes(artifact)==published_bytes);
        CHECK(cri064_read_bytes(authored)==source);
        CHECK(cri064_read_bytes(descriptor)==bytes);
        CHECK(cri064_read_bytes(image)==image_bytes);
        ProjectConfig reopened;
        fs::path reopened_source;
        REQUIRE(read_editor_project_selection(descriptor,reopened,reopened_source,error));
        CHECK(reopened_source.lexically_normal()==authored.lexically_normal());
        CHECK(reopened.project_data.starting_realm=="Start");
    }
}

TEST_SUITE("CRI077f3") {
    // QA-006 teaching: Editor-published authored hierarchy must be converted to runtime data and display correctly through the Game DLL on an SDL backend.
    TEST_CASE("Editor published authored hierarchy renders through Game DLL on native SDL") {
        IsolatedStartupDirectory directory;
        Cri077c2SDL sdl;REQUIRE(sdl.ready);
        Salix::SDLRenderer renderer;
        Salix::WindowConfig config;config.title="CRI077f3 Editor to Game SDL";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        auto* native=renderer.get_sdl_renderer();REQUIRE(native);
        renderer.on_window_resize(64,48);
        cri077f3_published_game(directory,renderer,[&](int x,int y,int r,int g,int b){
            Uint8 rgba[4]{};SDL_Rect sample{x,y,1,1};
            REQUIRE(SDL_RenderReadPixels(native,&sample,SDL_PIXELFORMAT_RGBA32,rgba,4)==0);
            CHECK(std::abs(int(rgba[0])-r)<=2);
            CHECK(std::abs(int(rgba[1])-g)<=2);
            CHECK(std::abs(int(rgba[2])-b)<=2);
        });
        int lw=0,lh=0;SDL_RenderGetLogicalSize(native,&lw,&lh);
        CHECK(lw==64);CHECK(lh==48);
    }
    // QA-006 teaching: The same Editor-to-Game published hierarchy must reach actual OpenGL presentation with the isolated shader setup.
    TEST_CASE("Editor published authored hierarchy renders through Game DLL on native OpenGL") {
        const auto shaders=cri077c2_shader_source();
        IsolatedStartupDirectory directory;
        std::filesystem::create_directories(directory.root()/"Assets/Shaders");
        std::filesystem::copy(shaders,directory.root()/"Assets/Shaders",
            std::filesystem::copy_options::recursive);
        Cri077c2SDL sdl;REQUIRE(sdl.ready);
        Salix::OpenGLRenderer renderer;
        Salix::WindowConfig config;config.title="CRI077f3 Editor to Game GL";config.width=128;config.height=96;
        REQUIRE(renderer.initialize(config));
        const auto read=reinterpret_cast<PFNGLREADPIXELSPROC>(SDL_GL_GetProcAddress("glReadPixels"));
        REQUIRE(read);
        cri077f3_published_game(directory,renderer,[&](int x,int y,int r,int g,int b){
            int dw=0,dh=0;SDL_GL_GetDrawableSize(renderer.get_sdl_window(),&dw,&dh);
            unsigned char rgba[4]{};
            read(x,dh-1-y,1,1,GL_RGBA,GL_UNSIGNED_BYTE,rgba);
            CHECK(std::abs(int(rgba[0])-r)<=2);
            CHECK(std::abs(int(rgba[1])-g)<=2);
            CHECK(std::abs(int(rgba[2])-b)<=2);
        });
    }
}
