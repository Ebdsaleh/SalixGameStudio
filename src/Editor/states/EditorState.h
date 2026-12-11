// =================================================================================
// Filename:    Editor/states/EditorState.h
// Author:      SalixGameStudio
// Description: The main state for the Salix Editor application.
// =================================================================================
#pragma once
#include <Editor/EditorAPI.h>
#include <Salix/states/IAppState.h>
#include <Salix/events/IEventListener.h>

#include <memory>
#include <cstdint>
#include <string>

namespace Salix {
    struct EditorContext;
    class IPanel;
    class EditorRealmWorkspace;

    class EDITOR_API EditorState : public IAppState, public IEventListener{
    public:
        EditorState();
        ~EditorState();

        // IAppState interface implementation
        void on_enter(const InitContext& new_context) override;
        void on_exit() override;
        void update(float delta_time) override;
        void render(IRenderer* renderer_param) override;
        void on_event(IEvent& event) override;
#ifdef SALIX_TESTS_ENABLED
        EditorContext* get_context_for_testing() const;
        void request_realm_open_for_testing(const std::string& absolute_source);
        void request_realm_new_for_testing(const std::string& name);
        void request_realm_activate_for_testing(std::uint64_t document_id);
        void request_realm_save_for_testing(const std::string& absolute_destination = {});
        std::string realm_save_status_for_testing() const;
        void request_realm_save_all_for_testing();
        void request_realm_close_for_testing(std::uint64_t id, bool discard = false);
        std::string realm_open_status_for_testing() const;
        const EditorRealmWorkspace* realm_workspace_for_testing() const;
        void show_panel_for_testing(const std::string& name);
        void draw_main_menu_for_testing();
        IPanel* get_panel_for_testing(const std::string& name) const;
        void choose_projection_for_testing(bool orthographic);
        void request_exit_for_testing();
        void request_close_project_for_testing();
        void select_open_project_for_testing(const std::string& path);
        void select_new_project_for_testing(const std::string& path);
        bool close_project_requested_for_testing() const;
        bool submit_realm_form_for_testing(const std::string& value);
        void cancel_realm_form_for_testing();
        std::uint64_t realm_form_document_for_testing() const;
        void choose_realm_close_for_testing(bool save,bool discard);
        std::string realm_form_error_for_testing() const;
        std::string realm_form_for_testing() const;
        bool exit_confirmation_for_testing() const;
        void resolve_exit_for_testing(bool save, bool discard);
        std::string exit_status_for_testing() const;
        void request_runtime_export_for_testing(const std::string& filename);
        std::string runtime_export_status_for_testing() const;
        void request_authored_draft_for_testing(const std::string& filename, const std::string& name);
        std::string authored_draft_status_for_testing() const;
        bool authored_draft_window_for_testing() const;
        void set_default_layout_file_for_testing(const std::string& file);
        void request_layout_for_testing(bool save,bool defaults);
        std::string layout_status_for_testing() const;
#endif
    private:
        // Using the Pimpl idiom to hide implementation details
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
    };
}