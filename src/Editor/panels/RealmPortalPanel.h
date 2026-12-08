// Editor/panels/RealmPortalPanel.h
#pragma once
#include<Editor/EditorAPI.h>
#include <Editor/panels/IPanel.h>
#include <Salix/rendering/ICamera.h>
#include <memory>
#include <string>

namespace Salix {
    struct EditorContext;



    class EDITOR_API RealmPortalPanel : public IPanel {
        public:
            RealmPortalPanel();
            ~RealmPortalPanel() override;

            // --- IPanel Interface ---
            void initialize(EditorContext* context) override;
            void on_gui_update() override;
            void on_gui_render() override;
            void on_render() override;
            void on_event(IEvent& event) override;
            // Reset document-local UI state without rebuilding or changing layout.
            void reset_realm_interaction() noexcept;
            // Explicit live-renderer teardown; never call after renderer destruction.
            void release_render_target();
            void set_visibility(bool visibility) override;
            bool get_visibility() const override;
            void set_name(const std::string& new_name) override;
            const std::string& get_name() override;
            bool is_locked()override;
            void unlock() override;
            void lock() override;

            uint32_t get_framebuffer_id() const;
            ImVec2 get_viewport_size() const;
#ifdef SALIX_TESTS_ENABLED
            void draw_lock_button_for_testing();
            ICamera* get_game_camera_for_testing() const;
            bool has_planar_frame_for_testing() const;
#endif

        private:
        struct Pimpl;
        std::unique_ptr<Pimpl> pimpl;
    };
}