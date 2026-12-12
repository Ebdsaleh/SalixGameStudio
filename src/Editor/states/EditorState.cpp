// Editor/state/EditorState.cpp

#define IMGUI_HAS_DOCK
#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>

#include <Editor/states/EditorState.h>
#include <Editor/camera/EditorCamera.h>

// Core engine systems needed
#include <Salix/core/EngineMode.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/EngineInterface.h>
#include <Salix/core/Engine.h>
#include <Salix/input/ImGuiInputManager.h>
#include <Salix/window/sdl/SDLWindow.h>
#include <Salix/core/SDLTimer.h>
// Scene related 
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/RenderableElement.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/BoxCollider.h>
#include <Salix/events/BeforeEntityPurgedEvent.h>
#include <Salix/events/BeforeElementPurgedEvent.h>
#include <Salix/events/EventManager.h>
#include <Salix/management/FileManager.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <Salix/gui/StoragePreferencesWindow.h>
#include <Salix/management/ProjectDescriptor.h>
#include <Salix/management/Project.h>
#include <Salix/management/RealmManager.h>
#include <Editor/management/RealmLoader.h>
#include <Salix/management/RealmFormat.h>
#include <Editor/management/EditorRealmWorkspace.h>
#include <limits>
#include <algorithm>
#include <Editor/management/AuthoredRealmBuilder.h>
#include <Editor/management/EditorLayout.h>
#include <filesystem>
#include <array>
#include <optional>
#include <vector>
#include <utility>
#include <stdexcept>
#include <Editor/management/RealmSnapshot.h>
// Editor-specific systems
#include <Editor/EditorContext.h>
#include <Editor/ArchetypeInstantiator.h>
#include <Editor/events/OnMainCameraChangedEvent.h>
#include <Editor/panels/PanelManager.h>
#include <Editor/panels/WorldTreePanel.h>
#include <Editor/panels/ScryingMirrorPanel.h>
#include <Editor/panels/RealmDesignerPanel.h>
#include <Editor/panels/RealmPortalPanel.h>
#include <Editor/panels/ProjectSettingsPanel.h>
#include <Editor/panels/ThemeEditorPanel.h>
#include <Salix/reflection/EditorDataMode.h>

// For ImGui Docking
#include <Salix/gui/IGui.h>
#include <Salix/gui/imgui/opengl/OpenGLImGui.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/IRenderer3D.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/window/IWindow.h>
#include <Salix/gui/ITheme.h>
#include <Salix/gui/IThemeManager.h>
#include <Salix/gui/IFont.h>
#include <Salix/gui/IFontManager.h>
#include <Salix/gui/imgui/ImGuiTheme.h>
#include <Salix/gui/DialogBox.h>
#include <ImGuiFileDialog/ImGuiFileDialog.h>

#include <ImGuizmo.h>
#include <iostream>
#include <memory>
#include <cassert>
#include <fstream> // For file logging
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace Salix {

    // The Pimpl struct holds all the state's data
    struct EditorState::Pimpl {
        bool is_first_frame = true;
        bool session_exited = false;
        float total_time = 0.0f;

        
        std::unique_ptr<EditorCamera> camera;
        std::unique_ptr<EditorContext> editor_context;
        // Destroy workspace records before the context owning the active manager.
        std::unique_ptr<EditorRealmWorkspace> realm_workspace;
        std::optional<std::filesystem::path> pending_realm_open;
        std::optional<std::uint64_t> pending_realm_activation;
        std::optional<std::string> pending_realm_new;
        struct CloseRequest {
            std::uint64_t id;
            bool discard;
            std::optional<std::string> consent_stamp{};
        };
        std::optional<CloseRequest> pending_realm_close;
        std::string realm_open_status;
        bool workspace_switched = false;
        std::optional<std::filesystem::path> pending_realm_save;
        bool pending_realm_save_all=false;
        std::string realm_save_status;
        void request_realm_save(const std::filesystem::path& destination);
        void process_realm_save();
        void request_realm_save_all();
        void request_project_save();
        void next_project_save_destination();
        void cancel_realm_form();
        bool project_save_active=false;
        RealmSaveDestinations project_save_destinations;
        std::filesystem::path project_descriptor_file;
        std::string project_descriptor_bytes;
        void request_realm_open(const std::filesystem::path& source);
        void request_realm_new(const std::string& name);
        void request_realm_close(std::uint64_t id,bool discard);
        void request_realm_activation(std::uint64_t id);
        void process_realm_open();
        std::unique_ptr<Realm> stage_realm_preview(const EditorRealmDocument&,Camera*&);
        enum class RealmForm { None, New, Open, SaveAs, Close };
        RealmForm realm_form=RealmForm::None;
        std::uint64_t form_document=0;
        std::string form_stamp,form_error;
        bool form_close_after_save=false;
        std::array<char,4096> realm_form_input{};
        std::vector<std::string> realm_open_files;
        std::optional<std::uint64_t> save_close_target;
        bool show_realm_status=false;
        bool show_preferences=false;
        std::string preferences_status;
        bool realm_ui_ready() const;
        void begin_realm_form(RealmForm form,bool close_after=false);
        bool submit_realm_form(const std::string& value);
        void choose_realm_close(bool save,bool discard);
        void ui_save_realm();
        void ui_close_realm();
        void draw_realm_form();
        void draw_realm_status();
        void draw_realm_selector();
        // Derived presentation state, never used as save/exit authorization.
        bool active_title_dirty=false;
        void refresh_window_title();
        void reset_realm_ui();
        std::unique_ptr<PanelManager> panel_manager;
        std::unique_ptr<Project> mock_project;
        RealmDesignerPanel* realm_designer = nullptr;
        RealmPortalPanel* realm_portal = nullptr;
        bool show_theme_editor = false; 
        bool show_camera_debug_window = true;
        bool layout_pending=true;
        std::filesystem::path project_layout_file,default_layout_file,project_workspace_file;
        editor_layout::PersonalLayout personal_layout;
        void persist_realm_session();
        bool pending_workspace_save=false;
        void request_workspace_save();
        void process_workspace_save();
        enum class LayoutAction { None, SaveProject, SaveDefault, RestoreProject, RestoreDefault };
        LayoutAction layout_action=LayoutAction::None;
        std::string layout_status;
#ifdef SALIX_TESTS_ENABLED
        std::filesystem::path test_default_layout_file;
#endif
        void restore_layout(ImGuiID id,ImVec2 size);
        void save_layout(ImGuiID id,ImVec2 size);
        void apply_layout_visibility(const editor_layout::Layout&);
        std::array<bool,editor_layout::titles.size()> layout_visibility();
        bool show_project_settings  = false;
        void handle_first_frame_setup();
        void begin_dockspace();
        void update_menu_bar_and_panels();
        void draw_main_menu();
        void show_panel(const std::string& name);
        void choose_projection(bool orthographic);
        void request_exit();
        void request_close_project();
        void show_open_project_picker(bool create=false);
        void process_project_open();
        std::string open_project_dialog_key="EditorChooseExistingProject";
        std::string new_project_dialog_key="EditorChooseNewProjectLocation";
        bool pending_project_creation=false;
        bool new_project_target=false;
        bool new_project_created=false;
        std::shared_ptr<int> project_picker_lifetime;
        std::optional<std::string> pending_project_open;
        std::string open_project_target;
        bool close_project_ready() const;
        bool session_dialog_open() const;
        bool close_project_requested=false;
        bool launcher_return_queued=false;
        std::shared_ptr<bool> exit_request;
        enum class ExitChoice { None, Save, Discard, Cancel };
        ExitChoice exit_choice=ExitChoice::None;
        bool exit_confirmation=false;
        std::string exit_status;
        std::string exit_documents;
        std::vector<std::pair<std::uint64_t,std::string>> exit_stamps;
        void draw_exit_confirmation();
        void process_exit_request();
        // Session-pinned source and settings, not mutable launcher selection.
        std::filesystem::path export_source;
        std::filesystem::path export_project_root;
        ProjectRenderingSettings export_settings;
        bool export_session_ready = false;
        bool show_export_window = false;
        std::array<char,256> export_filename{};
        std::optional<std::string> pending_export;
        std::string export_status;
        void request_runtime_export(const std::string& filename);
        void process_runtime_export();
        void draw_runtime_export_window();
        struct DraftRequest { std::string filename; std::string name; };
        bool show_draft_window=false;
        std::array<char,256> draft_filename{};
        std::array<char,256> draft_name{};
        std::optional<DraftRequest> pending_draft;
        std::string draft_status;
        void request_authored_draft(const std::string& filename, const std::string& name);
        void process_authored_draft();
        void draw_authored_draft_window();
        void render_menu_bar_and_panels();
        void end_dockspace();
        // for testing
        // void create_mock_scene();
        void process_input();
        void draw_debug_window();
       
    };

    EditorState::EditorState() : pimpl(std::make_unique<Pimpl>()) {}
    EditorState::~EditorState() {}
#ifdef SALIX_TESTS_ENABLED
    EditorContext* EditorState::get_context_for_testing() const { return pimpl->editor_context.get(); }
#endif

    void EditorState::on_enter(const InitContext& engine_context) {
        // A state instance owns one Editor session. Engine transitions create a fresh state.
        if (pimpl->editor_context) {
            std::cerr<<"EditorState: reuse requires a fresh state instance.\n";
            return;
        }
        pimpl->session_exited=false;
        pimpl->exit_request.reset();
        pimpl->exit_choice=Pimpl::ExitChoice::None;
        pimpl->exit_confirmation=false;
        pimpl->exit_status.clear();
        pimpl->exit_documents.clear();
        pimpl->exit_stamps.clear();
        pimpl->close_project_requested=false;
        pimpl->launcher_return_queued=false;
        pimpl->reset_realm_ui();
        if (pimpl->editor_context) pimpl->editor_context->end_realm_edit_scope();
        pimpl->realm_workspace.reset();
        pimpl->pending_realm_open.reset();
        pimpl->pending_realm_activation.reset();
        pimpl->pending_realm_new.reset();
        pimpl->pending_realm_close.reset();
        pimpl->realm_open_status.clear();
        pimpl->pending_realm_save.reset();
        pimpl->pending_realm_save_all=false;
        pimpl->realm_save_status.clear();
        pimpl->workspace_switched=false;
        pimpl->export_session_ready=false;
        pimpl->layout_pending=true;
        pimpl->layout_action=Pimpl::LayoutAction::None;
        pimpl->layout_status.clear();
        pimpl->project_layout_file.clear();
        pimpl->project_workspace_file.clear();
        pimpl->pending_workspace_save=false;
        pimpl->default_layout_file.clear();
        pimpl->personal_layout=editor_layout::PersonalLayout{};
        pimpl->is_first_frame=true;
        pimpl->pending_export.reset();
        pimpl->show_export_window=false;
        pimpl->export_filename.fill('\0');
        pimpl->export_status.clear();
        pimpl->pending_draft.reset();
        pimpl->show_draft_window=false;
        pimpl->draft_filename.fill('\0');
        pimpl->draft_name.fill('\0');
        pimpl->draft_status.clear();
        // Open a log file to trace the initialization steps
        std::ofstream log_file("editor_init.log");
        if (!log_file.is_open()) {
            std::cerr << "FATAL DEBUG ERROR: Could not open editor_init.log for writing!" << std::endl;
            return;
        }

        log_file << "[DEBUG] Entering EditorState::on_enter..." << std::endl;
        
        // --- Let's check every pointer from the engine_context ---
        if (!engine_context.engine) { log_file << "[FATAL] engine_context.engine is NULL!" << std::endl; return; }
        if (!engine_context.gui) { log_file << "[FATAL] engine_context.gui is NULL!" << std::endl; return; }
        if (!engine_context.renderer) { log_file << "[FATAL] engine_context.renderer is NULL!" << std::endl; return; }
        if (!engine_context.asset_manager) { log_file << "[FATAL] engine_context.asset_manager is NULL!" << std::endl; return; }
        if (!engine_context.event_manager) { log_file << "[FATAL] engine_context.event_manager is NULL!" << std::endl; return; }
        if (!engine_context.project_manager) { log_file << "[FATAL] engine_context.project_manager is NULL!" << std::endl; return; }
        if (!engine_context.theme_manager) { log_file << "[FATAL] engine_context.theme_manager is NULL!" << std::endl; return; }
        if (!engine_context.font_manager) { log_file << "[FATAL] engine_context.font_manager is NULL!" << std::endl; return; }
        
        if (!engine_context.window) { log_file << "[FATAL] engine_context.window is NULL!" << std::endl; return; }
        if (!engine_context.app_config) { log_file << "[FATAL] engine_context.app_config is NULL!" << std::endl; return; }
        // The Editor still requires OpenGL for its native GUI and viewport integration.
        IRenderer3D* spatial_renderer = dynamic_cast<OpenGLRenderer*>(engine_context.renderer);
        if (!spatial_renderer) {
            log_file << "[FATAL] Editor requires an OpenGL renderer." << std::endl;
            return;
        }
        log_file << "[DEBUG] All pointers in engine_context are valid." << std::endl;

        // Validate the selected file again at the Editor entry boundary.
        // Do not initialize a runtime Project or load its native game DLL.
        const auto external_target=engine_context.project_manager->consume_editor_realm_target();
        ProjectConfig project_config;
        std::filesystem::path authored_realm;
        std::string project_error;
        if (!read_editor_project_selection_snapshot(engine_context.project_manager->get_project_to_load(),
                                           project_config,authored_realm,pimpl->project_descriptor_bytes,project_error)) {
            log_file << "[FATAL] Editor project selection rejected: " << project_error << std::endl;
            std::cerr << "[Editor] Project selection rejected: " << project_error << '\n';
            return;
        }
        std::optional<AuthoredRealmDocument> native_startup;
        std::optional<std::string> native_startup_bytes;
        if (is_native_realm_file(authored_realm)) {
            native_startup_bytes=read_native_realm_bytes(authored_realm,project_error);
            if (!native_startup_bytes) {
                log_file<<"[FATAL] Native Realm startup rejected: "<<project_error<<'\n';
                return;
            }
            auto parsed=read_authored_realm_source(*native_startup_bytes,authored_realm);
            if (!parsed.document) {
                log_file<<"[FATAL] Native Realm startup rejected: "<<parsed.error<<'\n';
                std::cerr<<"[Editor] Native Realm startup rejected: "<<parsed.error<<'\n';
                return;
            }
            native_startup=std::move(parsed.document);
        }
        g_project_root_path=std::filesystem::path(project_config.project_data.project_path);
        log_file << "[DEBUG] Declared starting Realm: " << authored_realm << std::endl;

        // 1. Create the editor's systems
        log_file << "[DEBUG] Creating EditorContext..." << std::endl;
        pimpl->editor_context = std::make_unique<EditorContext>();
        pimpl->export_source=authored_realm;
        pimpl->export_project_root=std::filesystem::path(project_config.project_data.project_path);
        pimpl->export_settings=project_config.rendering_settings;
        pimpl->project_descriptor_file=pimpl->export_project_root/project_config.project_data.project_file_name;
        pimpl->project_layout_file=pimpl->export_project_root/
            (project_config.project_data.project_file_name+".editor-layout");
        pimpl->project_workspace_file=pimpl->export_project_root/
            (project_config.project_data.project_file_name+".editor-workspace");
#ifdef SALIX_TESTS_ENABLED
        if (!pimpl->test_default_layout_file.empty())
            pimpl->default_layout_file=pimpl->test_default_layout_file;
        else
#endif
            pimpl->personal_layout.configure(engine_context.project_manager->user_storage_paths());
        pimpl->editor_context->project_config=std::move(project_config);
        log_file << "[DEBUG] Creating PanelManager..." << std::endl;
        pimpl->panel_manager = std::make_unique<PanelManager>();
        log_file << "[DEBUG] Editor systems created." << std::endl;

        // 2. Populate the EditorContext with services from the engine
        log_file << "[DEBUG] Populating EditorContext..." << std::endl;
        pimpl->editor_context->init_context = &engine_context;
        pimpl->editor_context->gui = engine_context.gui;
        pimpl->editor_context->renderer = engine_context.renderer;
        pimpl->editor_context->asset_manager = engine_context.asset_manager;
        pimpl->editor_context->event_manager = engine_context.event_manager;
        pimpl->editor_context->project_manager = engine_context.project_manager;
        pimpl->editor_context->panel_manager = pimpl->panel_manager.get();
        pimpl->editor_context->theme_manager = engine_context.theme_manager;
        pimpl->editor_context->font_manager = engine_context.font_manager;
        log_file << "[DEBUG] EditorContext populated." << std::endl;

        // Subscribe this EditorState instance to listen for Editor category events.
        if (pimpl->editor_context->event_manager) {
            log_file << "[DEBUG] Subscribing EditorState to EventManager..." << std::endl;
            pimpl->editor_context->event_manager->subscribe(EventCategory::Editor, this);
        }

        // 4. Set the engine mode
        log_file << "[DEBUG] Setting engine mode to Editor..." << std::endl;
        engine_context.engine->set_mode(EngineMode::Editor);
        log_file << "[DEBUG] Engine mode set." << std::endl;

        // 5. Create and initialize all the editor panels
        
        log_file << "[DEBUG] Creating WorldTreePanel..." << std::endl;
        auto world_tree_panel = std::make_unique<WorldTreePanel>();
        std::string world_tree_name = "World Tree Panel";
        log_file << "[DEBUG] Initializing WorldTreePanel..." << std::endl;
        world_tree_panel->initialize(pimpl->editor_context.get());
        log_file << "[DEBUG] Registering WorldTreePanel..." << std::endl;
        pimpl->panel_manager->register_panel(std::move(world_tree_panel), world_tree_name);
        log_file << "[DEBUG] WorldTreePanel registered." << std::endl;
        
        
        log_file << "[DEBUG] Creating ScryingMirrorPanel..." << std::endl;
        auto scrying_mirror_panel = std::make_unique<ScryingMirrorPanel>();
        std::string scrying_mirror_name = "Scrying Mirror Panel";
        log_file << "[DEBUG] Initializing ScryingMirrorPanel..." << std::endl;
        scrying_mirror_panel->initialize(pimpl->editor_context.get());
        log_file << "[DEBUG] Registering ScryingMirrorPanel..." << std::endl;
        pimpl->panel_manager->register_panel(std::move(scrying_mirror_panel), scrying_mirror_name);
        log_file << "[DEBUG] ScryingMirrorPanel registered." << std::endl;
        
        
        log_file << "[DEBUG] Creating RealmDesignerPanel..." << std::endl;
        auto realm_designer_panel = std::make_unique<RealmDesignerPanel>();
        std::string realm_designer_name = "Realm Designer Panel";
        log_file << "[DEBUG] Initializing RealmDesignerPanel..." << std::endl;
        realm_designer_panel->initialize(pimpl->editor_context.get());
        pimpl->panel_manager->register_panel(std::move(realm_designer_panel), realm_designer_name);
        pimpl->realm_designer = dynamic_cast<RealmDesignerPanel*>(pimpl->panel_manager->get_panel("Realm Designer Panel"));
        log_file << "[DEBUG] RealmDesignerPanel registered..." << std::endl;
        

        
        log_file << "[DEBUG] Creating RealmPortalPanel..." << std::endl;
        auto realm_portal_panel = std::make_unique<RealmPortalPanel>();
        std::string realm_portal_name = "Realm Portal Panel";
        log_file << "[DEBUG] Initializing RealmPortalPanel..." << std::endl;
        realm_portal_panel->initialize(pimpl->editor_context.get());
        pimpl->panel_manager->register_panel(std::move(realm_portal_panel), realm_portal_name);
        pimpl->realm_portal = dynamic_cast<RealmPortalPanel*>(pimpl->panel_manager->get_panel("Realm Portal Panel"));
        log_file << "[DEBUG] RealmPotalPanel registered..." << std::endl;
        

        
        log_file << "[DEBUG] Creating ThemeEditorPanel..." << std::endl;
        auto theme_editor_panel = std::make_unique<ThemeEditorPanel>();
        std::string theme_editor_name = "Theme Editor Panel";
        log_file << "[DEBUG] Initializing ThemeEditorPanel..." << std::endl;
        theme_editor_panel->initialize(pimpl->editor_context.get());
        log_file << "[DEBUG] Registering ThemeEditorPanel..." << std::endl;
        pimpl->panel_manager->register_panel(std::move(theme_editor_panel), theme_editor_name);
        log_file << "[DEBUG] ThemeEditorPanel registered." << std::endl;

        
        
        // NEW ProjectSettingsPanel
        log_file << "[DEBUG] Creating ProjectSettingsPanel..." << std::endl;
        auto project_settings_panel = std::make_unique<ProjectSettingsPanel>();
        std::string project_settings_name = "Project Settings Panel";
        log_file << "[DEBUG] Initializing Project Settings Panel..." << std::endl;
        project_settings_panel->initialize(pimpl->editor_context.get());
        log_file << "[DEBUG] Registering Project Settings Panel..." << std::endl;
        pimpl->panel_manager->register_panel(std::move(project_settings_panel), project_settings_name);
        log_file << "[DEBUG] ProjectSettingsPanel registered." << std::endl;
        
        
        // --- Register Dialog Boxes ---
        log_file << "[DEBUG] Creating and registering utility dialog boxes..." << std::endl;
        if (auto* gui = pimpl->editor_context->gui) {
            // Register through IGui so both production backends and headless
            // fixtures use the same code without invoking ImGuiFileDialog.
            bool registered = true;
            for (auto entry : { std::pair<const char*, const char*>{"SelectImageFile", "Select Image File"},
                                {"SelectAudioFile", "Select Audio Clip"},
                                {"SelectSourceFile", "Select Source File"},
                                {"SelectFile", "Select File"} }) {
                std::string key = entry.first, title = entry.second;
                if (!gui->create_dialog(key, title, DialogType::File, false)) registered = false;
            }
            if (registered) log_file << "[DEBUG] Utility dialogs registered." << std::endl;
            else log_file << "[ERROR] Utility dialog registration incomplete." << std::endl;
        }

        // --- Create and initialize the EditorRealmManager ---
        log_file << "[DEBUG] Creating EditorRealmManager..." << std::endl;
        pimpl->editor_context->editor_realm_manager = std::make_unique<EditorRealmManager>(pimpl->editor_context.get());


        log_file << "[DEBUG] EditorState::on_enter FINISHED successfully." << std::endl;

        pimpl->camera = std::make_unique<EditorCamera>();
        pimpl->camera->initialize(pimpl->editor_context.get());
        pimpl->camera->set_planar_authoring_mode(true); // Only valid explicit Planar2D opts in.
        pimpl->editor_context->editor_camera = pimpl->camera.get();
        spatial_renderer->set_active_camera(pimpl->camera.get());
        
        engine_context.window->set_size(
            engine_context.app_config->window_config.width,
            engine_context.app_config->window_config.height
        );

            engine_context.renderer->on_window_resize(
            engine_context.app_config->window_config.width,
            engine_context.app_config->window_config.height
        );
        if (pimpl->editor_context->editor_realm_manager->realm_is_empty()) {
            // load the scene/realm based on the EditorDataMode set during the Engine initialization.
            if (pimpl->editor_context->data_mode == EditorDataMode::Yaml) {
                std::cout << "DEBUG: Starting YAML load..." << std::endl;
                std::cout << "[Editor] Setting path to the realm from Project Manager..." << std::endl;
                std::cout << "REALM TO LOAD: " << authored_realm << std::endl;
                if (native_startup)
                    pimpl->editor_context->editor_realm_manager->initialize_detached_document(
                        std::move(native_startup->entities));
                else
                    pimpl->editor_context->editor_realm_manager->load_realm_from_file(authored_realm.string());

                std::cout << "DEBUG: Load completed. Vector size: " 
                        << pimpl->editor_context->editor_realm_manager->get_realm_size() << std::endl;

                pimpl->editor_context->editor_realm_manager->validate_realm();
                pimpl->editor_context->editor_realm_manager->print_hierarchy();
            }
            else {
                std::cerr << "EditorState::initialize - Invalid EditorDataMode detected!" << std::endl;
            }
        }
         // The preview realm has no live entities yet. Select and activate the
         // YAML game camera only AFTER the first rebuild has instantiated it.
         pimpl->editor_context->active_realm = pimpl->editor_context->preview_realm.get();
         pimpl->export_session_ready=true;
         // Preserve legacy startup/recovery behavior. Enable workspace
         // switching only if the strict source agrees with the actual model.
         try {
             auto workspace = std::make_unique<EditorRealmWorkspace>(pimpl->export_project_root);
             std::string error;
             bool opened=workspace->open(authored_realm,error);
             if (opened && native_startup_bytes &&
                 workspace->active_document()->source_bytes()!=*native_startup_bytes) {
                 error="Native Realm changed during startup; reopen the project";
                 opened=false;
             }
             if (opened && workspace->bind_active(*pimpl->editor_context,error)) {
                 pimpl->realm_workspace=std::move(workspace);
                 if (native_startup) pimpl->workspace_switched=true;
                 std::string detail;
                 std::unique_ptr<Realm> restored_preview;
                 std::filesystem::path restored_source;
                 Camera* restored_camera=nullptr;
                 if (engine_context.project_manager->workspace_persistence_enabled() &&
                     pimpl->realm_workspace->restore_session(pimpl->project_workspace_file,
                         *pimpl->editor_context,[&](const EditorRealmDocument& doc) {
                             restored_source=doc.source_path();
                             restored_preview=pimpl->stage_realm_preview(doc,restored_camera);
                         },detail)) {
                     // No live entities existed in the old startup preview.
                     auto& ctx=*pimpl->editor_context;
                     ctx.active_realm=nullptr;
                     ctx.preview_realm=std::move(restored_preview);
                     ctx.active_realm=ctx.preview_realm.get();
                     ctx.main_camera=restored_camera;
                     ctx.realm_is_dirty=false;
                     pimpl->export_source.swap(restored_source);
                     pimpl->workspace_switched=true;
                     std::cout<<"[Editor Workspace] Restored "<<pimpl->realm_workspace->size()<<" Realm(s).\n";
                 }
                 if (!detail.empty()) {
                     pimpl->realm_open_status=detail;
                     pimpl->show_realm_status=true;
                     std::cerr<<"[Editor Workspace] "<<detail<<'\n';
                 }
             } else {
                 pimpl->realm_open_status="Workspace unavailable: "+error;
                 std::cerr<<"[Editor Workspace] "<<pimpl->realm_open_status<<'\n';
             }
         } catch (const std::exception& e) {
             pimpl->realm_open_status=std::string("Workspace unavailable: ")+e.what();
         }
         // An explicit external document wins over the restored active
         // selection. Stage before the first interactive frame and keep
         // the already-open workspace if the target cannot be activated.
         if(!external_target.empty()) {
             try {
                 if(!pimpl->realm_workspace) throw std::runtime_error("no verified bound workspace");
                 std::filesystem::path descriptor,selected;
                 std::string error;
                 if(!resolve_editor_realm_target(external_target,descriptor,selected,error))
                     throw std::runtime_error(error);
                 if(!std::filesystem::equivalent(descriptor,pimpl->project_descriptor_file))
                     throw std::runtime_error("external Realm owner changed during startup");
                 auto& ctx=*pimpl->editor_context;
                 std::unique_ptr<Realm> preview;
                 std::filesystem::path next_source;
                 Camera* next_camera=nullptr;
                 auto reserve=[](const EditorRealmManager& manager) {
                     std::uint64_t high=0;
                     for(const auto& entity:manager.get_realm()) {
                         high=(std::max)(high,entity.id.get_value());
                         for(const auto& element:entity.elements) {
                             if(element.type_name!="Transform" && element.type_name!="BoxCollider" &&
                                element.type_name!="Camera" && element.type_name!="Sprite2D")
                                 throw std::runtime_error("external activation currently requires built-in preview Elements");
                             high=(std::max)(high,element.id.get_value());
                         }
                     }
                     if(high>(std::numeric_limits<std::uint64_t>::max)()-1000000)
                         throw std::runtime_error("authored ID exceeds preview allocation range");
                     return high;
                 };
                 if(!pimpl->realm_workspace->open_bound(selected,ctx,[&](const EditorRealmDocument& doc) {
                     SimpleGuid::update_next_id((std::max)(reserve(*ctx.editor_realm_manager),reserve(doc.manager())));
                     next_source=doc.source_path();
                     preview=pimpl->stage_realm_preview(doc,next_camera);
                     ctx.begin_realm_edit_scope();
                 },error)) throw std::runtime_error(error);
                 if(preview) {
                     spatial_renderer->set_active_camera(pimpl->camera.get());
                     ctx.clear_realm_selection();
                     if(pimpl->realm_designer) pimpl->realm_designer->reset_realm_interaction();
                     if(pimpl->realm_portal) pimpl->realm_portal->reset_realm_interaction();
                     ctx.active_realm=nullptr;
                     ctx.preview_realm=std::move(preview);
                     ctx.active_realm=ctx.preview_realm.get();
                     ctx.main_camera=next_camera;
                     ctx.realm_is_dirty=false;
                     pimpl->export_source.swap(next_source);
                     pimpl->workspace_switched=true;
                 }
                 pimpl->realm_open_status="External Realm opened: "+selected.string();
                 std::cout<<"[Editor] "<<pimpl->realm_open_status<<'\n';
             } catch(const std::exception& e) {
                 pimpl->realm_open_status=std::string("External Realm rejected: ")+e.what();
                 std::cerr<<"[Editor] "<<pimpl->realm_open_status<<'\n';
             }
             pimpl->show_realm_status=true;
         }
         // Engine owns only a weak flag, never an Editor callback. A failed
         // startup before this point retains the normal launcher/exit route.
         if (auto* engine=dynamic_cast<Engine*>(engine_context.engine))
             pimpl->exit_request=engine->defer_shutdown_requests();
         else
             pimpl->exit_request=std::make_shared<bool>(false);
         pimpl->refresh_window_title();
    }




    void EditorState::on_exit() {
        if (pimpl->session_exited) return;
        // Only a committed post-presentation project return writes the
        // preference. A rejected or interrupted request must not write it.
        if (pimpl->launcher_return_queued) pimpl->persist_realm_session();
        pimpl->session_exited=true;
        if (auto* ctx=pimpl->editor_context.get()) {
            if (ctx->init_context && ctx->init_context->window)
                ctx->init_context->window->set_contextual_title({});
        }
        pimpl->project_picker_lifetime.reset();
        pimpl->pending_project_open.reset();
        pimpl->pending_workspace_save=false;
        pimpl->pending_project_creation=false;
        pimpl->new_project_target=false;
        pimpl->new_project_created=false;
        pimpl->open_project_target.clear();
        pimpl->close_project_requested=false;
        pimpl->launcher_return_queued=false;
        pimpl->exit_stamps.clear();
        pimpl->exit_request.reset();
        pimpl->exit_confirmation=false;
        pimpl->exit_choice=Pimpl::ExitChoice::None;
        pimpl->reset_realm_ui();
        pimpl->pending_realm_save_all=false;
        pimpl->pending_realm_close.reset();
        pimpl->pending_realm_save.reset();
        pimpl->pending_realm_open.reset();
        pimpl->pending_realm_activation.reset();
        pimpl->pending_realm_new.reset();
        // Expire old dialog results and queued work before later teardown.
        if (pimpl->editor_context) {
            pimpl->editor_context->end_realm_edit_scope();
            pimpl->editor_context->clear_realm_selection();
        }
        if (pimpl->panel_manager) {
            if (auto* panel = dynamic_cast<WorldTreePanel*>(pimpl->panel_manager->get_panel("World Tree Panel")))
                panel->reset_realm_interaction();
            if (auto* panel = dynamic_cast<ScryingMirrorPanel*>(pimpl->panel_manager->get_panel("Scrying Mirror Panel")))
                panel->reset_realm_interaction();
        }
        if (pimpl->realm_designer) pimpl->realm_designer->reset_realm_interaction();
        if (pimpl->realm_portal) pimpl->realm_portal->reset_realm_interaction();
        // Explicit exit is called while Engine services are alive. Remove
        // all state-owned subscribers before a future state can dispatch.
        if (auto* ctx=pimpl->editor_context.get()) {
            if (auto* events=ctx->event_manager) {
                events->unsubscribe(EventCategory::Editor,this);
                if (pimpl->panel_manager) {
                    for (const auto* name:{"World Tree Panel","Scrying Mirror Panel",
                                          "Realm Designer Panel","Realm Portal Panel"})
                        if (auto* panel=pimpl->panel_manager->get_panel(name))
                            events->unsubscribe(EventCategory::Editor,panel);
                }
            }
            if (auto* spatial=dynamic_cast<IRenderer3D*>(ctx->renderer))
                spatial->set_active_camera(nullptr);
        }
        if (pimpl->realm_designer) pimpl->realm_designer->release_render_target();
        if (pimpl->realm_portal) pimpl->realm_portal->release_render_target();
        pimpl->layout_action=Pimpl::LayoutAction::None;
        pimpl->layout_pending=true;
        pimpl->export_session_ready=false;
        pimpl->pending_export.reset();
        pimpl->show_export_window=false;
        pimpl->pending_draft.reset();
        pimpl->show_draft_window=false;
        std::cout << "Exiting EditorState..." << std::endl;
        pimpl->realm_designer = nullptr;
        pimpl->realm_portal = nullptr;
    }




    /* --- PREVIOUS IMPLEMENTATION ---
    void EditorState::update(float delta_time ) {
        
        // Reset the input lock at the start of every frame.
        pimpl->editor_context->is_editing_property = false;

        // Update animation timer
        pimpl->total_time += delta_time;

         if (pimpl->editor_context->data_mode == EditorDataMode::Yaml) {
        if (pimpl->editor_context->realm_is_dirty) {
            Scene* preview_scene = pimpl->editor_context->preview_scene.get();
            auto& realm_archetypes = pimpl->editor_context->editor_realm_manager->get_realm();
            
            preview_scene->clear_all_entities();
            
            if (!realm_archetypes.empty()) {
                ArchetypeInstantiator::instantiate_realm(realm_archetypes, preview_scene, *pimpl->editor_context->init_context);
            }
            
            // Clear the flag so this only runs when needed
            pimpl->editor_context->realm_is_dirty = false;
        }
    }
        pimpl->handle_first_frame_setup();
        pimpl->process_input();


        if (pimpl->editor_context->data_mode == EditorDataMode::Yaml) {
            if (pimpl->editor_context->preview_scene) {
                pimpl->editor_context->preview_scene->maintain();
                if (pimpl->editor_context->init_context->engine_mode == EngineMode::Game) {
                    pimpl->editor_context->preview_scene->update(delta_time);
                }
            }
            
        } 
        if (pimpl->editor_context->active_scene) {
            pimpl->editor_context->active_scene->maintain();
        }


        if (pimpl->camera) {
            pimpl->camera->on_update(delta_time);
        }


        IFont* active_font = pimpl->editor_context->font_manager ? pimpl->editor_context->font_manager->get_active_font() : nullptr;
        ImFont* pushed_font = active_font ? active_font->get_imgui_font_ptr() : nullptr;
        if (pushed_font) ImGui::PushFont(pushed_font);

        if (pimpl->editor_context->init_context->engine->is_running()) {
            ImGuizmo::BeginFrame();
        }  
        pimpl->begin_dockspace();
        pimpl->draw_debug_window();
        
        pimpl->update_menu_bar_and_panels(); 
        if (pimpl->editor_context && pimpl->editor_context->gui) {
            pimpl->editor_context->gui->display_dialogs();
        }
        pimpl->end_dockspace();   
        
        // Pop the font immediately after to balance the stack.
        if (pushed_font) ImGui::PopFont();
        
        // Process any commands that were deferred during this frame.
        // a. Process the single, central command queue. This will queue up all events.
        if (!pimpl->editor_context->deferred_commands.empty()) {
            for (const auto& command : pimpl->editor_context->deferred_commands) {
                command();
            }
            pimpl->editor_context->clear_deferred_commands();
        }
        // Now that all updates for this frame are done, we process
        // all the events that were queued up. This ensures all systems are in a
        // consistent state before rendering begins.
        if (pimpl->editor_context->event_manager) {
            pimpl->editor_context->event_manager->process_queue();
        }
    }

    */

    // --- TEST CODE ---

    void EditorState::update(float delta_time) {
        if (pimpl->session_exited || !pimpl->editor_context) return;
        // If still alive on the next frame, the Engine rejected the queued
        // return. Never silently retry a previously authorized discard.
        if (pimpl->launcher_return_queued) {
            pimpl->launcher_return_queued=false;
            pimpl->close_project_requested=false;
            pimpl->exit_confirmation=false;
            pimpl->exit_choice=Pimpl::ExitChoice::None;
            pimpl->exit_stamps.clear();
            pimpl->exit_status=pimpl->new_project_target
                ?"New Project created but opening interrupted; current project and new files retained. Use Open Project to retry."
                :pimpl->open_project_target.empty()
                ?"Close Project interrupted; review and retry."
                :"Open Project interrupted; current project retained. Review and retry.";
            pimpl->open_project_target.clear();
            pimpl->new_project_target=false;pimpl->new_project_created=false;
            pimpl->realm_open_status=pimpl->exit_status;
            pimpl->show_realm_status=true;
        }
        // ====================================================================
        // 1. BEGINNING-OF-FRAME SETUP
        // ====================================================================
        pimpl->editor_context->is_editing_property = false;
        pimpl->total_time += delta_time;
        pimpl->handle_first_frame_setup();
        pimpl->process_input();
        if (pimpl->camera) {
            pimpl->camera->on_update(delta_time);
        }

        // ====================================================================
        // 2. MAIN UI UPDATE PHASE
        // ====================================================================
        // This is where all ImGui widgets are drawn. Panels will call 
        // context->add_deferred_command() to queue up their actions.
        
        // Push Font
        IFont* active_font = pimpl->editor_context->font_manager->get_active_font();
        if (active_font && active_font->get_imgui_font_ptr()) {
            ImGui::PushFont(active_font->get_imgui_font_ptr());
        }
        
        // Begin Dockspace & Gizmos
        if (pimpl->editor_context->init_context->engine->is_running()) {
            ImGuizmo::BeginFrame();
        }
        pimpl->begin_dockspace();
        
        // Update Panels (This populates the deferred_commands queue)
        pimpl->update_menu_bar_and_panels(); 
        if (pimpl->editor_context && pimpl->editor_context->gui) {
            pimpl->editor_context->gui->display_dialogs();
        }
        
        // End Dockspace & Pop Font
        pimpl->end_dockspace();
        if (active_font && active_font->get_imgui_font_ptr()) {
            ImGui::PopFont();
        }

        // ====================================================================
        // 3. END-OF-FRAME STATE SYNCHRONIZATION (The "Master Playlist")
        // ====================================================================
        
        // a. Process the single, central command queue. This queues up all events.
        if (!pimpl->editor_context->is_deferred_commands_empty()) {
            // Detach this frame's commands. Callbacks may enqueue more work and
            // reallocate the live vector; new work belongs to the next frame.
            auto pending = std::move(pimpl->editor_context->deferred_commands);
            pimpl->editor_context->clear_deferred_commands();
            for (const auto& command : pending) command();
        }

        // b. Process the event queue. Listeners clear their pointers here, BEFORE demolition.
        if (pimpl->editor_context->event_manager) {
            while (!pimpl->editor_context->event_manager->is_queue_empty()) {
                pimpl->editor_context->event_manager->process_queue();
            }    
        }

        // c. Now that pointers are safe, run scene maintenance to delete purged entities.
        if (pimpl->editor_context->preview_realm) {
            pimpl->editor_context->preview_realm->maintain();
        }

        // d. Rebuild the scene if the archetype data was changed. It's now safe.
        if (pimpl->editor_context->realm_is_dirty) {
            // Rebuild the live preview and restore the YAML-selected main
            // camera together, before the Portal's render pass starts.
            pimpl->editor_context->editor_realm_manager->sync_preview_realm();
            pimpl->editor_context->realm_is_dirty = false;
        }

        // Explicit export runs on the renderer thread after queued edits/events
        // and preview synchronization. Never serialize the live preview.
        pimpl->process_runtime_export();
        // Drafts capture current authored data, including this frame's edits.
        pimpl->process_authored_draft();
        pimpl->process_realm_save();
        // Existing publication requests belong to the outgoing document.
        pimpl->process_realm_open();
        pimpl->process_workspace_save();
        pimpl->process_project_open();
        pimpl->process_exit_request();
        pimpl->refresh_window_title();

        // e. Update the scene's scripts (if in game mode).
        if (pimpl->editor_context->preview_realm) {
            if (pimpl->editor_context->init_context->engine_mode == EngineMode::Game) {
                pimpl->editor_context->preview_realm->update(delta_time);
            }
        }
    }

    // --- END TEST CODE ---



    void EditorState::render(IRenderer* renderer_param) {
        if (pimpl->session_exited || !pimpl->editor_context) return;
        // Resolve once at the frame boundary, not for each Entity or Element.
        auto* spatial_renderer = dynamic_cast<IRenderer3D*>(renderer_param);
        if (spatial_renderer) {
            // 1. CRITICAL: Clear BOTH the color and depth buffers for the new frame.
            renderer_param->clear(); 

            if (pimpl->realm_designer) {
                pimpl->realm_designer->on_render();
            }

            if (pimpl->realm_portal) {
                pimpl->realm_portal->on_render();
            }

            
            // 3. Clear ONLY the depth buffer again before drawing the UI.
            // This is a common technique to make sure the UI always draws on top of the 3D scene.
            
            spatial_renderer->clear_depth_buffer(); 
            if (pimpl->editor_context->gui) {
                pimpl->editor_context->gui->render();
                pimpl->render_menu_bar_and_panels();
                pimpl->editor_context->gui->update_and_render_platform_windows();
                
            }
        }
    }






    void EditorState::on_event(IEvent& event) {
        if (pimpl->session_exited || !pimpl->editor_context) return;

        // Check if the event is the one we care about
        if (event.get_event_type() == EventType::BeforeEntityPurged) {
            // Cast the event to access its data
            BeforeEntityPurgedEvent& e = static_cast<BeforeEntityPurgedEvent&>(event);
            Entity* purged_entity = e.entity;

            // --- THE CRASH FIX ---
            // Check our context's pointers and nullify them if they match the purged entity.
            if (pimpl->editor_context->selected_entity == purged_entity) {
                pimpl->editor_context->selected_entity = nullptr;
            }

            if (pimpl->editor_context->main_camera && pimpl->editor_context->main_camera->get_owner() == purged_entity) {
                pimpl->editor_context->main_camera = nullptr;
            }

            // We can also check the renderer's active camera pointer, as that seems to be
            // a separate pointer causing the crash in your screenshot.
            if (auto* spatial_renderer = dynamic_cast<IRenderer3D*>(pimpl->editor_context->renderer)) {
                Camera* active_cam = dynamic_cast<Camera*>(
                    spatial_renderer->get_active_camera());
                if (!active_cam) { return; }
                if (active_cam && active_cam->get_owner() == purged_entity) {
                    spatial_renderer->set_active_camera(nullptr);
                }
            }
        }
        if (event.get_event_type() == EventType::BeforeElementPurged) {
            auto& e = static_cast<BeforeElementPurgedEvent&>(event);

            std::cout << "[EditorState] BeforeElementPurgedEvent: Received..." << std::endl;
            // If the element being purged is the currently selected one,
            // clear the selection in the context to prevent a dangling pointer.
            if (pimpl->editor_context->selected_element_id == e.element_id) {
                std::cout << "[EditorState] BeforeElementPurgedEvent: Processing..." << std::endl;
                pimpl->editor_context->selected_element = nullptr;
                pimpl->editor_context->selected_element_id = SimpleGuid::invalid();
                std::cout << "[EditorState] BeforeElementPurgedEvent: Completed..." << std::endl;
            }
        
        }
    }







    void EditorState::Pimpl::handle_first_frame_setup() {
        if (!is_first_frame) {
            return; // Only run this once
        }
        
        std::cout << "EditorState - Performing first-frame UI setup." << std::endl;
    
        
        is_first_frame = false;
    }



    void EditorState::Pimpl::begin_dockspace() {
         // Add this before any docking operations
        if (GImGui->CurrentWindow && 
            GImGui->CurrentWindow->DockNode && 
            GImGui->CurrentWindow->DockNode->HostWindow) {
            GImGui->CurrentWindow->DockNode->LocalFlags |= 
            ImGuiDockNodeFlags_NoDockingOverOther;
        }
        const ImGuiIO& io = ImGui::GetIO();
        ImVec2 display_size = io.DisplaySize;

        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(display_size);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        // Push the transparent color right before beginning the window.
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

        ImGuiWindowFlags flags = ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking;
        flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
        flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;
        flags |= ImGuiWindowFlags_NoBackground;

        
       

        ImGui::Begin("Salix Editor Dockspace", nullptr, flags);
        
    }


    void EditorState::Pimpl::show_panel(const std::string& name) {
        if (!panel_manager) return;
        IPanel* panel = nullptr;
        if (name == "Realm Designer") panel = realm_designer;
        else if (name == "Realm Portal") panel = realm_portal;
        else panel = panel_manager->get_panel(name);
        if (!panel) return;
        panel->set_visibility(true);
        if (name == "Theme Editor Panel") show_theme_editor = true;
        if (name == "Project Settings Panel") show_project_settings = true;
    }

    void EditorState::Pimpl::choose_projection(bool orthographic) {
        if (!editor_context || !editor_context->editor_camera) return;
        if (orthographic) editor_context->editor_camera->set_planar_authoring_mode(true);
        editor_context->editor_camera->set_projection_mode(orthographic ? ProjectionMode::Orthographic : ProjectionMode::Perspective);
    }

    void EditorState::Pimpl::request_runtime_export(const std::string& filename) {
        if (!export_session_ready) {
            export_status="Export rejected: no active Editor export session.";
            return;
        }
        if (pending_export) return;
        pending_export=filename;
        export_status="Export requested.";
    }

    void EditorState::Pimpl::request_realm_save(const std::filesystem::path& destination) {
        if (project_save_active) return;
        if (!export_session_ready || !realm_workspace) {
            realm_save_status="Save rejected: no active bound Realm workspace";
            return;
        }
        if (pending_realm_save || pending_realm_save_all) return;
        pending_realm_save=destination;
        realm_save_status="Save requested.";
    }

    void EditorState::Pimpl::request_realm_save_all() {
        if (project_save_active) return;
        if (!export_session_ready || !realm_workspace) {
            realm_save_status="Save rejected: no active bound Realm workspace";return;
        }
        if (pending_realm_save || pending_realm_save_all) return;
        pending_realm_save_all=true;
        realm_save_status="Save All requested.";
    }

    void EditorState::Pimpl::request_project_save() {
        if (!realm_ui_ready() || session_dialog_open() || project_descriptor_bytes.empty()) return;
        project_save_active=true;
        project_save_destinations.clear();
        realm_open_status.clear();
        realm_save_status="Save Project requested.";
        show_realm_status=true;
        next_project_save_destination();
    }

    void EditorState::Pimpl::next_project_save_destination() {
        // Use the same Save As form for every unnamed document, including
        // inactive ones. Collect destinations before any file publication.
        for (const auto* doc:realm_workspace->documents()) {
            if (doc->has_saved_source() || project_save_destinations.count(doc->id())) continue;
            form_document=doc->id();
            form_close_after_save=false;
            realm_form_input.fill('\0');
            form_error.clear();
            realm_form=RealmForm::SaveAs;
            return;
        }
        realm_form=RealmForm::None;
        pending_realm_save_all=true;
    }

    void EditorState::Pimpl::cancel_realm_form() {
        realm_form=RealmForm::None;
        if (project_save_active) {
            project_save_active=false;
            project_save_destinations.clear();
            pending_realm_save_all=false;
            realm_save_status="Save Project incomplete: Save As cancelled; no files saved.";
            show_realm_status=true;
        }
    }

    void EditorState::Pimpl::process_realm_save() {
        if (!pending_realm_save && !pending_realm_save_all) return;
        const bool all=pending_realm_save_all;
        const bool project=project_save_active;
        auto destinations=std::move(project_save_destinations);
        project_save_destinations.clear();
        project_save_active=false;
        const auto close_after=save_close_target;
        save_close_target.reset();
        auto destination=pending_realm_save ? std::move(*pending_realm_save) : std::filesystem::path{};
        pending_realm_save.reset();
        pending_realm_save_all=false;
        auto* ctx=editor_context.get();
        try {
            if (!export_session_ready || !realm_workspace || !ctx ||
                !ctx->editor_realm_manager || !ctx->event_manager ||
                ctx->data_mode!=EditorDataMode::Yaml)
                throw std::runtime_error("no active bound Realm workspace");
            if (!ctx->deferred_commands.empty() || !ctx->sync_queue.empty() ||
                !ctx->event_manager->is_queue_empty() || ctx->realm_is_dirty ||
                ctx->is_editing_property || ImGui::IsAnyItemActive() ||
                ImGui::GetDragDropPayload() || ImGuizmo::IsUsing() ||
                ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel))
                throw std::runtime_error("pending edits or active interaction; finish work and retry");
            if (close_after && realm_workspace->active_document()->id()!=*close_after)
                throw std::runtime_error("close-after-save document changed");
            if (all) {
                if (project) {
                    if (session_dialog_open() || !std::filesystem::equivalent(g_project_root_path,export_project_root))
                        throw std::runtime_error("project identity or active dialog changed");
                    // A stale collection is never silently treated as a
                    // complete project save. No implicit filenames.
                    for (const auto* doc:realm_workspace->documents())
                        if (!doc->has_saved_source() && !destinations.count(doc->id()))
                            throw std::runtime_error("unnamed Realm requires Save As; retry Save Project");
                }
                auto reports=realm_workspace->save_all(destinations);
                std::size_t saved=0, unchanged=0, failed=0;
                std::string details;
                for (const auto& report:reports) {
                    if (report.outcome==RealmSaveOutcome::Saved) ++saved;
                    else if (report.outcome==RealmSaveOutcome::Unchanged) ++unchanged;
                    else {++failed;details+="\nRealm #"+std::to_string(report.id)+": "+report.error;}
                    if (!report.warning.empty()) details+="\nRealm #"+std::to_string(report.id)+": "+report.warning;
                }
                workspace_switched=true;
                // The active document may have received its first source
                // through the bulk worker, without changing the preview.
                if (project) export_source=realm_workspace->active_document()->source_path();
                const auto summary=std::to_string(saved)+" saved, "+
                    std::to_string(unchanged)+" unchanged, "+std::to_string(failed)+" failed."+details;
                if (!project) {
                    realm_save_status="Save All: "+summary;
                    return;
                }
                if (failed) {
                    realm_save_status="Save Project incomplete: configuration not saved; Realms: "+summary;
                    return;
                }
                std::string error,warning;
                if (!save_project_descriptor(project_descriptor_file,ctx->project_config,
                        project_descriptor_bytes,error,warning))
                    realm_save_status="Save Project incomplete: configuration rejected: "+error+"\nRealms: "+summary;
                else
                    realm_save_status="Project saved: configuration verified; Realms: "+summary;
                if (!warning.empty()) realm_save_status+="\nWarning: "+warning;
                return;
            }
            if (destination.empty() && !realm_workspace->active_document()->has_saved_source())
                throw std::runtime_error("new Realm requires Save As");
            // Prepare the new export path and status before publication.
            auto next_source=destination.empty() ? realm_workspace->active_document()->source_path() :
                std::filesystem::canonical(destination.parent_path())/destination.filename();
            std::string success="Saved Realm: "+next_source.string();
            std::string error,warning;
            if (!realm_workspace->save_active(destination,error,warning))
                throw std::runtime_error(error);
            export_source.swap(next_source);
            workspace_switched=true;
            realm_save_status.swap(success);
            if (!warning.empty()) realm_save_status+="\nWarning: "+warning;
            if (close_after) request_realm_close(*close_after,false);
        } catch (const std::exception& e) {
            realm_save_status=std::string(project?"Save Project incomplete: ":"Save rejected: ")+e.what();
        }
    }

    void EditorState::Pimpl::request_realm_open(const std::filesystem::path& source) {
        if (project_save_active) return;
        if (!export_session_ready || !realm_workspace) {
            realm_open_status="Open rejected: no active bound Realm workspace";
            return;
        }
        if (pending_realm_open || pending_realm_activation || pending_realm_new || pending_realm_close) return;
        pending_realm_open=source;
        realm_open_status="Open requested.";
    }

    void EditorState::Pimpl::request_realm_activation(std::uint64_t id) {
        if (project_save_active) return;
        if (!export_session_ready || !realm_workspace) {
            realm_open_status="Open rejected: no active bound Realm workspace";
            return;
        }
        if (pending_realm_open || pending_realm_activation || pending_realm_new || pending_realm_close) return;
        pending_realm_activation=id;
        realm_open_status="Activation requested.";
    }

    void EditorState::Pimpl::request_realm_new(const std::string& name) {
        if (project_save_active) return;
        if (!export_session_ready || !realm_workspace) {
            realm_open_status="New rejected: no active bound Realm workspace";
            return;
        }
        if (pending_realm_open || pending_realm_activation || pending_realm_new || pending_realm_close) return;
        pending_realm_new=name;
        realm_open_status="New Realm requested.";
    }

    void EditorState::Pimpl::request_realm_close(std::uint64_t id,bool discard) {
        if (project_save_active) return;
        if (!export_session_ready || !realm_workspace) {
            realm_open_status="Close rejected: no active bound Realm workspace";return;
        }
        if (pending_realm_open || pending_realm_activation || pending_realm_new || pending_realm_close) return;
        pending_realm_close=CloseRequest{id,discard};
        realm_open_status="Close requested.";
    }

    std::unique_ptr<Realm> EditorState::Pimpl::stage_realm_preview(
            const EditorRealmDocument& doc,Camera*& next_camera) {
        next_camera=nullptr;
        auto next_preview=std::make_unique<Realm>(doc.name().empty()?"Preview":doc.name());
        next_preview->set_context(*editor_context->init_context);
        ArchetypeInstantiator::instantiate_realm(doc.manager().get_realm(),
            next_preview.get(),*editor_context->init_context);
        SimpleGuid selected=SimpleGuid::invalid();
        for (const auto& entity:doc.manager().get_realm()) {
            for (const auto& element:entity.elements) {
                if (element.type_name!="Camera") continue;
                const auto active=element.data["active"];
                if (active && active.as<bool>(false)) {
                    selected=entity.id;break;
                }
            }
            if (selected.is_valid()) break;
        }
        next_preview->set_active_camera_entity(selected);
        if (selected.is_valid()) {
            if (auto* entity=next_preview->get_entity_by_id(selected))
                next_camera=entity->get_element<Camera>();
        }
        return next_preview;
    }

    void EditorState::Pimpl::process_realm_open() {
        if (!pending_realm_open && !pending_realm_activation && !pending_realm_new && !pending_realm_close) return;
        auto source=std::move(pending_realm_open);
        auto activation=pending_realm_activation;
        auto new_name=std::move(pending_realm_new);
        auto close=pending_realm_close;
        pending_realm_close.reset();
        pending_realm_open.reset();
        pending_realm_activation.reset();
        pending_realm_new.reset();
        auto* ctx=editor_context.get();
        try {
            if (!export_session_ready || !realm_workspace || !ctx ||
                !ctx->preview_realm || !ctx->event_manager || !ctx->init_context ||
                !ctx->editor_realm_manager || ctx->data_mode!=EditorDataMode::Yaml)
                throw std::runtime_error("no active bound Realm workspace");
            if (!ctx->deferred_commands.empty() || !ctx->sync_queue.empty() ||
                !ctx->event_manager->is_queue_empty() || ctx->realm_is_dirty ||
                ctx->is_editing_property || ImGui::IsAnyItemActive() ||
                ImGui::GetDragDropPayload() || ImGuizmo::IsUsing() ||
                ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel))
                throw std::runtime_error("pending edits or active interaction; finish work and retry");
            if (!std::filesystem::equivalent(g_project_root_path,export_project_root))
                throw std::runtime_error("project asset root changed");
            auto* spatial=dynamic_cast<IRenderer3D*>(ctx->renderer);
            if (!spatial || !camera)
                throw std::runtime_error("missing Editor renderer or camera");
            // Resolve panel borrows before staging/committing the switch.
            auto* tree=panel_manager ? dynamic_cast<WorldTreePanel*>(panel_manager->get_panel("World Tree Panel")) : nullptr;
            auto* mirror=panel_manager ? dynamic_cast<ScryingMirrorPanel*>(panel_manager->get_panel("Scrying Mirror Panel")) : nullptr;

            // This first live-binding gate intentionally only stages the
            // reviewed built-in components. Arbitrary registered lifecycle
            // callbacks are not a transactional preview contract yet.
            auto reserve_ids=[](const EditorRealmManager& manager) {
                std::uint64_t high=0;
                for (const auto& entity : manager.get_realm()) {
                    if (entity.id.get_value()>high) high=entity.id.get_value();
                    for (const auto& element : entity.elements) {
                        if (element.type_name!="Transform" && element.type_name!="BoxCollider" &&
                            element.type_name!="Camera" && element.type_name!="Sprite2D")
                            throw std::runtime_error("live switching currently requires built-in preview Elements");
                        if (element.id.get_value()>high) high=element.id.get_value();
                    }
                }
                // Leave room for generated default components and future edits.
                if (high>(std::numeric_limits<std::uint64_t>::max)()-1000000)
                    throw std::runtime_error("authored ID exceeds live preview allocation range");
                return high;
            };
            std::unique_ptr<Realm> next_preview;
            std::filesystem::path next_source;
            Camera* next_camera=nullptr;
            std::string success;
            std::string error;
            auto prepare=[&](const EditorRealmDocument& doc) {
                const auto old_high=reserve_ids(*ctx->editor_realm_manager);
                const auto next_high=reserve_ids(doc.manager());
                SimpleGuid::update_next_id((std::max)(old_high,next_high));
                next_source=doc.source_path();
                success=close ? "Closed Realm; activated: "+doc.name() :
                    new_name ? "Created Realm: "+doc.name() :
                    (doc.has_saved_source() ? "Opened Realm: "+next_source.string() :
                        "Opened unsaved Realm: "+doc.name());
                next_preview=stage_realm_preview(doc,next_camera);
                // Last fallible preparation step; old activation remains live
                // if parsing or preview preparation throws.
                ctx->begin_realm_edit_scope();
            };
            if (close && close->consent_stamp) {
                const auto* current=realm_workspace->active_document();
                if (!current || current->id()!=close->id ||
                    current->authored_edit_stamp()!=*close->consent_stamp)
                    throw std::runtime_error("authored edits changed since discard confirmation; review again");
            }
            const bool opened=close ?
                realm_workspace->close_bound(close->id,close->discard,*ctx,prepare,error) :
                (new_name ? realm_workspace->create_new_bound(*new_name,*ctx,prepare,error) :
                    (activation ? realm_workspace->activate_bound(*activation,*ctx,prepare,error) :
                        realm_workspace->open_bound(*source,*ctx,prepare,error)));
            if (!opened) throw std::runtime_error(error);
            if (!next_preview) {
                realm_open_status=close ? "Closed Realm." : "Realm already active.";
                return;
            }

            // Ownership has moved, but old preview is still alive. Clear
            // every known borrowed pointer before releasing its entities.
            spatial->set_active_camera(camera.get());
            ctx->clear_realm_selection();
            if (tree) tree->reset_realm_interaction();
            if (mirror) mirror->reset_realm_interaction();
            if (realm_designer) realm_designer->reset_realm_interaction();
            if (realm_portal) realm_portal->reset_realm_interaction();
            ctx->active_realm=nullptr;
            ctx->preview_realm=std::move(next_preview);
            ctx->active_realm=ctx->preview_realm.get();
            ctx->main_camera=next_camera;
            ctx->realm_is_dirty=false;
            export_source.swap(next_source);
            workspace_switched=true;
            // Do not carry an outgoing document's publication form into
            // the next activation.
            show_export_window=false;
            show_draft_window=false;
            realm_form=RealmForm::None;
            realm_open_status.swap(success);
        } catch (const std::exception& e) {
            realm_open_status=std::string(close ? "Close rejected: " : (new_name ? "New rejected: " : "Open rejected: "))+e.what();
        }
    }

    void EditorState::Pimpl::process_runtime_export() {
        if (!pending_export) return;
        auto filename=std::move(*pending_export);
        pending_export.reset();
        try {
            if (!export_session_ready || !editor_context || !editor_context->renderer ||
                !editor_context->editor_realm_manager ||
                editor_context->data_mode!=EditorDataMode::Yaml)
                throw std::runtime_error("no active authored Editor session");
            if (export_settings.intent!=ProjectRenderingIntent::Planar2D || !export_settings.is_valid())
                throw std::runtime_error("explicit valid Planar2D project required");
            // realm_is_dirty is a preview rebuild flag, not an unsaved-edit
            // indicator. Use the manager's snapshot check and reject queued
            // next-frame edits. This exports saved disk input only.
            if (!editor_context->deferred_commands.empty() ||
                !editor_context->sync_queue.empty() ||
                editor_context->editor_realm_manager->is_dirty() ||
                (workspace_switched && realm_workspace && realm_workspace->active_document()->is_dirty()))
                throw std::runtime_error("unsaved or pending edits; export requires a clean saved Realm");
            if (is_native_realm_file(export_source) &&
                (!realm_workspace || !realm_workspace->active_document()))
                throw std::runtime_error("native Realm export requires a verified workspace source");
            if (workspace_switched && realm_workspace && !realm_workspace->active_document()->source_matches_disk())
                throw std::runtime_error("saved source changed outside the active document");
            if (filename.empty() || filename.find_first_of("/\\\\:")!=std::string::npos ||
                filename.find('\0')!=std::string::npos)
                throw std::runtime_error("enter a filename only, not a path");
            const auto destination=export_project_root/"Assets"/"Realms"/filename;
            const auto result=publish_planar_realm_for_conversion(export_source.string(),
                export_project_root.string(),export_settings,*editor_context->renderer,destination.string());
            if (!result.published) {
                export_status="Export rejected: "+result.error;
                return;
            }
            export_status="Published: "+destination.string()+" ("+
                std::to_string(result.bytes_written)+" bytes)";
            if (!result.cleanup_warning.empty()) export_status+="\nWarning: "+result.cleanup_warning;
        } catch (const std::exception& e) {
            export_status=std::string("Export rejected: ")+e.what();
        }
    }

    void EditorState::Pimpl::draw_runtime_export_window() {
        if (!show_export_window) return;
        if (ImGui::Begin("Export Saved Realm to Runtime", &show_export_window,
                         ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted("Exports the saved authored file on disk, not the live preview.");
            ImGui::TextWrapped("Source: %s",export_source.string().c_str());
            ImGui::TextWrapped("Output directory: %s",(export_project_root/"Assets"/"Realms").string().c_str());
            ImGui::TextUnformatted("Create-only runtime JSON. Existing files are never replaced.");
            ImGui::TextUnformatted("Does not save edits, change the startup Realm or launch the game.");
            ImGui::InputText("New filename",export_filename.data(),export_filename.size());
            if (ImGui::Button("Export saved Realm"))
                request_runtime_export(export_filename.data());
            if (!export_status.empty()) ImGui::TextWrapped("%s",export_status.c_str());
        }
        ImGui::End();
    }

    void EditorState::Pimpl::request_authored_draft(const std::string& filename, const std::string& name) {
        if (!export_session_ready) {
            draft_status="Draft rejected: no active authored Editor session.";
            return;
        }
        if (pending_draft) return;
        pending_draft=DraftRequest{filename,name};
        draft_status="Draft requested.";
    }

    void EditorState::Pimpl::process_authored_draft() {
        if (!pending_draft) return;
        auto request=std::move(*pending_draft);
        pending_draft.reset();
        try {
            if (!export_session_ready || !editor_context || !editor_context->editor_realm_manager ||
                editor_context->data_mode!=EditorDataMode::Yaml)
                throw std::runtime_error("no active authored Editor session");
            // Dirty authored data is the purpose of this operation. Only work
            // still queued for a later frame prevents a consistent capture.
            if (!editor_context->deferred_commands.empty() || !editor_context->sync_queue.empty())
                throw std::runtime_error("pending edits; finish the queued work before saving a draft");
            if (request.filename.empty() || request.filename.find_first_of("/\\:")!=std::string::npos ||
                request.filename.find('\0')!=std::string::npos)
                throw std::runtime_error("enter a filename only, not a path");
            if (request.name.find_first_not_of(" \t\r\n")==std::string::npos ||
                request.name.find('\0')!=std::string::npos)
                throw std::runtime_error("enter a nonempty Realm name");
            const auto destination=export_project_root/"Assets"/"Realms"/request.filename;
            const auto result=publish_authored_realm_draft(
                editor_context->editor_realm_manager->get_realm(),request.name,
                export_project_root.string(),destination.string());
            if (!result.published) {
                draft_status="Draft rejected: "+result.error;
                return;
            }
            draft_status="Draft saved: "+destination.string()+" ("+
                std::to_string(result.bytes_written)+" bytes)";
            if (!result.cleanup_warning.empty()) draft_status+="\nWarning: "+result.cleanup_warning;
        } catch (const std::exception& e) {
            draft_status=std::string("Draft rejected: ")+e.what();
        }
    }

    void EditorState::Pimpl::draw_authored_draft_window() {
        if (!show_draft_window) return;
        if (ImGui::Begin("Save Realm as Draft", &show_draft_window, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::TextUnformatted("Save the current authored Realm, including unsaved edits.");
            ImGui::TextWrapped("Output directory: %s",(export_project_root/"Assets"/"Realms").string().c_str());
            ImGui::TextUnformatted("Create-only Realm (.yaml/.yml, .realmy/.rlmy or .realm/.rlm). Existing files are never replaced.");
            ImGui::TextUnformatted("Does not replace the source, reset dirty state or change the startup Realm.");
            ImGui::TextUnformatted("This is an authored draft, not a playable runtime export.");
            ImGui::InputText("New filename",draft_filename.data(),draft_filename.size());
            ImGui::InputText("Realm name",draft_name.data(),draft_name.size());
            if (ImGui::Button("Save draft"))
                request_authored_draft(draft_filename.data(),draft_name.data());
            if (!draft_status.empty()) ImGui::TextWrapped("%s",draft_status.c_str());
        }
        ImGui::End();
    }

    void EditorState::Pimpl::reset_realm_ui() {
        realm_form=RealmForm::None;
        form_document=0;
        form_stamp.clear();form_error.clear();
        realm_form_input.fill('\0');
        realm_open_files.clear();
        form_close_after_save=false;
        save_close_target.reset();
        project_save_active=false;
        project_save_destinations.clear();
        show_realm_status=false;
        show_preferences=false;
        preferences_status.clear();
    }

    bool EditorState::Pimpl::realm_ui_ready() const {
        return export_session_ready && realm_workspace && realm_workspace->active_document() &&
            realm_form==RealmForm::None && !project_save_active && !exit_confirmation && !close_project_requested &&
            !project_picker_lifetime && !pending_project_open && !pending_workspace_save &&
            !launcher_return_queued && !(exit_request && *exit_request) &&
            !pending_realm_open && !pending_realm_activation && !pending_realm_new &&
            !pending_realm_close && !pending_realm_save && !pending_realm_save_all;
    }

    void EditorState::Pimpl::begin_realm_form(RealmForm form,bool close_after) {
        if (!realm_ui_ready()) return;
        const auto* active=realm_workspace->active_document();
        form_document=active->id();
        form_error.clear();form_stamp.clear();
        form_close_after_save=close_after;
        realm_form_input.fill('\0');realm_open_files.clear();
        try {
            if (form==RealmForm::Close) form_stamp=active->authored_edit_stamp();
            if (form==RealmForm::New) {
                const std::string name="Untitled";
                std::copy(name.begin(),name.end(),realm_form_input.begin());
            } else if (form==RealmForm::Open) {
                // Bounded immediate-folder list; nested files may be typed.
                const auto root=std::filesystem::canonical(export_project_root);
                const auto directory=std::filesystem::canonical(root/"Assets"/"Realms");
                const auto relative=directory.lexically_relative(root);
                if (directory==root || relative.empty() || relative.has_root_path())
                    throw std::runtime_error("Realm folder is not contained in the project");
                for (const auto& part:relative)
                    if (part=="..") throw std::runtime_error("Realm folder is not contained in the project");
                std::size_t scanned=0;
                for (const auto& entry:std::filesystem::directory_iterator(directory)) {
                    if (++scanned>1000 || realm_open_files.size()>=100) break;
                    std::error_code ec;
                    if (!entry.is_regular_file(ec)) continue;
                    auto extension=entry.path().extension().string();
                    for (auto& ch:extension) if (ch>='A' && ch<='Z') ch+= 'a'-'A';
                    const auto kind=realm_file_kind(entry.path());
                    if (extension==".realm" || kind==RealmFileKind::InterchangeYaml ||
                        kind==RealmFileKind::NativeYaml || kind==RealmFileKind::NativeBinary)
                        realm_open_files.push_back(entry.path().filename().string());
                }
                std::sort(realm_open_files.begin(),realm_open_files.end());
            }
            realm_form=form;
        } catch (const std::exception& e) {
            realm_open_status=std::string("Realm operation rejected: ")+e.what();
            show_realm_status=true;
        }
    }

    bool EditorState::Pimpl::submit_realm_form(const std::string& value) {
        try {
            if (!realm_workspace || !realm_workspace->active_document())
                throw std::runtime_error("no active document");
            if (project_save_active) {
                bool found=false;
                for (const auto* doc:realm_workspace->documents())
                    if (doc->id()==form_document && !doc->has_saved_source()) found=true;
                if (!found || realm_form!=RealmForm::SaveAs)
                    throw std::runtime_error("project Save As document changed; cancel and retry");
            } else if (realm_workspace->active_document()->id()!=form_document)
                throw std::runtime_error("active document changed; cancel and retry");
            if (pending_realm_save || pending_realm_save_all || pending_realm_open ||
                pending_realm_new || pending_realm_activation || pending_realm_close)
                throw std::runtime_error("another Realm operation is pending");
            if (realm_form==RealmForm::New) {
                if (value.empty() || value.size()>255 || value.find_first_not_of(' ')==std::string::npos)
                    throw std::runtime_error("enter a nonblank Realm name (up to 255 bytes)");
                for (unsigned char ch:value)
                    if (ch<32 || ch==127) throw std::runtime_error("Realm name contains a control character");
                request_realm_new(value);
            } else if (realm_form==RealmForm::Open || realm_form==RealmForm::SaveAs) {
                if (value.empty() || value.find('\0')!=std::string::npos)
                    throw std::runtime_error("enter a filename under Assets/Realms");
                const std::filesystem::path relative(value);
                if (relative.has_root_path() || relative.empty() || relative.filename().empty())
                    throw std::runtime_error("enter a path relative to Assets/Realms");
                for (const auto& part:relative)
                    if (part=="." || part=="..") throw std::runtime_error("dot segments are not allowed");
                const auto target=export_project_root/"Assets"/"Realms"/relative;
                if (realm_form==RealmForm::Open) request_realm_open(target);
                else {
                    const auto kind=realm_file_kind(relative);
                    if (kind!=RealmFileKind::InterchangeYaml && kind!=RealmFileKind::NativeYaml &&
                         kind!=RealmFileKind::NativeBinary)
                        throw std::runtime_error("new authored files require .yaml/.yml or native .realmy/.rlmy/.realm/.rlm");
                    if (project_save_active) {
                        // Backend is authoritative for case aliases, containment,
                        // occupied files and all create-only restrictions.
                        if (std::filesystem::exists(target))
                            throw std::runtime_error("Save As destination already exists");
                        for (const auto& item:project_save_destinations)
                            if (item.second==target)
                                throw std::runtime_error("Save As destination already selected");
                        project_save_destinations.emplace(form_document,target);
                        next_project_save_destination();
                        return true;
                    }
                    request_realm_save(target);
                    if (form_close_after_save) save_close_target=form_document;
                }
            } else return false;
            realm_form=RealmForm::None;
            form_error.clear();
            show_realm_status=true;
            return true;
        } catch (const std::exception& e) {
            form_error=e.what();return false;
        }
    }

    void EditorState::Pimpl::ui_save_realm() {
        if (!realm_ui_ready()) return;
        if (!realm_workspace->active_document()->has_saved_source())
            begin_realm_form(RealmForm::SaveAs);
        else {request_realm_save({});show_realm_status=true;}
    }

    void EditorState::Pimpl::ui_close_realm() {
        if (!realm_ui_ready()) return;
        const auto* active=realm_workspace->active_document();
        if (realm_workspace->size()==1) {
            realm_open_status="Close rejected: last Realm; use File > Exit.";
            show_realm_status=true;return;
        }
        if (active->requires_close_confirmation()) begin_realm_form(RealmForm::Close);
        else {request_realm_close(active->id(),false);show_realm_status=true;}
    }

    void EditorState::Pimpl::choose_realm_close(bool save,bool discard) {
        if (realm_form!=RealmForm::Close) return;
        if (!save && !discard) {realm_form=RealmForm::None;return;}
        try {
            const auto* active=realm_workspace ? realm_workspace->active_document() : nullptr;
            if (!active || active->id()!=form_document)
                throw std::runtime_error("active document changed; cancel and retry");
            if (active->authored_edit_stamp()!=form_stamp) {
                form_stamp=active->authored_edit_stamp();
                throw std::runtime_error("authored edits changed; review and confirm again");
            }
            if (pending_realm_save || pending_realm_save_all || pending_realm_open ||
                pending_realm_new || pending_realm_activation || pending_realm_close)
                throw std::runtime_error("another Realm operation is pending");
            if (discard) {
                request_realm_close(form_document,true);
                if (pending_realm_close) pending_realm_close->consent_stamp=form_stamp;
                realm_form=RealmForm::None;
            } else if (!active->has_saved_source() || !active->source_matches_disk()) {
                realm_form=RealmForm::None;
                begin_realm_form(RealmForm::SaveAs,true);
            } else {
                request_realm_save({});
                save_close_target=form_document;
                realm_form=RealmForm::None;
            }
            show_realm_status=true;
        } catch (const std::exception& e) {form_error=e.what();}
    }

    void EditorState::Pimpl::draw_realm_form() {
        if (realm_form==RealmForm::None) return;
        const char* title="Realm operation##RealmWorkspaceForm";
        const auto* viewport=ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->GetCenter(),ImGuiCond_Appearing,ImVec2(.5f,.5f));
        const float width=(std::min)(540.f,viewport->WorkSize.x*.9f);
        ImGui::SetNextWindowSize(ImVec2(width,0),ImGuiCond_Always);
        ImGui::SetNextWindowSizeConstraints(ImVec2(width,0),ImVec2(width,viewport->WorkSize.y*.85f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(12,12));
        if (!ImGui::IsPopupOpen(title)) ImGui::OpenPopup(title);
        if (ImGui::BeginPopupModal(title,nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings)) {
            const auto form=realm_form;
            if (form==RealmForm::Close) {
                ImGui::TextWrapped("Save retained changes before closing the active Realm?");
                const auto* active=realm_workspace ? realm_workspace->active_document() : nullptr;
                if (active) ImGui::TextWrapped("Realm #%llu: %s",
                    static_cast<unsigned long long>(active->id()),active->name().c_str());
                if (ImGui::Button("Save and Close")) choose_realm_close(true,false);
                ImGui::SameLine();
                if (ImGui::Button("Discard and Close")) choose_realm_close(false,true);
            } else {
                ImGui::TextUnformatted(form==RealmForm::New ? "New Realm" :
                    form==RealmForm::Open ? "Open Realm" : "Save Realm As");
                if (project_save_active) {
                    for (const auto* doc:realm_workspace->documents())
                        if (doc->id()==form_document)
                            ImGui::TextWrapped("Save Project - Realm #%llu: %s",
                                static_cast<unsigned long long>(doc->id()),doc->name().c_str());
                    ImGui::TextWrapped("Choose a filename for each unnamed Realm. Cancel stops the project save.");
                }
                if (form!=RealmForm::New) {
                    ImGui::TextWrapped("Path relative to this project's Assets/Realms directory.");
                    if (form==RealmForm::SaveAs)
                        ImGui::TextWrapped("Create a new .realm/.rlm, .realmy/.rlmy or .yaml/.yml file. Existing files are never overwritten.");
                    if (form==RealmForm::Open && !realm_open_files.empty()) {
                        ImGui::BeginChild("##RealmFiles",ImVec2(0,120),true);
                        for (std::size_t i=0;i<realm_open_files.size();++i) {
                            const auto& file=realm_open_files[i];
                            ImGui::PushID(static_cast<int>(i));
                            if (ImGui::Selectable(file.c_str(),file==realm_form_input.data()) &&
                                file.size()<realm_form_input.size()) {
                                realm_form_input.fill('\0');
                                std::copy(file.begin(),file.end(),realm_form_input.begin());
                            }
                            ImGui::PopID();
                        }
                        ImGui::EndChild();
                    }
                }
                ImGui::SetNextItemWidth(-1);
                ImGui::InputText(form==RealmForm::New?"##RealmName":"##RealmPath",
                    realm_form_input.data(),form==RealmForm::New?256:realm_form_input.size());
                if (ImGui::Button(form==RealmForm::New?"Create":form==RealmForm::Open?"Open":"Save"))
                    submit_realm_form(realm_form_input.data());
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) cancel_realm_form();
            if (!form_error.empty()) ImGui::TextWrapped("%s",form_error.c_str());
            if (realm_form!=form) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
    }

    void EditorState::Pimpl::draw_realm_status() {
        if (!show_realm_status) return;
        ImGui::SetNextWindowSize(ImVec2(480,170),ImGuiCond_Appearing);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(10,10));
        if (ImGui::Begin("Realm Operations",&show_realm_status,
                ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoFocusOnAppearing)) {
            if (!realm_open_status.empty()) ImGui::TextWrapped("%s",realm_open_status.c_str());
            if (!realm_save_status.empty()) ImGui::TextWrapped("%s",realm_save_status.c_str());
            if (ImGui::Button("Dismiss")) show_realm_status=false;
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }

    void EditorState::Pimpl::refresh_window_title() {
        active_title_dirty=false;
        if (!editor_context || !editor_context->init_context ||
            !editor_context->init_context->window || !export_session_ready) return;
        auto* window=editor_context->init_context->window;
        try {
            auto project=editor_context->project_config.project_data.project_name;
            if (project.empty()) project=project_descriptor_file.stem().u8string();
            if (project.empty()) project="(Unnamed project)";
            std::string realm="(Realm unavailable)";
            if (const auto* doc=realm_workspace?realm_workspace->active_document():nullptr) {
                active_title_dirty=doc->is_dirty();
                if (doc->has_saved_source()) realm=doc->source_path().filename().u8string();
                else realm=(doc->name().empty()?std::string("Untitled"):doc->name())+" (unsaved)";
                if (active_title_dirty) realm+="*";
            }
            // Keep authored control characters out of the native caption.
            auto title=project+" - "+realm;
            for (auto& c:title) if (static_cast<unsigned char>(c)<32 || c==127) c=' ';
            window->set_contextual_title(title);
        } catch (const std::exception&) {
            // Presentation failure must not undo committed editor work.
            window->set_contextual_title({});
        }
    }

    void EditorState::Pimpl::draw_realm_selector() {
        if (!realm_workspace) return;
        const auto* active=realm_workspace->active_document();
        if (!active) return;
        if (ImGui::BeginMenu("Realms",realm_ui_ready())) {
            for (const auto* doc:realm_workspace->documents()) {
                // Use a stable session ID rather than a filename as widget ID.
                std::string label="["+std::to_string(doc->id())+"] "+
                    (doc->name().empty() ? "(unnamed)" : doc->name());
                if (doc->has_saved_source()) label+=" ("+doc->source_path().filename().string()+")";
                if (doc->is_dirty()) label+=" *";
                // Prevent authored ##/### text from changing the ImGui label ID.
                std::replace(label.begin(),label.end(),'#','_');
                if (ImGui::MenuItem(label.c_str(),nullptr,doc==active))
                    {request_realm_activation(doc->id());show_realm_status=true;}
            }
            ImGui::Separator();
            ImGui::TextUnformatted("* Unsaved changes");
            ImGui::EndMenu();
        }
        auto name=active->name().empty() ? std::string("(unnamed)") : active->name();
        if (name.size()>60) name=name.substr(0,57)+"...";
        const auto label="Active: "+name+(active_title_dirty?" *":"");
        ImGui::TextUnformatted(label.c_str());
    }

    bool EditorState::Pimpl::session_dialog_open() const {
        if (!editor_context || !editor_context->gui) return false;
        // These are the currently registered Editor file-dialog keys.
        for (const auto* key:{"SelectIconImage","SelectImageFile","SelectAudioFile",
                              "SelectSourceFile","SelectFile","EditorChooseExistingProject","EditorChooseNewProjectLocation"})
            if (editor_context->gui->is_dialog_open(key)) return true;
        return false;
    }

    bool EditorState::Pimpl::close_project_ready() const {
        return realm_ui_ready() && exit_request && editor_context &&
            editor_context->init_context &&
            dynamic_cast<Engine*>(editor_context->init_context->engine) &&
            editor_context->init_context->engine->is_running() &&
            !session_dialog_open();
    }

    void EditorState::Pimpl::show_open_project_picker(bool create) {
        if (!close_project_ready() || !editor_context->gui ||
            !editor_context->project_manager) return;
        auto& key=create?new_project_dialog_key:open_project_dialog_key;
        std::string title=create?"Create New Project":"Open Project";
        auto* dialog=editor_context->gui->create_dialog(key,title,DialogType::File,create);
        if (!dialog) {
            realm_open_status=title+" rejected: could not register file dialog.";
            show_realm_status=true;return;
        }
        dialog->set_filters(create?"Salix Project (*.salixproj){.salixproj}":"Project descriptors{.salixproj,.json}");
        auto directory=create?editor_context->project_manager->prepare_default_project_browse_directory():
            editor_context->project_manager->editor_project_browse_directory();
        if (!create && directory==".") {
            std::error_code ec;
            if (export_project_root.is_absolute() && std::filesystem::is_directory(export_project_root,ec) && !ec)
                directory=export_project_root.string();
            else directory=editor_context->project_manager->prepare_default_project_browse_directory();
        }
        dialog->set_default_path(directory);
        dialog->set_default_file_name("");
        project_picker_lifetime=std::make_shared<int>(0);
        const std::weak_ptr<int> lifetime=project_picker_lifetime;
        dialog->set_callback([this,lifetime,create](const Salix::FileDialogResult& result) {
            if (lifetime.expired()) return;
            project_picker_lifetime.reset();
            if (result.is_ok) {
                pending_project_creation=create;
                pending_project_open=result.file_path_name;
            }
        });
        editor_context->gui->show_dialog_by_key(key);
    }

    void EditorState::Pimpl::process_project_open() {
        // Escape may close the GUI registry without invoking a callback.
        if (editor_context && editor_context->gui &&
            (editor_context->gui->is_dialog_open(open_project_dialog_key) ||
             editor_context->gui->is_dialog_open(new_project_dialog_key))) return;
        project_picker_lifetime.reset();
        if (!pending_project_open) return;
        auto selected=std::move(*pending_project_open);
        const bool create=pending_project_creation;
        pending_project_creation=false;
        pending_project_open.reset();
        auto reject=[&](const std::string& reason) {
            realm_open_status=std::string(create?"New Project rejected: ":"Open Project rejected: ")+reason;
            show_realm_status=true;
        };
        if (!close_project_ready()) {reject("finish pending work and retry.");return;}
        if (!project_configuration_matches_snapshot(editor_context->project_config,project_descriptor_bytes)) {
            reject("Save Project to resolve configuration changes first.");return;
        }
        if (create) {
            try {
                namespace fs=std::filesystem;
                const fs::path file(selected);
                if(!file.is_absolute() || !file.has_filename()) {reject("choose an absolute new project filename.");return;}
                const auto root=fs::canonical(file.parent_path());
                const auto& collection=editor_context->project_manager->user_storage_paths().projects_directory;
                std::error_code ec;
                if(!collection.empty() && fs::equivalent(root,collection,ec) && !ec) {
                    reject("choose a dedicated empty project folder, not Projects itself.");return;
                }
                if(!fs::is_directory(root) || !fs::is_empty(root)) {
                    reject("choose an existing empty project folder; existing files will not be overwritten.");return;
                }
                const auto target=(root/file.filename()).string();
                // Read-only preflight. Starter writer revalidates after consent.
                request_close_project();
                if(close_project_requested) {
                    open_project_target=target;
                    new_project_target=true;
                }
            } catch(const std::exception& e) {reject(e.what());}
            return;
        }
        ProjectConfig config;std::filesystem::path realm;std::string error;
        if (!std::filesystem::path(selected).is_absolute() ||
            !read_editor_project_selection(selected,config,realm,error)) {
            reject(error.empty()?"select an absolute project descriptor.":error);return;
        }
        const auto target=std::filesystem::path(config.project_data.project_path)/config.project_data.project_file_name;
        std::error_code ec;
        if (std::filesystem::equivalent(target,project_descriptor_file,ec)) {
            reject("project is already open.");return;
        }
        request_close_project();
        if (close_project_requested) open_project_target=target.string();
    }

    void EditorState::Pimpl::request_close_project() {
        if (!close_project_ready()) return;
        open_project_target.clear();
        new_project_target=false;new_project_created=false;
        close_project_requested=true;
        exit_status.clear();
        exit_documents.clear();
        exit_stamps.clear();
    }

    void EditorState::Pimpl::request_exit() {
        if (exit_request) *exit_request=true;
    }

    void EditorState::Pimpl::draw_exit_confirmation() {
        if (!exit_confirmation) return;
        const char* title="Unsaved Realm work##ExitConfirmation";
        const auto* viewport=ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(viewport->GetCenter(),ImGuiCond_Appearing,ImVec2(.5f,.5f));
        const float width=(std::min)(560.f,viewport->WorkSize.x*.9f);
        ImGui::SetNextWindowSize(ImVec2(width,0),ImGuiCond_Always);
        ImGui::SetNextWindowSizeConstraints(ImVec2(width,0),ImVec2(width,viewport->WorkSize.y*.85f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(12,12));
        if (!ImGui::IsPopupOpen(title)) ImGui::OpenPopup(title);
        if (ImGui::BeginPopupModal(title,nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings)) {
            ImGui::TextWrapped("%s",new_project_target
                ?"Resolve the retained Realm documents before creating a new project."
                :!open_project_target.empty()
                ?"Resolve the retained Realm documents before opening another project."
                :close_project_requested
                ?"Resolve the retained Realm documents before returning to the Launcher."
                :"Resolve the retained Realm documents before exiting SalixGameStudio.");
            if (!open_project_target.empty()) ImGui::TextWrapped(new_project_target?"Create: %s":"Open: %s",open_project_target.c_str());
            ImGui::TextWrapped("%s",exit_documents.c_str());
            if (!exit_status.empty()) ImGui::TextWrapped("%s",exit_status.c_str());
            if (!realm_workspace) ImGui::BeginDisabled();
            if (ImGui::Button(new_project_target?"Save All and Create":!open_project_target.empty()?"Save All and Open":
                    close_project_requested?"Save All and Close":"Save All and Exit")) exit_choice=ExitChoice::Save;
            if (!realm_workspace) ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::Button(new_project_target?"Discard and Create":!open_project_target.empty()?"Discard and Open":
                    close_project_requested?"Discard and Close":"Discard and Exit")) exit_choice=ExitChoice::Discard;
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) exit_choice=ExitChoice::Cancel;
            if (exit_choice!=ExitChoice::None) ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
        }
        ImGui::PopStyleVar();
    }

    void EditorState::Pimpl::request_workspace_save() {
        if (!realm_ui_ready() || session_dialog_open()) return;
        pending_workspace_save=true;
        realm_open_status.clear();
        realm_save_status="Save Workspace requested.";
        show_realm_status=true;
    }

    void EditorState::Pimpl::process_workspace_save() {
        if (!pending_workspace_save) return;
        pending_workspace_save=false;
        auto* ctx=editor_context.get();
        try {
            // Session references only, after this frame's edits and switches.
            // Dirty authored work is allowed and is deliberately not saved.
            if (!realm_ui_ready() || !ctx || !ctx->event_manager ||
                ctx->data_mode!=EditorDataMode::Yaml || session_dialog_open() ||
                !ctx->deferred_commands.empty() || !ctx->sync_queue.empty() ||
                !ctx->event_manager->is_queue_empty() || ctx->realm_is_dirty ||
                ctx->is_editing_property || ImGui::IsAnyItemActive() ||
                ImGui::GetDragDropPayload() || ImGuizmo::IsUsing() ||
                ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel))
                throw std::runtime_error("finish pending edits or dialogs and retry");
            if (!std::filesystem::equivalent(g_project_root_path,export_project_root))
                throw std::runtime_error("project identity changed");
            std::string detail;
            if (!realm_workspace->write_session(project_workspace_file,detail))
                throw std::runtime_error(detail);
            realm_save_status="Workspace saved: saved Realm references and active selection only. "
                "Unsaved authored changes are not saved.";
            if (!detail.empty()) realm_save_status+="\nWarning: "+detail;
        } catch (const std::exception& e) {
            realm_save_status=std::string("Save Workspace rejected: ")+e.what();
        }
        show_realm_status=true;
        std::cout<<"[Editor Workspace] "<<realm_save_status<<'\n';
    }

    void EditorState::Pimpl::persist_realm_session() {
        if (!realm_workspace || !editor_context || !editor_context->project_manager ||
            !editor_context->project_manager->workspace_persistence_enabled()) return;
        // Best-effort Editor preference; successful Realm saves are not
        // rolled back or blocked by a preference publication failure.
        std::string detail;
        if (!realm_workspace->write_session(project_workspace_file,detail) || !detail.empty())
            std::cerr<<"[Editor Workspace] Save warning: "<<detail<<'\n';
    }

    void EditorState::Pimpl::process_exit_request() {
        if (!exit_request || launcher_return_queued ||
            (!*exit_request && !close_project_requested)) return;
        auto* ctx=editor_context.get();
        if (!ctx || !ctx->init_context || !ctx->init_context->engine) return;
        const auto choice=exit_choice;
        exit_choice=ExitChoice::None;
        if (choice==ExitChoice::Cancel) {
            *exit_request=false;exit_confirmation=false;
            exit_status=new_project_target?"New Project cancelled.":!open_project_target.empty()?"Open Project cancelled.":
                close_project_requested?"Close Project cancelled.":"Exit cancelled.";
            open_project_target.clear();
            new_project_target=false;new_project_created=false;
            close_project_requested=false;
            exit_stamps.clear();
            return;
        }
        if (exit_confirmation && choice==ExitChoice::None) return;
        // Do not authorize loss of unprocessed work, even on Discard.
        if (!ctx->event_manager || !ctx->deferred_commands.empty() || !ctx->sync_queue.empty() ||
            realm_form!=RealmForm::None || project_save_active || project_picker_lifetime || pending_project_open ||
            pending_export || pending_draft || pending_workspace_save || pending_realm_save || pending_realm_save_all ||
            pending_realm_open || pending_realm_activation || pending_realm_new || pending_realm_close ||
            !ctx->event_manager->is_queue_empty() || ctx->realm_is_dirty ||
            ctx->is_editing_property || ImGui::IsAnyItemActive() || ImGui::GetDragDropPayload() ||
            ImGuizmo::IsUsing() || session_dialog_open() ||
            ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel)) {
            exit_status=close_project_requested
                ?"Finish pending edits or dialogs before closing the project."
                :"Finish pending edits or dialogs before exiting.";
            return;
        }
        try {
            // Realm save/discard consent is not project configuration consent.
            // Recheck after queued edits and after any Realm confirmation.
            // Cancel the transition so the ordinary Save Project path is
            // available, including its explicit Save As collection and
            // exact descriptor conflict checks. Never implicitly discard config.
            if (!project_configuration_matches_snapshot(ctx->project_config,project_descriptor_bytes)) {
                exit_status="Project transition blocked: Save Project to resolve configuration changes first.";
                realm_open_status=exit_status;show_realm_status=true;
                *exit_request=false;exit_confirmation=false;close_project_requested=false;
                open_project_target.clear();new_project_target=false;new_project_created=false;
                exit_documents.clear();exit_stamps.clear();
                return;
            }
            if (!open_project_target.empty()) {
                ProjectConfig config;std::filesystem::path realm;std::string error;
                if (!new_project_target && !read_editor_project_selection(open_project_target,config,realm,error))
                    throw std::runtime_error("Selected project is no longer valid: "+error);
            }
            using Stamps=std::vector<std::pair<std::uint64_t,std::string>>;
            auto retained=[&](Stamps& stamps) {
                stamps.clear();
                std::string result;
                if (!realm_workspace) {
                    // Recovery loader may have normalized or dropped source
                    // fields. Never infer safe exit from its snapshot alone.
                    return std::string("Legacy/recovery Realm: saved state cannot be verified.");
                }
                for (const auto* doc:realm_workspace->documents()) {
                    if (!doc->requires_close_confirmation()) continue;
                    stamps.emplace_back(doc->id(),doc->authored_edit_stamp());
                    result+="Realm #"+std::to_string(doc->id())+": "+doc->name();
                    if (doc->has_saved_source()) result+=" ["+doc->source_path().string()+"]";
                    if (!doc->has_saved_source()) result+=" (requires Save As)";
                    else if (!doc->source_matches_disk()) result+=" (source changed or missing)";
                    else result+=" (unsaved edits)";
                    result+="\n";
                }
                return result;
            };
            Stamps stamps;
            auto current=retained(stamps);
            if (choice!=ExitChoice::None && (current!=exit_documents || stamps!=exit_stamps)) {
                exit_documents=std::move(current);
                exit_stamps=std::move(stamps);
                exit_confirmation=true;
                exit_status="Documents changed; review them again.";
                return;
            }
            if (choice==ExitChoice::Save) {
                if (!realm_workspace) throw std::runtime_error("verified Save All unavailable; cancel and save a draft");
                auto reports=realm_workspace->save_all();
                std::string failures;
                for (const auto& report:reports) {
                    if (report.outcome==RealmSaveOutcome::Failed)
                        failures+="Realm #"+std::to_string(report.id)+": "+report.error+"\n";
                    if (!report.warning.empty())
                        std::cerr<<"Save All exit cleanup warning for Realm #"<<report.id<<": "<<report.warning<<'\n';
                }
                workspace_switched=true;
                current=retained(stamps);
                if (!failures.empty() || !current.empty()) {
                    exit_documents=std::move(current);
                    exit_stamps=std::move(stamps);
                    exit_confirmation=true;
                    exit_status=std::string(close_project_requested?"Close Project blocked":"Exit blocked")+
                        "; successful saves retained. "+failures+
                        "Cancel to resolve remaining documents using Save As.";
                    return;
                }
            } else if (choice!=ExitChoice::Discard && !current.empty()) {
                exit_documents=std::move(current);
                exit_stamps=std::move(stamps);
                exit_confirmation=true;exit_status.clear();return;
            }
            if (close_project_requested) {
                auto* engine=dynamic_cast<Engine*>(ctx->init_context->engine);
                if (!realm_workspace || !engine)
                    throw std::runtime_error("verified project transition unavailable");
                // Author only after the retained Realm work is resolved.
                // A failed publication never detaches the current Editor.
                if(new_project_target) {
                    std::string error;
                    if(!create_authored_project(open_project_target,error))
                        throw std::runtime_error("New Project creation rejected: "+error);
                    new_project_created=true;
                    if(!error.empty()) std::cerr<<"[New Project] "<<error<<'\n';
                }
                // Keep the lease and all render resources live until the
                // Engine finishes presentation and calls on_exit.
                *exit_request=true;
                if (!engine->request_return_to_launcher(exit_request,open_project_target)) {
                    *exit_request=false;
                    close_project_requested=false;
                    exit_confirmation=false;
                    exit_status=new_project_target
                        ?"New Project created but opening rejected; current project and new files retained. Use Open Project to retry."
                        :open_project_target.empty()
                        ?"Close Project rejected by Engine; session retained."
                        :"Open Project rejected by Engine; session retained.";
                    open_project_target.clear();
                    new_project_target=false;new_project_created=false;
                    realm_open_status=exit_status;show_realm_status=true;
                    return;
                }
                launcher_return_queued=true;
                exit_confirmation=false;
                exit_status=new_project_target?"New Project created; opening authorized.":
                    open_project_target.empty()?"Close Project authorized.":"Open Project authorized.";
                return;
            }
            // Commit only at the frame boundary. No Editor object is
            // destroyed here; the Engine owns the ordinary shutdown path.
            persist_realm_session();
            exit_confirmation=false;exit_status="Exit authorized.";
            exit_request.reset();
            ctx->end_realm_edit_scope();
            ctx->init_context->engine->is_running(false);
        } catch (const std::exception& e) {
            if(new_project_target) {
                exit_status=std::string(new_project_created?
                    "New Project created; current project and new files retained: ":"New Project blocked; current project retained: ")+e.what();
                realm_open_status=exit_status;show_realm_status=true;
                if(exit_request) *exit_request=false;
                close_project_requested=false;exit_confirmation=false;
                open_project_target.clear();new_project_target=false;new_project_created=false;
                exit_stamps.clear();return;
            }
            exit_confirmation=true;
            if (close_project_requested && exit_request) *exit_request=false;
            exit_status=std::string(close_project_requested?"Close Project blocked: ":"Exit blocked: ")+e.what();
        }
    }

#ifdef SALIX_TESTS_ENABLED
    void EditorState::request_realm_open_for_testing(const std::string& source) { pimpl->request_realm_open(source); }
    void EditorState::request_realm_new_for_testing(const std::string& name) { pimpl->request_realm_new(name); }
    void EditorState::request_realm_activate_for_testing(std::uint64_t id) { pimpl->request_realm_activation(id); }
    void EditorState::request_realm_save_for_testing(const std::string& destination) { pimpl->request_realm_save(destination); }
    void EditorState::request_realm_save_all_for_testing() { pimpl->request_realm_save_all(); }
    void EditorState::request_realm_close_for_testing(std::uint64_t id,bool discard) { pimpl->request_realm_close(id,discard); }
    std::string EditorState::realm_save_status_for_testing() const { return pimpl->realm_save_status; }
    std::string EditorState::realm_open_status_for_testing() const { return pimpl->realm_open_status; }
    const EditorRealmWorkspace* EditorState::realm_workspace_for_testing() const { return pimpl->realm_workspace.get(); }
    void EditorState::show_panel_for_testing(const std::string& name) { pimpl->show_panel(name); }
    IPanel* EditorState::get_panel_for_testing(const std::string& name) const {
        if (name == "Realm Designer") return pimpl->realm_designer;
        if (name == "Realm Portal") return pimpl->realm_portal;
        return pimpl->panel_manager ? pimpl->panel_manager->get_panel(name) : nullptr;
    }
    void EditorState::choose_projection_for_testing(bool orthographic) { pimpl->choose_projection(orthographic); }
    void EditorState::request_exit_for_testing() { pimpl->request_exit(); }
    bool EditorState::submit_realm_form_for_testing(const std::string& value) { return pimpl->submit_realm_form(value); }
    void EditorState::cancel_realm_form_for_testing() { pimpl->cancel_realm_form(); }
    std::uint64_t EditorState::realm_form_document_for_testing() const { return pimpl->form_document; }
    void EditorState::choose_realm_close_for_testing(bool save,bool discard) { pimpl->choose_realm_close(save,discard); }
    std::string EditorState::realm_form_error_for_testing() const { return pimpl->form_error; }
    std::string EditorState::realm_form_for_testing() const {
        switch (pimpl->realm_form) {
            case Pimpl::RealmForm::New: return "New";
            case Pimpl::RealmForm::Open: return "Open";
            case Pimpl::RealmForm::SaveAs: return "SaveAs";
            case Pimpl::RealmForm::Close: return "Close";
            default: return {};
        }
    }
    bool EditorState::exit_confirmation_for_testing() const { return pimpl->exit_confirmation; }
    std::string EditorState::exit_status_for_testing() const { return pimpl->exit_status; }
    void EditorState::request_close_project_for_testing() { pimpl->request_close_project(); }
    void EditorState::select_open_project_for_testing(const std::string& path) {
        pimpl->pending_project_creation=false;pimpl->pending_project_open=path;
    }
    void EditorState::select_new_project_for_testing(const std::string& path) {
        pimpl->pending_project_creation=true;pimpl->pending_project_open=path;
    }
    bool EditorState::close_project_requested_for_testing() const { return pimpl->close_project_requested; }
    void EditorState::resolve_exit_for_testing(bool save,bool discard) {
        if (pimpl->exit_confirmation) pimpl->exit_choice=save ? Pimpl::ExitChoice::Save : (discard ? Pimpl::ExitChoice::Discard : Pimpl::ExitChoice::Cancel);
    }
    void EditorState::request_runtime_export_for_testing(const std::string& filename) {
        pimpl->request_runtime_export(filename);
    }
    std::string EditorState::runtime_export_status_for_testing() const { return pimpl->export_status; }
    void EditorState::request_authored_draft_for_testing(const std::string& filename,const std::string& name) {
        pimpl->request_authored_draft(filename,name);
    }
    std::string EditorState::authored_draft_status_for_testing() const { return pimpl->draft_status; }
    bool EditorState::authored_draft_window_for_testing() const { return pimpl->show_draft_window; }
    void EditorState::set_default_layout_file_for_testing(const std::string& file) {
        pimpl->test_default_layout_file=file;
    }
    void EditorState::request_layout_for_testing(bool save,bool defaults) {
        pimpl->layout_action=save?(defaults?Pimpl::LayoutAction::SaveDefault:Pimpl::LayoutAction::SaveProject):
            (defaults?Pimpl::LayoutAction::RestoreDefault:Pimpl::LayoutAction::RestoreProject);
    }
    std::string EditorState::layout_status_for_testing() const {return pimpl->layout_status;}
#endif

    void EditorState::Pimpl::draw_main_menu() {
        // --- Main Menu Bar ---
        if (ImGui::BeginMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("New Project...",nullptr,false,close_project_ready())) show_open_project_picker(true);
                if (ImGui::MenuItem("Open Project...",nullptr,false,close_project_ready())) show_open_project_picker();
                if (ImGui::MenuItem("Save Project",nullptr,false,
                        realm_ui_ready() && !session_dialog_open() && !project_descriptor_bytes.empty()))
                    request_project_save();
                if (ImGui::MenuItem("Save Workspace",nullptr,false,realm_ui_ready() && !session_dialog_open()))
                    request_workspace_save();
                if (editor_context && !project_descriptor_bytes.empty() &&
                    !project_configuration_matches_snapshot(editor_context->project_config,project_descriptor_bytes))
                    ImGui::TextUnformatted("Project configuration has unsaved changes.");
                if (ImGui::MenuItem("Close Project",nullptr,false,close_project_ready())) request_close_project();
                if (close_project_requested && !exit_status.empty())
                    ImGui::TextWrapped("%s",exit_status.c_str());
                ImGui::Separator();
                const bool ready=realm_ui_ready();
                if (ImGui::MenuItem("New Realm...",nullptr,false,ready)) begin_realm_form(RealmForm::New);
                if (ImGui::MenuItem("Open Realm...",nullptr,false,ready)) begin_realm_form(RealmForm::Open);
                if (ImGui::MenuItem("Save Realm","Ctrl+S",false,ready)) ui_save_realm();
                if (ImGui::MenuItem("Save Realm As...","Ctrl+Shift+S",false,ready)) begin_realm_form(RealmForm::SaveAs);
                if (ImGui::MenuItem("Save All Realms",nullptr,false,ready))
                    {request_realm_save_all();show_realm_status=true;}
                if (ImGui::MenuItem("Close Realm",nullptr,false,ready)) ui_close_realm();
                if (!realm_workspace) ImGui::TextDisabled("Verified Realm workspace unavailable");
                ImGui::Separator();
                if (ImGui::MenuItem("Save Realm as Draft...", nullptr, false,
                    export_session_ready && editor_context && editor_context->data_mode==EditorDataMode::Yaml)) {
                    show_draft_window=true;
                }
                if (ImGui::MenuItem("Export Saved Realm to Runtime...", nullptr, false,
                    export_session_ready && export_settings.intent==ProjectRenderingIntent::Planar2D)) {
                    show_export_window=true;
                }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit")) request_exit();
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Edit"))
            {
            if (ImGui::MenuItem("Preferences")) show_preferences=true;
            if (ImGui::MenuItem("Theme")) {
                show_panel("Theme Editor Panel");
                }
            if (ImGui::MenuItem("Project Settings")) {
                    show_panel("Project Settings Panel");
                }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("View")) {
                if (ImGui::BeginMenu("Editor Layout")) {
                    if (ImGui::MenuItem("Save Editor Layout",nullptr,false,export_session_ready))
                        layout_action=LayoutAction::SaveProject;
                    if (ImGui::MenuItem("Save as Default Layout",nullptr,false,export_session_ready))
                        layout_action=LayoutAction::SaveDefault;
                    if (ImGui::MenuItem("Restore Saved Layout",nullptr,false,export_session_ready))
                        layout_action=LayoutAction::RestoreProject;
                    if (ImGui::MenuItem("Restore Default Layout",nullptr,false,export_session_ready))
                        layout_action=LayoutAction::RestoreDefault;
                    if (!layout_status.empty()) ImGui::TextWrapped("%s",layout_status.c_str());
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Editor Camera")) {
                                
                    ImGui::SeparatorText("Projection Mode");
                    if (ImGui::MenuItem("Perspective")) {
                        choose_projection(false);
                    }
                    if (ImGui::MenuItem("Orthographic")) {
                        choose_projection(true);
                    }
                    ImGui::SeparatorText("Debug");
                    if (ImGui::MenuItem("Debug Window")) {
                        show_camera_debug_window = true;
                        draw_debug_window();
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Panels")) {
                    ImGui::SeparatorText("Workflow");
                    if (ImGui::MenuItem("World Tree")) {
                        show_panel("World Tree Panel");
                    }
                    if (ImGui::MenuItem("Scrying Mirror")) {
                        show_panel("Scrying Mirror Panel");
                    }
                    if (ImGui::MenuItem("Realm Designer")) {
                        show_panel("Realm Designer");
                    }
                    if (ImGui::MenuItem("Realm Portal")) {
                        show_panel("Realm Portal");
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
            draw_realm_selector();
            ImGui::EndMenuBar();
        }

    }
#ifdef SALIX_TESTS_ENABLED
    void EditorState::draw_main_menu_for_testing() { pimpl->draw_main_menu(); }
#endif

    void EditorState::Pimpl::update_menu_bar_and_panels() {
        ImGuiID dockspace_id = ImGui::GetID("EditorDockSpace");
        const auto display=ImGui::GetIO().DisplaySize;
        if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable) &&
            display.x>0 && display.y>0 && export_session_ready)
            restore_layout(dockspace_id,display);
        // This flag tells ImGui that if the central node is empty,
        // it should be transparent, allowing our 3D scene to show through.
        ImGuiDockNodeFlags dockspace_flags = ImGuiDockNodeFlags_PassthruCentralNode;
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::DockSpace(dockspace_id, ImVec2(0.0f, 0.0f), dockspace_flags);
        ImGui::PopStyleColor();
        // Add this right after ImGui::Begin("Dockspace")
        if (ImGuiDockNode* node = ImGui::GetWindowDockNode()) {
        node->LocalFlags |= ImGuiDockNodeFlags_NoDockingOverOther | 
                            ImGuiDockNodeFlags_NoDockingSplitOther;
    }

        draw_debug_window();
        draw_main_menu();
        const auto& io=ImGui::GetIO();
        if (realm_ui_ready() && io.KeyCtrl && !io.KeyAlt && !io.WantTextInput &&
            !ImGui::IsAnyItemActive() && !ImGui::GetDragDropPayload() && !ImGuizmo::IsUsing() &&
            !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel) &&
            ImGui::IsKeyPressed(ImGuiKey_S,false)) {
            if (io.KeyShift) begin_realm_form(RealmForm::SaveAs);
            else ui_save_realm();
        }
        draw_runtime_export_window();
        draw_authored_draft_window();

        // --- All Editor Panels ---
        if (panel_manager) {
            panel_manager->update_all_panels();
         }
        draw_storage_preferences_window(editor_context?editor_context->project_manager:nullptr,show_preferences,preferences_status);
        draw_realm_status();
        draw_realm_form();
        draw_exit_confirmation();
        if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable) &&
            display.x>0 && display.y>0 && export_session_ready)
            save_layout(dockspace_id,display);
    }

    std::array<bool,editor_layout::titles.size()> EditorState::Pimpl::layout_visibility() {
        std::array<bool,editor_layout::titles.size()> visible{};
        for(std::size_t i=0;i<editor_layout::panel_names.size();++i)
            if(auto* panel=panel_manager->get_panel(editor_layout::panel_names[i]))
                visible[i]=panel->get_visibility();
        visible.back()=show_camera_debug_window;
        return visible;
    }

    void EditorState::Pimpl::apply_layout_visibility(const editor_layout::Layout& l) {
        for(std::size_t i=0;i<editor_layout::panel_names.size();++i)
            if(auto* panel=panel_manager->get_panel(editor_layout::panel_names[i]))
                panel->set_visibility(l.panels[i].visible);
        show_camera_debug_window=l.panels.back().visible;
        show_theme_editor=l.panels[4].visible;
        show_project_settings=l.panels[5].visible;
    }

    void EditorState::Pimpl::restore_layout(ImGuiID id,ImVec2 size) {
        const bool initial=layout_pending;
        const bool project=layout_action==LayoutAction::RestoreProject;
        const bool defaults=layout_action==LayoutAction::RestoreDefault;
        if(!initial && !project && !defaults) return;
        layout_pending=false;
        if(project||defaults) layout_action=LayoutAction::None;
        try {
            editor_layout::Layout l;std::string error;
            if ((initial||project) && editor_layout::read(project_layout_file,l,error))
                layout_status="Restored project layout.";
            else if ((initial||defaults) && [&] {
                if(!default_layout_file.empty()) {
                    if(!editor_layout::read(default_layout_file,l,error)) return false;
                    layout_status="Restored personal default layout.";return true;
                }
                if(!personal_layout.restore(*editor_context->project_manager,l,error)) return false;
                layout_status=error;return true;
            }()) { /* restored above */ }
            else if(initial) {
                l=editor_layout::initial_layout();
                layout_status="Using initial captured docking layout.";
                if(!personal_layout.path().empty() && !error.empty())
                    layout_status+=" Personal layout: "+error;
            } else {
                layout_status="Restore rejected: "+error;
                return;
            }
            editor_layout::apply(l,id,size);
            apply_layout_visibility(l);
        } catch(const std::exception& e) {layout_status=std::string("Layout restore failed: ")+e.what();}
        std::cout<<"[Editor Layout] "<<layout_status<<'\n';
    }

    void EditorState::Pimpl::save_layout(ImGuiID id,ImVec2 size) {
        const bool defaults=layout_action==LayoutAction::SaveDefault;
        if (!defaults && layout_action!=LayoutAction::SaveProject) return;
        layout_action=LayoutAction::None;
        try {
            const auto l=editor_layout::capture(id,size,layout_visibility());
            const bool personal=defaults && default_layout_file.empty();
            const auto file=personal?personal_layout.path():(defaults?default_layout_file:project_layout_file);
            if(file.empty()) throw std::runtime_error("layout path unavailable");
            if(defaults && !personal) std::filesystem::create_directories(file.parent_path());
            std::string error;
            if(personal?personal_layout.save(*editor_context->project_manager,l,error):
                        editor_layout::write(file,l,error)) {
                layout_status="Saved layout: "+file.string();
                if(!error.empty()) layout_status+="; warning: "+error;
            } else layout_status="Save rejected: "+error;
        } catch(const std::exception& e) {layout_status=std::string("Layout save failed: ")+e.what();}
        std::cout<<"[Editor Layout] "<<layout_status<<'\n';
    }

    void EditorState::Pimpl::render_menu_bar_and_panels() {
        // --- All Editor Panels ---
        if (panel_manager) {
            panel_manager->render_all_panels();
        }
    }

    void EditorState::Pimpl::end_dockspace() {
        ImGui::End();
        // --- Now, pop all style modifications in reverse order ---
        ImGui::PopStyleColor(); // Pop the transparent background color
        ImGui::PopStyleVar(3);  // Pop the 3 style vars (padding, border, rounding)
    }


    /* NO LONGER REQUIRED
    void EditorState::Pimpl::create_mock_scene() {
        if(!editor_context) {
            std::cout << "EditorState::create_mock_scene - EditorContext is NULL, aborting..." << std::endl;
        }
        
        mock_project = std::make_unique<Project>();
        mock_project->initialize(*editor_context->init_context);
        editor_context->scene_manager = mock_project->get_scene_manager();
        editor_context->active_scene = editor_context->scene_manager->create_scene("New Scene");
        editor_context->active_scene->set_context(*editor_context->init_context);
        Entity* camera_entity = editor_context->active_scene->create_entity("Main Camera");
        
        Camera* main_camera= camera_entity->add_element<Camera>();
        main_camera->initialize();
        main_camera->set_viewport_size(1280, 720); // Example size
        main_camera->set_field_of_view(60.0f);
        main_camera->set_projection_mode(ProjectionMode::Perspective);
        // Set the active camera on the renderer immediately after creating it.
        // if (auto* opengl_renderer = dynamic_cast<OpenGLRenderer*>(editor_context->renderer)) {
        //    opengl_renderer->set_active_camera(main_camera);
        // }
        editor_context->main_camera = main_camera;
        editor_context->active_scene->set_active_camera(main_camera);
        Entity* player = editor_context->active_scene->create_entity("Player");
        Sprite2D* player_sprite = player->add_element<Sprite2D>();
        const std::string sprite_file_path = "src/Sandbox/TestProject/Assets/Images/test.png";
        player_sprite->load_texture(editor_context->asset_manager, sprite_file_path);
        BoxCollider* player_collider = player->get_element<BoxCollider>();
        float ppu = editor_context->renderer->get_pixels_per_unit();
        player_collider->set_size(
            Vector3(
                (float)player_sprite->get_texture()->get_width() / ppu,
                (float)player_sprite->get_texture()->get_height() / ppu,
                0.1f
            )
        );

        editor_context->active_project = mock_project.get();     
        camera_entity->report_ids();
        player->report_ids();
        
    }
    */

    void EditorState::Pimpl::process_input() {
        
    }

    void EditorState::Pimpl::draw_debug_window() {
        if (!camera) return;

        if (!show_camera_debug_window) return;
        ImGui::Begin("Camera Debug Info", &show_camera_debug_window);

        const glm::mat4& view = camera->get_view_matrix();
        const glm::mat4& projection = camera->get_projection_matrix();
        Vector3 position = camera->get_transform()->get_position();
        Vector3 rotation = camera->get_transform()->get_rotation();
        Vector3 scale = camera->get_transform()->get_scale();


        ImGui::Text("View Matrix:");
        // Use ImGui::Text with formatting for each row
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", view[0][0], view[0][1], view[0][2], view[0][3]);
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", view[1][0], view[1][1], view[1][2], view[1][3]);
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", view[2][0], view[2][1], view[2][2], view[2][3]);
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", view[3][0], view[3][1], view[3][2], view[3][3]);

        ImGui::Text("Projection Matrix:");
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", projection[0][0], projection[0][1], projection[0][2], projection[0][3]);
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", projection[1][0], projection[1][1], projection[1][2], projection[1][3]);
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", projection[2][0], projection[2][1], projection[2][2], projection[2][3]);
        ImGui::Text("%.3f, %.3f, %.3f, %.3f", projection[3][0], projection[3][1], projection[3][2], projection[3][3]);

        ImGui::Text("Transform:");
        ImGui::Text("Position: %.3f, %.3f, %.3f", position.x, position.y, position.z);
        ImGui::Text("Rotation: %.3f, %.3f, %.3f", rotation.x, rotation.y, rotation.z);
        ImGui::Text("Scale: %.3f, %.3f, %.3f", scale.x, scale.y, scale.z);
        ImGui::End();
    }
        


} // namespace Salix