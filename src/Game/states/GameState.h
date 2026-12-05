// =================================================================================
// Filename:    Game/states/GameState.h
// =================================================================================
#pragma once

#include <Salix/core/InitContext.h>
#include <Salix/states/IAppState.h>  
#include <Salix/core/EngineInterface.h>
#include <memory>

namespace Salix {

    // Forward declarations for the pointers we will hold
    class ProjectManager;
    class AssetManager;
    class PlanarWindowSession;

    class GameState : public IAppState{
        public:
            GameState();
            virtual ~GameState();

            void on_enter(const InitContext& new_context) override;
            void on_exit() override;
            void update(float delta_time) override;
            void render(IRenderer* renderer) override;
        
        private:
            // Declared first so the global root outlives the runtime project.
            struct ProjectRootLease;
            std::unique_ptr<ProjectRootLease> project_root;
            // Renderer policy outlives the runtime project.
            std::unique_ptr<PlanarWindowSession> planar_session;
            std::unique_ptr<ProjectManager> project_manager;
            bool reported_planar_failure=false;
            void release_session();
            InitContext context{};
            // It holds non-owning pointers to the engine systems it needs.
            AssetManager* asset_manager;
            IRenderer* renderer;
            EngineInterface* engine = nullptr;
    };
} // namespace Salix