// Salix/states/LaunchState.h
#pragma once
#include <Salix/core/InitContext.h>
#include <Salix/states/IAppState.h>
#include <string>

namespace Salix {

    struct InitContext;
    class IInputManager;
    class SALIX_API LaunchState : public IAppState{
        public:
            LaunchState();
            explicit LaunchState(const std::string& initial_editor_project);
            const std::string& initial_editor_project() const;
            virtual ~LaunchState();

            // Implement IAppState interface
            void on_enter(const InitContext& new_context) override;
            void on_exit() override;
            void update(float delta_time) override;
            void render(class IRenderer* renderer) override;
        
        #ifdef SALIX_TESTS_ENABLED
            void set_runtime_export_filename_for_testing(const std::string& filename);
            void set_launch_target_for_testing(const std::string& path);
        #endif
        private:
        // Non-owning pointers to the systems we need to talk to.
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
        
        
    };
} // namespace Salix