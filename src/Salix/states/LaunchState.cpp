// Salix/states/LaunchState.cpp
#include <Salix/states/LaunchState.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineMode.h>
#include <Salix/input/IInputManager.h>
#include <Salix/gui/IGui.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/ProjectDescriptor.h>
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
        std::array<char,256> runtime_export_filename{};
        std::string runtime_export_error;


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
        
     };
    LaunchState::LaunchState() : pimpl(std::make_unique<Pimpl>()) {}
    LaunchState::~LaunchState() {}

    void LaunchState::on_enter(const InitContext& new_context) {
        std::cout << "Entering LaunchState..." << std::endl;
        pimpl->context = new_context;
        pimpl->runtime_export_filename.fill('\0');
        pimpl->runtime_export_error.clear();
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
        ImVec2 window_size(450, 370); 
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
            context.gui->show_dialog_by_key(new_project_key);
        }
        if (ImGui::Button("Open Project", ImVec2(-1, 0))) {
            context.gui->show_dialog_by_key(open_project_key);
        }
        ImGui::TextUnformatted("Optional: exact export filename (Assets/Realms)");
        const bool enter=ImGui::InputText("##RuntimeExportFilename",runtime_export_filename.data(),
            runtime_export_filename.size(),ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::TextWrapped("Run Project or Enter: choose the .salixproj descriptor, not the exported JSON.");
        ImGui::TextWrapped("Empty filename requires a runtime starting Realm.");
        const bool clicked=ImGui::Button("Run Project", ImVec2(-1, 0));
        if (enter || clicked) {
            context.gui->show_dialog_by_key(run_project_key);
        }
        if (ImGui::Button("Options", ImVec2(-1, 0))) {
            should_switch_to_options = true;
        }
        if (ImGui::Button("Quit", ImVec2(-1, 0))) {
            should_quit_engine = true;
        }
        if (!runtime_export_error.empty()) ImGui::TextWrapped("%s",runtime_export_error.c_str());

        ImGui::End();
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

    void LaunchState::Pimpl::create_dialog_boxes() {

        // New Project
        
        DialogBox* new_project_dialog = context.gui->create_dialog(
            new_project_key,
            new_project_title,
            DialogType::File,
            true);
        
        new_project_dialog->set_filters(std::string("Salix Project (*.salixproj){.salixproj},All files (*.*){.*}"));

        new_project_dialog->set_callback([this](const FileDialogResult& result) {
            
            if (result.is_ok) {
                // will add new project creation method later
                this->should_switch_to_editor = true;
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

        open_project_dialog->set_filters(std::string("Salix Project (*.salixproj){.salixproj},All files (*.*){.*}"));

        open_project_dialog->set_callback([this](const FileDialogResult& result) {
            
            if (result.is_ok) {
                if (!context.project_manager) {
                    std::cerr << "[LaunchState] Open Project requires a project manager.\n";
                    return;
                }
                ProjectConfig config;
                std::filesystem::path authored_realm;
                std::string error;
                if (!read_editor_project_selection(result.file_path_name,config,authored_realm,error)) {
                    std::cerr << "[LaunchState] Open Project rejected: " << error << '\n';
                    return;
                }
                // Dialog folder metadata can be stale; use the validated file location.
                const auto& data=config.project_data;
                const auto selected=std::filesystem::path(data.project_path)/data.project_file_name;
                context.project_manager->set_project_to_load(selected.string());
                context.project_manager->set_loaded_project_directory(data.project_path);
                g_project_root_path=std::filesystem::path(data.project_path);
                this->should_switch_to_editor = true;
                std::cout << "Action: Open Project selected (via callback)." << std::endl; // Add a debug message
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

        run_project_dialog->set_filters(std::string("Salix Project (*.salixproj){.salixproj},All files (*.*){.*}"));

        run_project_dialog->set_callback([this](const FileDialogResult& result) {
            
            if (result.is_ok) {
                const std::filesystem::path selected(result.file_path_name);
                if (!context.project_manager || selected.empty() ||
                    !selected.is_absolute() || !selected.has_filename()) {
                    runtime_export_error="Run Project requires an absolute project descriptor path and project manager.";
                    std::cerr << "[LaunchState] " << runtime_export_error << '\n';
                    return;
                }
                const auto descriptor = selected.lexically_normal();
                const std::string filename(runtime_export_filename.data());
                runtime_export_error.clear();
                if (!filename.empty()) {
                    // Preflight the explicit export before requesting transition.
                    // GameState revalidates at consumption; never fall back.
                    if (!context.project_manager->select_runtime_export(
                            descriptor.generic_string(),filename,runtime_export_error)) {
                        runtime_export_error="Runtime export rejected: "+runtime_export_error+
                            " Choose the project descriptor; keep the exact exported filename.";
                        std::cerr<<"[LaunchState] "<<runtime_export_error<<'\n';
                        return;
                    }
                } else {
                    if (!context.project_manager->select_runtime_project(
                            descriptor.generic_string(),runtime_export_error)) {
                        runtime_export_error="Run Project rejected: "+runtime_export_error+
                            " For an authored project, enter the exported runtime filename.";
                        std::cerr<<"[LaunchState] "<<runtime_export_error<<'\n';
                        return;
                    }
                }
                runtime_export_filename.fill('\0');
                this->should_switch_to_game = true;
                std::cout << "Action: Run Project selected (via callback)." << std::endl; // Add a debug message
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
#endif

    void LaunchState::Pimpl::setup_ui() {
        
        create_dialog_boxes();
        is_first_frame = false;
    }
    
} // namespace Salix