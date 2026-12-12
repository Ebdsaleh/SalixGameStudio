// Salix/states/LaunchState.cpp
#include <Salix/states/LaunchState.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineMode.h>
#include <Salix/input/IInputManager.h>
#include <Salix/gui/IGui.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <Salix/gui/StoragePreferencesWindow.h>
#include <Salix/management/ProjectDescriptor.h>
#include <Salix/management/RealmFormat.h>
#include <filesystem>
#include <array>
#include <algorithm>
#include <Salix/window/IWindow.h>
#include <Salix/gui/ITheme.h>
#include <Salix/gui/IThemeManager.h>
#include <Salix/gui/IFont.h>
#include <Salix/gui/IFontManager.h>
#include <Salix/gui/imgui/ImGuiTheme.h>
#include <Salix/gui/DialogBox.h>
#include <ImGuiFileDialog.h>
#include <memory>
#include <utility>
#include <iostream>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


namespace Salix {

    struct LaunchState::Pimpl {
        InitContext context;
        bool should_switch_to_options = false;
        bool should_switch_to_editor = false;
        bool should_switch_to_game = false;
        bool should_quit_engine = false;
        bool should_close_dialog = false;
        bool is_first_frame = true;
        std::array<char,4096> launch_target{};
        std::array<char,256> runtime_export_filename{};
        std::string runtime_export_error;
        std::string initial_editor_project;
        bool show_preferences=false;
        std::string preferences_status;
        // Dialog registry outlives states. Each entry has its own lifetime.
        std::shared_ptr<int> callback_lifetime;


        // dialog box references
        std::string new_project_key = "ChooseNewProjectLocation";
        std::string new_project_title = "Create New Project";

        std::string open_project_key = "ChooseExistingProject";
        std::string open_project_title = "Open An Existing Project";

        std::string run_project_key = "ChooseExistingProjectToRun";
        std::string run_project_title ="Run An Existing Project";
        
        
        void setup_ui();
        void reset_transition_flags();
        void present_launcher();
        void handle_transitions();
        void create_dialog_boxes();
        void select_open_project(const std::string& path);
        void select_run_target(const std::string& path);
        
     };
    LaunchState::LaunchState() : pimpl(std::make_unique<Pimpl>()) {}
    LaunchState::LaunchState(const std::string& initial_editor_project) : LaunchState() {
        pimpl->initial_editor_project=initial_editor_project;
    }
    const std::string& LaunchState::initial_editor_project() const {
        return pimpl->initial_editor_project;
    }
    LaunchState::~LaunchState() { pimpl->callback_lifetime.reset(); }

    void LaunchState::on_enter(const InitContext& new_context) {
        std::cout << "Entering LaunchState..." << std::endl;
        pimpl->callback_lifetime=std::make_shared<int>(0);
        pimpl->is_first_frame=true;
        pimpl->context = new_context;
        pimpl->launch_target.fill('\0');
        pimpl->runtime_export_filename.fill('\0');
        pimpl->runtime_export_error.clear();
        pimpl->show_preferences=false;
        pimpl->preferences_status.clear();
        pimpl->context.engine->set_mode(EngineMode::Launch);
        // Reset flags on entry to ensure a clean state
        pimpl->reset_transition_flags();
        if (!pimpl->context.gui) {
            std::cerr << "LaunchState Error: GUI system is null in InitContext!" << std::endl;
        } else {
            std::cout << "LaunchState: ✅ GUI system received." << std::endl;
            
        }   
        
    }



    void LaunchState::on_exit() {
        pimpl->callback_lifetime.reset();
        std::cout << "Exiting LaunchState..." << std::endl;
        if (pimpl->context.renderer) {
            
        }

        
    }

    void LaunchState::update(float /*delta_time*/) {
        if (pimpl->is_first_frame) {
            // LaunchState is also used by valid GUI-less engine configurations.
            // Do not build dialog UI unless a GUI system was actually initialized.
            if (pimpl->context.gui) {
                pimpl->setup_ui();
            }
            pimpl->is_first_frame = false;
        }

        pimpl->reset_transition_flags();

        // One-shot continuation of an authorized Editor project switch.
        // The ordinary Launcher selection performs the final preflight.
        if (!pimpl->initial_editor_project.empty()) {
            auto selected=std::move(pimpl->initial_editor_project);
            pimpl->initial_editor_project.clear();
            pimpl->select_open_project(selected);
            if (pimpl->should_switch_to_editor) {
                pimpl->handle_transitions();
                return;
            }
            // Rejected after old session closed: leave Launcher interactive.
        }

        if (pimpl->context.gui) {
            
            pimpl->present_launcher();

            pimpl->context.gui->display_dialogs();
            
        } 
        pimpl->handle_transitions();
    }
    
    

    void LaunchState::render(IRenderer*  renderer) {


        // This state's visual content is primarily handled by the GUI system (ImGui).
        // The renderer's begin_frame() and end_frame() are called by the Engine's main render loop.
        // So, this method can be empty if the state itself doesn't draw any game world elements.
        if (renderer) {
            OpenGLRenderer* opengl_renderer = dynamic_cast<OpenGLRenderer*>(renderer);
            if (opengl_renderer) {
                glm::mat4 dummy_model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -100.0f));
                opengl_renderer->draw_cube(dummy_model, {0, 0, 0, 0}); // Invisible color
            }

            // NEW: Call the GUI system's render method here
            if (pimpl->context.gui) {
                pimpl->context.gui->render();
                // Also call update_and_render_platform_windows if you enable ImGui viewports/docking
                pimpl->context.gui->update_and_render_platform_windows();
            }
        }
    }

    void LaunchState::Pimpl::reset_transition_flags() {
        should_switch_to_options = false;
        should_switch_to_editor = false;
        should_switch_to_game = false;
        should_quit_engine = false;
    }

    

    void LaunchState::Pimpl::present_launcher() {
        // --- REMOVED: All code that created the "LauncherHostWindow" and the "LauncherDockspace" ---

        // --- NEW: Center the launcher window on the screen ---
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        // Define a fixed size for your launcher window
        ImVec2 window_size((std::min)(620.0f,viewport->WorkSize.x),
            (std::min)(460.0f,viewport->WorkSize.y)); 
        // Calculate the position to center it
        ImVec2 window_pos = viewport->GetCenter();
        window_pos.x -= window_size.x * 0.5f;
        window_pos.y -= window_size.y * 0.5f;
        ImGui::SetNextWindowPos(window_pos);
        ImGui::SetNextWindowSize(window_size);

        // Create a simple, non-dockable window with resizing and collapsing disabled
        ImGui::Begin("Welcome to Salix Game Studio!", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

        // --- Your existing button logic remains the same ---
        if (ImGui::Button("New Project", ImVec2(-1, 0))) { // -1 width makes button span the window
            if (context.project_manager) {
                if (auto* dialog=context.gui->get_dialog(new_project_key))
                    dialog->set_default_path(context.project_manager->prepare_default_project_browse_directory());
            }
            context.gui->show_dialog_by_key(new_project_key);
        }
        if(ImGui::IsItemHovered())
            ImGui::SetTooltip("Create or choose a dedicated empty project folder, then an unused .salixproj filename. Creates a Planar2D starter.");
        ImGui::TextUnformatted("Project or Realm (full path)");
        ImGui::SetNextItemWidth(-1);
        const bool enter_target=ImGui::InputText("##LaunchTargetPath",launch_target.data(),
            launch_target.size(),ImGuiInputTextFlags_EnterReturnsTrue);
        if (ImGui::Button("Browse to Run...", ImVec2(-1, 0)))
            context.gui->show_dialog_by_key(run_project_key);
        ImGui::TextUnformatted("Optional: export filename when selecting a descriptor");
        ImGui::SetNextItemWidth(-1);
        const bool enter_export=ImGui::InputText("##RuntimeExportFilename",runtime_export_filename.data(),
            runtime_export_filename.size(),ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::TextWrapped("Enter runs a typed path. Open Project opens an authored descriptor or Realm.");
        if (ImGui::Button("Open Project", ImVec2(-1, 0))) {
            if (launch_target[0]) select_open_project(launch_target.data());
            else {
                // Recheck at display time: the last folder may no longer
                // exist, and the GUI registry may have reused a dialog.
                if (auto* dialog=context.gui->get_dialog(open_project_key)) {
                    auto directory=context.project_manager
                        ?context.project_manager->editor_project_browse_directory():".";
                    if (directory=="." && context.project_manager)
                        directory=context.project_manager->prepare_default_project_browse_directory();
                    dialog->set_default_path(directory);
                }
                context.gui->show_dialog_by_key(open_project_key);
            }
        }
        const bool clicked=ImGui::Button("Run Project", ImVec2(-1, 0));
        if (enter_target || enter_export || clicked) {
            if (launch_target[0]) select_run_target(launch_target.data());
            else context.gui->show_dialog_by_key(run_project_key);
        }
        if (ImGui::Button("Preferences", ImVec2(-1, 0))) {
            show_preferences=true;
        }
        if (ImGui::Button("Options", ImVec2(-1, 0))) {
            should_switch_to_options = true;
        }
        if (ImGui::Button("Quit", ImVec2(-1, 0))) {
            should_quit_engine = true;
        }
        if (!runtime_export_error.empty()) ImGui::TextWrapped("%s",runtime_export_error.c_str());

        ImGui::End();
        draw_storage_preferences_window(context.project_manager,show_preferences,preferences_status);
    }
    

    void LaunchState::Pimpl::handle_transitions() {
        if (should_switch_to_options) {
            context.engine->switch_state(AppStateType::Options);
            return; // Return after switching state
        }

        if (should_switch_to_editor) {
            context.engine->switch_state(AppStateType::Editor);
            return;
        }

        if (should_switch_to_game) {
            context.engine->switch_state(AppStateType::Game);
            return;
        }

        if (should_quit_engine) {
            context.engine->is_running(false);
            return; // Return after requesting quit
        }
    }

    void LaunchState::Pimpl::select_open_project(const std::string& path) {
        runtime_export_error.clear();
        if (!context.project_manager) {
            runtime_export_error="Open Project requires a project manager.";
        } else if (!std::filesystem::path(path).is_absolute()) {
            runtime_export_error="Open Project requires an absolute project descriptor path.";
        } else {
            ProjectConfig config;
            std::filesystem::path authored_realm;
            if (read_editor_project_selection(path,config,authored_realm,runtime_export_error)) {
                const auto& data=config.project_data;
                const auto selected=std::filesystem::path(data.project_path)/data.project_file_name;
                context.project_manager->set_project_to_load(selected.string());
                context.project_manager->set_loaded_project_directory(data.project_path);
                context.project_manager->remember_editor_project_directory(data.project_path);
                g_project_root_path=std::filesystem::path(data.project_path);
                should_switch_to_editor=true;
                std::cout<<"Action: Open Project selected."<<std::endl;
                return;
            }
            if (realm_file_kind(path)!=RealmFileKind::Unknown &&
                context.project_manager->select_editor_realm_target(path,runtime_export_error)) {
                const auto directory=context.project_manager->get_loaded_project_directory();
                context.project_manager->remember_editor_project_directory(directory);
                g_project_root_path=std::filesystem::path(directory);
                should_switch_to_editor=true;
                std::cout<<"Action: Open authored Realm selected."<<std::endl;
                return;
            }
            runtime_export_error="Open Project rejected: "+runtime_export_error+
                " Use an authored project descriptor or Realm; exported Realms are for Run Project.";
        }
        std::cerr<<"[LaunchState] "<<runtime_export_error<<'\n';
    }

    void LaunchState::Pimpl::select_run_target(const std::string& path) {
        runtime_export_error.clear();
        if (!context.project_manager) {
            runtime_export_error="Run Project requires a project manager.";
        } else if (context.project_manager->select_runtime_target(
                path,runtime_export_filename.data(),runtime_export_error)) {
            launch_target.fill('\0');
            runtime_export_filename.fill('\0');
            should_switch_to_game=true;
            std::cout<<"Action: Run Project selected."<<std::endl;
            return;
        }
        runtime_export_error="Run Project rejected: "+runtime_export_error;
        std::cerr<<"[LaunchState] "<<runtime_export_error<<'\n';
    }

    void LaunchState::Pimpl::create_dialog_boxes() {
        const std::weak_ptr<int> lifetime=callback_lifetime;

        // New Project
        
        DialogBox* new_project_dialog = context.gui->create_dialog(
            new_project_key,
            new_project_title,
            DialogType::File,
            true);
        
        if (!new_project_dialog) {
            runtime_export_error="Could not register New Project dialog.";
            return;
        }
        new_project_dialog->set_filters(std::string("Salix Project (*.salixproj){.salixproj},All files (*.*){.*}"));

        new_project_dialog->set_callback([this,lifetime](const FileDialogResult& result) {
            if (lifetime.expired()) return;
            
            if (result.is_ok) {
                runtime_export_error.clear();
                const auto selects_collection_root=[&] {
                    const auto& root=context.project_manager->user_storage_paths().projects_directory;
                    std::error_code ec;
                    return !root.empty() && std::filesystem::equivalent(
                        std::filesystem::path(result.file_path_name).parent_path(),root,ec) && !ec;
                };
                if(!context.project_manager) {
                    runtime_export_error="New Project requires a project manager.";
                } else if(selects_collection_root()) {
                    runtime_export_error="New Project rejected: create or choose an empty project folder inside Projects, not Projects itself.";
                } else if(create_authored_project(result.file_path_name,runtime_export_error)) {
                    // Use the same checked selection as Open Project.
                    select_open_project(result.file_path_name);
                    return;
                } else runtime_export_error="New Project rejected: "+runtime_export_error;
                std::cerr<<"[LaunchState] "<<runtime_export_error<<'\n';
            } else {
                std::cout << "Action: New Project dialog canceled (via callback)." << std::endl;
            }
        });


        // Open Project
        
        DialogBox* open_project_dialog = context.gui->create_dialog(
            open_project_key,
            open_project_title,
            DialogType::File,
            false);

        if (!open_project_dialog) {
            runtime_export_error="Could not register Open Project dialog.";
            return;
        }
        open_project_dialog->set_filters(std::string("Project descriptors{.salixproj,.json},Authored Realms{.realm,.rlm,.realmy,.rlmy,.yaml,.yml},All files (*.*){.*}"));
        open_project_dialog->set_default_path(context.project_manager
            ?context.project_manager->editor_project_browse_directory():".");

        open_project_dialog->set_callback([this,lifetime](const FileDialogResult& result) {
            if (lifetime.expired()) return;
            
            if (result.is_ok) {
                select_open_project(result.file_path_name);
            } else {
                std::cout << "Action: Open Project dialog canceled (via callback)." << std::endl;
            }
        });

        // Run Project
        
        DialogBox* run_project_dialog = context.gui->create_dialog(
           run_project_key,
           run_project_title,
           DialogType::File,
           false);

        if (!run_project_dialog) {
            runtime_export_error="Could not register Run Project dialog.";
            return;
        }
        run_project_dialog->set_filters(std::string("Project or Runtime Realm{.salixproj,.json},Salix Project{.salixproj},Runtime JSON{.json},All files (*.*){.*}"));

        run_project_dialog->set_callback([this,lifetime](const FileDialogResult& result) {
            if (lifetime.expired()) return;
            
            if (result.is_ok) {
                select_run_target(result.file_path_name);
            } else {
                // Cancel or rejection must not silently turn an explicit export
                // request into an ordinary authored-start launch on retry.
                std::cout << "Action: Run Project dialog canceled (via callback)." << std::endl;
            }
        });

    }
    
   
#ifdef SALIX_TESTS_ENABLED
    void LaunchState::set_runtime_export_filename_for_testing(const std::string& filename) {
        pimpl->runtime_export_filename.fill('\0');
        const auto count=(std::min)(filename.size(),pimpl->runtime_export_filename.size()-1);
        std::copy_n(filename.data(),count,pimpl->runtime_export_filename.data());
    }
    void LaunchState::set_launch_target_for_testing(const std::string& path) {
        pimpl->launch_target.fill('\0');
        const auto count=(std::min)(path.size(),pimpl->launch_target.size()-1);
        std::copy_n(path.data(),count,pimpl->launch_target.data());
    }
#endif

    void LaunchState::Pimpl::setup_ui() {
        
        create_dialog_boxes();
        is_first_frame = false;
    }
    
} // namespace Salix