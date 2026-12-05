// Salix/states/GameState.cpp

#include <Game/states/GameState.h>

// Include all the headers for the systems and components we need to interact with
#include <Salix/core/Core.h>
#include <Salix/core/EngineInterface.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineMode.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/Project.h>
#include <Salix/management/RealmManager.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Realm.h>
#include <Salix/input/IInputManager.h>
#include <iostream>
#include <filesystem>

namespace Salix {

    // Compatibility lease for the existing single-session global asset root.
    // Acquire only after selection validation; restore after runtime destruction.
    struct GameState::ProjectRootLease {
        explicit ProjectRootLease(std::filesystem::path root) {
            g_project_root_path.swap(root);
            previous.swap(root);
        }
        ~ProjectRootLease() { g_project_root_path.swap(previous); }
        ProjectRootLease(const ProjectRootLease&) = delete;
        ProjectRootLease& operator=(const ProjectRootLease&) = delete;
        std::filesystem::path previous;
    };

    GameState::GameState() :
    asset_manager(nullptr),
    renderer(nullptr) {}

    GameState::~GameState() = default;

    /* --- NON TEST CODE ---

    void GameState::on_enter(Engine* owner_engine) {
        std::cout << "Entering GameState..." << std::endl;
        engine = owner_engine;
        
        // We need to get the asset manager and renderer from the engine.
        // This is a bit of a temporary hack. A better system would pass
        // a "context" object with all the systems. But for now, this works.
        // We will add getters to the Engine class for this.
        asset_manager = engine->get_asset_manager();
        renderer = engine->get_renderer();

        // The GameState now creates and intializes the project manager.
        project_manager = std::make_unique<ProjectManager>();
        project_manager->initialize(asset_manager);
        // --- End of Previous Implementation ---
    }
        --- END NON-TEST CODE ---
    */

    void GameState::on_enter(const InitContext& new_context) {
        std::cout << "Entering GameState..." << std::endl;

        try {
            // A new enter replaces the old session, even if the new request fails.
            release_session();
            context = new_context;

            // --- VALIDATE CONTEXT FIRST ---
            if (!context.engine) { std::cerr << "[GameState] FATAL: Engine is null in InitContext\n"; return; }
            if (!context.asset_manager) { std::cerr << "[GameState] FATAL: AssetManager is null in InitContext\n"; return; }

            asset_manager = context.asset_manager;
            renderer      = context.renderer;
            engine        = context.engine;

            std::cout << "[GameState] Context pointers set. EngineMode = "
                    << static_cast<int>(context.engine_mode) << std::endl;

            // The Engine-owned manager carries the launch selection; this
            // GameState still owns a separate runtime ProjectManager.
            if (!context.project_manager) {
                std::cerr << "[GameState] FATAL: No project selection manager.\n";
                return;
            }
            const std::filesystem::path selected(context.project_manager->get_project_to_load());
            if (selected.empty() || !selected.is_absolute() || !selected.has_filename()) {
                std::cerr << "[GameState] FATAL: An absolute project descriptor path is required.\n";
                return;
            }
            const auto project_file_path = selected.lexically_normal();
            auto pending_root = std::make_unique<ProjectRootLease>(project_file_path.parent_path());
            std::cout << "DEBUG: Project root path set to: " << g_project_root_path << std::endl;
            // --- Allocate and initialize the ProjectManager ---
            std::cout << "[GameState] Creating ProjectManager..." << std::endl;
            auto pending_manager = std::make_unique<ProjectManager>();
            pending_manager->initialize(context);
            std::cout << "ProjectManager Initialized." << std::endl;

            std::cout << "[GameState] Loading project from " << project_file_path << std::endl;

            Project* current_project = pending_manager->load_runtime_project_from_file(project_file_path.string());

            if (!current_project) {
                std::cerr << "[GameState] FATAL: Could not load project from file.\n";
                pending_manager->shutdown();
                return;
            }

            RealmManager* realm_manager = current_project->get_realm_manager();
            if (!realm_manager || !realm_manager->set_active_realm(current_project->get_starting_realm())) {
                std::cerr << "[GameState] FATAL: Could not select starting realm.\n";
                pending_manager->shutdown();
                return;
            }

            std::cout << "[GameState] Loading active realm..." << std::endl;
            if (!realm_manager->instantiate_active_realm(project_file_path.parent_path().string())) {
                // Startup must never replace or save authored content as recovery.
                std::cerr << "[GameState] FATAL: Could not load starting realm.\n";
                pending_manager->shutdown();
                return;
            }

            std::cout << "[GameState] Starting Realm instantiated." << std::endl;
            // Commit only after Realm instantiation succeeds. Unwinding before
            // this point destroys the pending project before restoring the root.
            project_root = std::move(pending_root);
            project_manager = std::move(pending_manager);

        } catch (const std::exception& ex) {
            std::cerr << "[GameState] EXCEPTION: " << ex.what() << std::endl;
        } catch (...) {
            std::cerr << "[GameState] UNKNOWN ERROR during on_enter()\n";
        }
    }


    void GameState::on_exit() {
        std::cout << "Exiting GameState..." << std::endl;
        release_session();
    }

    void GameState::release_session() {
        // Locals are destroyed in reverse order, including on a shutdown exception.
        auto root = std::move(project_root);
        auto manager = std::move(project_manager);
        if (manager) {
            manager->shutdown();
        }
    }

    void GameState::update(float delta_time) {
        if (project_manager) {
            project_manager->update(delta_time);
        }
    }

    void GameState::render(IRenderer* renderer_param) {
        if (project_manager) {
            project_manager->render(renderer_param);
        }

    }
} // namespace Salix