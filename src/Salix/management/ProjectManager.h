// ProjectManager.h
#pragma once

#include <Salix/core/Core.h>
#include <Salix/management/FileManager.h>
#include <string>
#include <memory>

namespace Salix {

    // Forward declarations
    class Project;
    class IRenderer;
    class AssetManager;
    struct InitContext;
    struct UserStoragePaths;
    struct ProjectRenderingSettings;
    class ProjectConfig;

    // Added SALIX_API to the class declaration.
    class SALIX_API ProjectManager {
        public:
            ProjectManager();
            explicit ProjectManager(const UserStoragePaths& storage_paths);
            // Navigation/storage policy only; independent of the active project.
            const UserStoragePaths& user_storage_paths() const;
            ~ProjectManager();
            
            void initialize(const InitContext& new_context);  // needed for AssetManager
            void shutdown();
            void update(float delta_time);
            void render(IRenderer* renderer);
            // Creates the physical directory structure for a new project on disk.
            // Returns true on success.
            bool create_new_project(const std::string& project_path, const std::string& project_name);

            // --- DEVELOPMENT-ONLY METHODS ---
            // Create a new project on the filesystem at a static location inside our 'src/Sandbox/' directory.
            bool create_new_internal_project(const std::string& project_name);

            /* Create a new project on the filesystem in a dynamic location (will be used as a'sandbox'for testing.
                Linking systems together OUTSIDE of our development ecosystem. 'External end-user-developer experience'). */
            bool create_new_external_project(const std::string& project_path, const std::string& project_name);
            bool create_new_external_project(const std::string& project_path, const std::string& project_name,
                const ProjectRenderingSettings& settings);
            #ifdef SALIX_TESTS_ENABLED
            static void set_force_serialization_failure_for_testing(bool enabled);
            #endif
            // --- END OF DEVELOPMENT-ONLY METHODS. ---

            // Loads a project from a given path. This will become the primary
            // way for the engine to open a game.
            bool load_project(const std::string& project_path);
            Project* load_project_from_file(const std::string& project_path);
            // Normal GameState startup: shared validated descriptor and
            // existing runtime Realm format. Returns a Project with shells,
            // not a ready runtime session.
            Project* load_runtime_project_from_file(const std::string& project_path);
            // Explicit, transient runtime export selection. No project activation
            // or descriptor write during selection. Filename only in Assets/Realms.
            bool select_runtime_export(const std::string& absolute_descriptor,
                const std::string& filename, std::string& error);
            // Preflight ordinary descriptor-start launch without activating a Project.
            bool select_runtime_project(const std::string& absolute_descriptor, std::string& error);
            // Select an explicit descriptor or a runtime Realm in Assets/Realms.
            // Direct Realm selection requires exactly one .salixproj in the
            // owning project root. No activation or writes on selection.
            bool select_runtime_target(const std::string& absolute_target,
                const std::string& export_filename, std::string& error);
            std::string consume_runtime_export_filename();
            // One-shot authored selection, independent of runtime export.
            bool select_editor_realm_target(const std::string& absolute_target,std::string& error);
            std::string consume_editor_realm_target();
            Project* load_runtime_project_from_file(const std::string& project_path,
                const std::string& export_filename);
            Project* get_active_project();
            void set_active_project(const std::string& project_name);
            const std::string get_project_to_load() const;
            void set_project_to_load(const std::string full_project_file_path);
            const std::string get_loaded_project_directory() const;
            void set_loaded_project_directory(const std::string loaded_project_directory); // Pass in just the directory path, not the filename.
            // Navigation hint, not active project identity. Explicit host paths
            // enable best-effort persistence; default construction is memory-only.
            void remember_editor_project_directory(const std::string& directory);
            std::string editor_project_browse_directory() const;
            // Explicit browser action: lazily ensure the host's default Projects
            // directory, or return ".". Does not create a project or preferences.
            std::string prepare_default_project_browse_directory() const;
            bool project_navigation_persistence_enabled() const;
            bool project_navigation_persistence_available() const;
            std::string project_navigation_diagnostic() const;
            bool set_project_navigation_persistence(bool enabled);
            // Personal automatic workspace save/restore policy, independent of
            // navigation and explicit Save Workspace.
            bool workspace_persistence_enabled() const;
            bool workspace_persistence_available() const;
            std::string workspace_persistence_diagnostic() const;
            bool set_workspace_persistence(bool enabled);
            // Explicit user actions; no preferences file created by folder opening.
            bool prepare_preferences_folder(std::string& error) const;
            bool open_preferences_folder(std::string& error) const;
            

        private:
            Project* activate_loaded_config(const ProjectConfig& config);
        bool create_new_external_project_impl(const std::string& project_path,const std::string& project_name,
                const ProjectRenderingSettings* settings);
            struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
        
    };
} // namespace Salix