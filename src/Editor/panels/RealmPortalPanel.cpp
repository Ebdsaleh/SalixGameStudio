// Editor/panels/RealmPortalPanel.cpp
#include <Editor/panels/RealmPortalPanel.h>
#include <Salix/gui/imgui/ImGuiIconManager.h>
#include <Editor/events/OnMainCameraChangedEvent.h>
#include <Salix/events/BeforeEntityPurgedEvent.h>
#include <Salix/events/BeforeElementPurgedEvent.h>
#include <Salix/gui/IGui.h>
#include <Salix/gui/IconInfo.h>
#include <Editor/EditorContext.h>
#include <Salix/ecs/Camera.h>
#include <Salix/core/SDLTimer.h>
#include <Editor/camera/EditorCamera.h>
#include <Salix/core/InitContext.h>
#include <Salix/core/SimpleGuid.h>
#include <Salix/events/EventManager.h>
#include <Salix/reflection/EditorDataMode.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/IRenderer3D.h>
#include <Salix/rendering/IRenderTargetProvider.h>
#include <Salix/rendering/PlanarPresentationPass.h>
#include <Salix/rendering/DummyCamera.h>
#include <Salix/rendering/ICamera.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Transform.h>
#include <imgui.h>
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <memory>
#include <cmath>
#include <limits>
#include <thread>
#include <SDL.h>


namespace Salix {

    struct RealmPortalPanel::Pimpl { 
        EditorContext* context = nullptr;
        ImGuiIconManager* icon_manager = nullptr;
        bool is_visible = true;
        bool is_locked = false;
        std::string name = "Realm Portal";
        uint32_t framebuffer_id = 0;
        ImVec2 viewport_size = { 1280, 720 };
        bool is_panel_focused_this_frame = false;
        std::unique_ptr<DummyCamera> failsafe_camera;
        ICamera* game_camera = nullptr;  
        bool planar_frame_ready = false;
        void render_planar();
        void draw_realm(IRenderer3D* renderer);
        void draw_lock_button();
        
    };

    RealmPortalPanel::RealmPortalPanel() : pimpl(std::make_unique<Pimpl>()) {

    }


    RealmPortalPanel::~RealmPortalPanel() = default;


    void RealmPortalPanel::initialize(EditorContext* context) {

        pimpl->context = context;
        pimpl->planar_frame_ready = false;

        if (!pimpl->context || !pimpl->context->init_context || !pimpl->context->init_context->renderer) {
            std::cerr << "RealmPortalPanel Error: Renderer is not available, cannot create framebuffer!" << std::endl;
            return;
        }
        if (!pimpl->context->gui || !pimpl->context->event_manager) return;
        pimpl->failsafe_camera = std::make_unique<DummyCamera>();
        pimpl->icon_manager = dynamic_cast<ImGuiIconManager*>(pimpl->context->gui->get_icon_manager());
        if (!pimpl->icon_manager) { return; }
        

        // Get the renderer from the context
        auto* renderer = dynamic_cast<IRenderTargetProvider*>(pimpl->context->init_context->renderer);
        if (!renderer) {
            std::cerr << "Viewport requires offscreen render target support.\n";
            return;
        }

        // Create the framebuffer with the panel's default size
        pimpl->framebuffer_id = renderer->create_framebuffer(
            static_cast<int>(pimpl->viewport_size.x),
            static_cast<int>(pimpl->viewport_size.y)
        );

        if (pimpl->framebuffer_id == 0) {
            std::cerr << "RealmPortalPanel Error: Failed to create framebuffer!" << std::endl;
        } else {
            std::cout << "RealmPortalPanel Initialized and created framebuffer with ID: " << 
                pimpl->framebuffer_id << std::endl;
        }

        pimpl->context->event_manager->subscribe(EventCategory::Editor, this);
         
        
    }





    void RealmPortalPanel::Pimpl::draw_lock_button() {
        if (!icon_manager) return;
        // handle icon adjustment for OpenGL rendering
        ImVec2 icon_size = ImVec2(16, 16);
        ImVec2 top_left = ImVec2(0, 0);
        ImVec2 bottom_right = ImVec2(1, 1);
        

        ImGui::Separator();
        // --- PANEL LOCK/UNLOCK BUTTON ---
        ImGui::AlignTextToFramePadding();
        // ImGui::SameLine(

        const IconInfo& lock_icon = is_locked ? 
            icon_manager->get_icon_by_name("Panel Locked") :
            icon_manager->get_icon_by_name("Panel Unlocked");

        ImVec4 tint_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f); // Default to white (no tint)
        if (is_locked) {
            tint_color = ImVec4(0.50f, 0.0f, 0.0f, 1.0f); // Red tint when locked
        }

        // Only attempt to draw if the icon texture ID is valid
        if (lock_icon.texture_id != 0) {
            if (ImGui::ImageButton("##PanelLockBtn", lock_icon.texture_id, icon_size, top_left, bottom_right, ImVec4(0,0,0,0), tint_color)) {
                // Button was clicked, toggle the lock state
                is_locked = !is_locked; 
                std::cout << "Realm Portal Panel lock toggled to: " << (is_locked ? "LOCKED" : "UNLOCKED") << std::endl;
            }
        } 
        
    }

#ifdef SALIX_TESTS_ENABLED
    void RealmPortalPanel::draw_lock_button_for_testing() { pimpl->draw_lock_button(); }
    ICamera* RealmPortalPanel::get_game_camera_for_testing() const { return pimpl->game_camera; }
    bool RealmPortalPanel::has_planar_frame_for_testing() const { return pimpl->planar_frame_ready; }
#endif

    void RealmPortalPanel::release_render_target() {
        if (pimpl->framebuffer_id==0) return;
        if (!pimpl->context || !pimpl->context->init_context) return;
        auto* targets=dynamic_cast<IRenderTargetProvider*>(pimpl->context->init_context->renderer);
        if (!targets) return;
        targets->delete_framebuffer(pimpl->framebuffer_id);
        pimpl->framebuffer_id=0;
        reset_realm_interaction();
    }

    void RealmPortalPanel::reset_realm_interaction() noexcept {
        pimpl->game_camera = nullptr;
        pimpl->planar_frame_ready = false;
        pimpl->is_panel_focused_this_frame = false;
    }

    void RealmPortalPanel::on_gui_update() {
        if (!pimpl->is_visible || !pimpl->context || !pimpl->context->init_context || !pimpl->icon_manager) return;
        
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        if (ImGui::Begin("Realm Portal", &pimpl->is_visible)) {
            auto* renderer = dynamic_cast<IRenderTargetProvider*>(pimpl->context->init_context->renderer);
            if (!renderer) {
                std::cerr << "[ERROR] Renderer is null in on_gui_update.\n";
                ImGui::End();
                ImGui::PopStyleVar();
                return;
            }

            
            pimpl->draw_lock_button();

            if (pimpl->is_locked) {
                ImGui::BeginDisabled(); // Disable all interactive widgets below this point
            }

            const ImVec2 available = ImGui::GetContentRegionAvail();
            const double max_dimension = (std::numeric_limits<int>::max)();
            bool viewport_available = std::isfinite(available.x) && std::isfinite(available.y) &&
                available.x >= 1 && available.y >= 1 &&
                available.x <= max_dimension && available.y <= max_dimension;
            if (viewport_available) {
                const int width = static_cast<int>(available.x);
                const int height = static_cast<int>(available.y);
                if (pimpl->framebuffer_id == 0 || width != pimpl->viewport_size.x ||
                    height != pimpl->viewport_size.y) {
                    const auto replacement = renderer->create_framebuffer(width, height);
                    if (replacement == 0) {
                        viewport_available = false;
                    } else {
                        if (pimpl->framebuffer_id != 0 && pimpl->framebuffer_id != replacement)
                            renderer->delete_framebuffer(pimpl->framebuffer_id);
                        pimpl->framebuffer_id = replacement;
                        pimpl->viewport_size = ImVec2(static_cast<float>(width), static_cast<float>(height));
                        pimpl->planar_frame_ready = false;

                        // A planar Camera's logical canvas is descriptor-owned, not panel-owned.
                        if (pimpl->context->main_camera &&
                            pimpl->context->project_config.rendering_settings.intent != ProjectRenderingIntent::Planar2D)
                            pimpl->context->main_camera->set_viewport_size(width, height);
                    }
                }
            }

            const bool planar = pimpl->context->project_config.rendering_settings.intent == ProjectRenderingIntent::Planar2D;
            if (!viewport_available) {
                ImGui::TextUnformatted("Portal viewport unavailable");
            } else if (planar && !pimpl->planar_frame_ready) {
                ImGui::TextUnformatted("Planar preview unavailable");
            } else if (pimpl->framebuffer_id != 0) {
                ImTextureID tex_id = renderer->get_framebuffer_texture_id(pimpl->framebuffer_id);
                if (tex_id != 0) {
                    ImGui::Image(tex_id, pimpl->viewport_size, ImVec2(0, 1), ImVec2(1, 0));
                }
            }
            if (pimpl->is_locked) {
                ImGui::EndDisabled();
            }
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }




    void RealmPortalPanel::on_gui_render() {
        
    }


    void RealmPortalPanel::on_render() {
        pimpl->planar_frame_ready = false;
        if (!pimpl->is_visible || !pimpl->context || !pimpl->context->init_context ||
            !pimpl->failsafe_camera || pimpl->framebuffer_id == 0) {
            return;
        }

        if (pimpl->context->project_config.rendering_settings.intent == ProjectRenderingIntent::Planar2D) {
            // No borrowed camera or legacy fallback in this branch.
            pimpl->game_camera = nullptr;
            pimpl->render_planar();
            return;
        }

        if (!pimpl->context->active_realm) return;

        // --- 1. Proactively Find the Active Camera ---
        // REASONING: At the start of every render, we check the realm's state.
        // This is safer than relying on event handlers alone.
        SimpleGuid active_cam_id = pimpl->context->active_realm->get_main_camera_entity_id();
        if (active_cam_id.is_valid()) {
            Entity* cam_entity = pimpl->context->active_realm->get_entity_by_id(active_cam_id);
            if (cam_entity) {
                // If the entity exists, get its camera.
                pimpl->game_camera = cam_entity->get_element<Camera>();
            } else {
                // If the entity DOESN'T exist, the ID is stale. Clear everything.
                pimpl->game_camera = nullptr;
                pimpl->context->active_realm->set_main_camera_entity(SimpleGuid::invalid());
            }
        } else {
            // If the realm has no active camera ID, ensure our pointer is also clear.
            pimpl->game_camera = nullptr;
        }

        // --- 2. Make a Clear Choice ---
        // REASONING: Now we make the choice in a clear, step-by-step way,
        // avoiding the confusing ternary operator.
        ICamera* camera_to_use = nullptr;
        if (pimpl->game_camera && pimpl->game_camera->get_is_active()) {
            // If we have a valid game camera and it's active, use it.
            camera_to_use = pimpl->game_camera;
        } else {
            // Otherwise, fall back to the failsafe. The .get() correctly returns
            // a DummyCamera*, which is implicitly convertible to an ICamera*.
            camera_to_use = pimpl->failsafe_camera.get();
        }
        
        auto* renderer = dynamic_cast<IRenderer3D*>(pimpl->context->renderer);
        if (!renderer) return;
        auto* targets = dynamic_cast<IRenderTargetProvider*>(renderer);
        if (!targets) return;

        // --- Begin The Render Pass ---
        targets->begin_render_pass(pimpl->framebuffer_id);
        renderer->set_viewport(0, 0, (int)pimpl->viewport_size.x, (int)pimpl->viewport_size.y);
        renderer->clear();

        //  Use the MainCamera for this render pass 
        renderer->set_active_camera(camera_to_use);
        
        if (camera_to_use->get_is_active()) {
           // --- Draw the Realm ---
            pimpl->draw_realm(renderer);
        }

        // --- End The Render Pass ---
        targets->end_render_pass();
    }


    void RealmPortalPanel::Pimpl::render_planar() {
        auto& settings = context->project_config.rendering_settings;
        // The Editor's offscreen GUI currently requires native OpenGL.
        auto* renderer = dynamic_cast<OpenGLRenderer*>(context->renderer);
        if (!renderer || renderer != context->init_context->renderer ||
            !renderer->get_sdl_gl_context() ||
            SDL_GL_GetCurrentContext() != renderer->get_sdl_gl_context() ||
            SDL_GL_GetCurrentWindow() != renderer->get_sdl_window()) return;
        const auto texture = renderer->get_framebuffer_texture_id(framebuffer_id);
        if (!texture) return;

        // GUI update submits Image before deferred Realm edits and rendering.
        // An image queued using the previous ready flag must never sample old
        // or partially rejected content. Clear the owned color texture on
        // rejection, after the render pass and density scopes have unwound.
        // The required GL version already supports direct texture clearing.
        // Resolve from the current native context, not a second GL loader.
        const auto clear_texture = reinterpret_cast<PFNGLCLEARTEXIMAGEPROC>(
            SDL_GL_GetProcAddress("glClearTexImage"));
        struct ClearRejectedFrame {
            PFNGLCLEARTEXIMAGEPROC clear;
            GLuint texture;
            const bool& ready;
            ~ClearRejectedFrame() {
                if (!ready && clear)
                    clear(texture, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
            }
        } rejected{clear_texture, static_cast<GLuint>(texture), planar_frame_ready};
        if (!context->active_realm || !settings.is_valid()) return;
        auto& realm = *context->active_realm;
        if (!realm_has_only_planar_renderables(realm)) return;
        const auto fit = make_drawable_fit_viewport(settings.logical_width, settings.logical_height,
            static_cast<int>(viewport_size.x), static_cast<int>(viewport_size.y));
        const auto camera = resolve_realm_planar_view(realm, settings.logical_width,
            settings.logical_height, settings.pixels_per_unit);
        if (!fit || !camera.view) return;

        // Scope the descriptor density to this pass; Designer and GUI retain
        // their existing policy. No window-session acquisition on an FBO.
        const float previous_ppu = renderer->get_pixels_per_unit();
        if (!std::isfinite(previous_ppu) || previous_ppu <= 0) return;
        struct RestorePPU {
            IRenderer& renderer;
            float previous;
            ~RestorePPU() { renderer.set_pixels_per_unit(previous); }
        } density{*renderer, previous_ppu};
        renderer->set_pixels_per_unit(settings.pixels_per_unit);
        if (renderer->get_pixels_per_unit() != settings.pixels_per_unit) return;
        renderer->begin_render_pass(framebuffer_id);
        struct EndPass {
            IRenderTargetProvider& target;
            ~EndPass() { target.end_render_pass(); }
        } pass{*renderer};
        const auto result = present_planar_sprites(realm, *renderer, *fit, *camera.view);
        // Never display old or partially rejected pixels as a valid preview.
        planar_frame_ready = result && result->valid_input && result->rejected == 0;
    }

    // A small struct to hold all the info needed for a single draw call
struct RenderJob {
    const Sprite2D* sprite;
    const Transform* transform;
    int sorting_layer;
};

    void RealmPortalPanel::Pimpl::draw_realm(IRenderer3D* renderer) {
        Realm* active_realm = context->active_realm;
        if (!active_realm) return;

        // --- STEP 1: COLLECT all visible sprites into a render queue ---
        std::vector<RenderJob> render_queue;
        for (Entity* entity : active_realm->get_entities()) {
            if (!entity || entity->is_purged() || !entity->is_visible()) continue;
            Transform* transform = entity->get_transform();
            if (!transform) continue;

            std::vector<Element*> sprites = entity->get_elements_by_type_name("Sprite2D");
            for (auto* element : sprites) {
                Sprite2D* sprite = dynamic_cast<Sprite2D*>(element);
                if (sprite && sprite->is_visible() && sprite->get_texture()) {
                    render_queue.push_back({sprite, transform, sprite->get_sorting_layer()});
                }
            }
        }

        // --- STEP 2: SORT the render queue by sorting_layer ---
        std::sort(render_queue.begin(), render_queue.end(), [](const RenderJob& a, const RenderJob& b) {
            return a.sorting_layer < b.sorting_layer;
        });

        // --- STEP 3: RENDER the sorted queue ---
        for (const auto& job : render_queue) {
            const Sprite2D* sprite = job.sprite;
            const Transform* transform = job.transform;

            // Get the entity's base world matrix
            glm::mat4 entity_model_matrix;
            if (sprite->use_entity_rotation) {
                // Use the entity's full world matrix, including its rotation and scale.
                entity_model_matrix = transform->get_model_matrix();
            } else {
                // Create a matrix from ONLY the entity's world position for billboarding.
                entity_model_matrix = glm::translate(glm::mat4(1.0f), transform->get_world_position().to_glm());
            }

            // Get sprite's local properties
            Vector2 offset = sprite->offset;
            Vector2 pivot = sprite->pivot;
            float local_rotation_deg = sprite->get_local_rotation();
            const float PIXELS_PER_UNIT = renderer->get_pixels_per_unit();
            float world_width = (float)sprite->get_texture_width() / PIXELS_PER_UNIT;
            float world_height = (float)sprite->get_texture_height() / PIXELS_PER_UNIT;

            // Apply flip logic to the scale
            float scale_x = world_width;
            float scale_y = world_height;
            if (sprite->flip_h) scale_x *= -1.0f;
            if (sprite->flip_v) scale_y *= -1.0f;

            // Build the sprite's complete local transformation matrix
            glm::mat4 local_sprite_matrix = glm::mat4(1.0f);
            local_sprite_matrix = glm::translate(local_sprite_matrix, glm::vec3(offset.x, offset.y, 0.0f));
            local_sprite_matrix = glm::rotate(local_sprite_matrix, glm::radians(local_rotation_deg), glm::vec3(0.0f, 0.0f, 1.0f));
            local_sprite_matrix = glm::scale(local_sprite_matrix, glm::vec3(scale_x, scale_y, 1.0f));
            // Pivot correction shifts the quad so the pivot point is at the origin before scaling
            local_sprite_matrix = local_sprite_matrix * glm::translate(glm::mat4(1.0f), glm::vec3(0.5f - pivot.x, 0.5f - pivot.y, 0.0f));

            // Combine with the entity's world matrix to get the final matrix for this sprite
            glm::mat4 final_model_matrix = entity_model_matrix * local_sprite_matrix;

            // Make the clean draw call with the FINAL calculated matrix
            renderer->draw_sprite(
                sprite->get_texture(),
                final_model_matrix,
                sprite->color
            );
        }
    }

    void RealmPortalPanel::on_event(IEvent& event) {
        if (!pimpl->context) return;
        if (event.get_event_type() == EventType::EditorOnMainCameraChanged) {
            auto& e = static_cast<OnMainCameraChangedEvent&>(event);
            
            Realm* realm_to_use = pimpl->context->active_realm;
            // Safety check to ensure the realm exists.
            if (!realm_to_use) {
                return;
            }
            
            // Select AND activate the camera component. Recording only its ID
            // left the Portal using its inactive fallback after YAML changes.
            realm_to_use->set_active_camera_entity(e.entity_id);

            // 2. Find the new live camera entity within the realm.
            Entity* camera_entity = realm_to_use->get_entity_by_id(e.entity_id);
            
            // 3. Update the panel's internal pointer to the live Camera component.
            if (camera_entity) {
                pimpl->game_camera = camera_entity->get_element<Camera>();
            } else {
                pimpl->game_camera = nullptr;
            }
        }
        else if (event.get_event_type() == EventType::BeforeEntityPurged) {
            auto& e = static_cast<BeforeEntityPurgedEvent&>(event);

           // Only proceed if we have a valid pointer to a game camera.
            if (pimpl->game_camera) {
                // Safely cast the ICamera* to an Element* to access the get_owner() method.
                Element* camera_as_element = dynamic_cast<Element*>(pimpl->game_camera);

                // Now we can safely check if the owner is the entity being purged.
                if (camera_as_element && e.entity == camera_as_element->get_owner()) {
                    // If it is, clear the pointer to prevent it from dangling.
                    pimpl->game_camera = nullptr;
                }
            }
        }
        else if (event.get_event_type() == EventType::BeforeElementPurged) {
            auto& e = static_cast<BeforeElementPurgedEvent&>(event);

            std::cout << "[RealmPortalPanel] BeforeElementPurgedEvent: Received..." << std::endl;
            if (pimpl->game_camera) {
                // Safely cast to Element* to get the Camera's ID
                if (Element* camera_as_element = dynamic_cast<Element*>(pimpl->game_camera)) {
                    // If the purged element's ID matches our camera's ID, clear the pointer.
                    if (camera_as_element->get_id() == e.element_id) {
                        std::cout << "[RealmPortalPanel] BeforeElementPurgedEvent: Processing..." << std::endl;
                        pimpl->game_camera = nullptr;
                        std::cout << "[RealmPortalPanel] BeforeElementPurgedEvent: Completed..." << std::endl;
                    }
                }
            }
        }
    }


    void RealmPortalPanel::set_visibility(bool visibility) {
         pimpl->is_visible = visibility; 
    }


    bool RealmPortalPanel::get_visibility() const {
        return pimpl->is_visible; 
    }


    void RealmPortalPanel::set_name(const std::string& new_name) { pimpl->name = new_name; }


    const std::string& RealmPortalPanel::get_name() { return pimpl->name; }


    uint32_t RealmPortalPanel::get_framebuffer_id() const {
        
        return pimpl->framebuffer_id;
    }


    ImVec2 RealmPortalPanel::get_viewport_size() const {
        return pimpl->viewport_size;
    }

    
    bool RealmPortalPanel::is_locked() {
        return pimpl->is_locked;
    }


    void RealmPortalPanel::unlock() {
        pimpl->is_locked = false;
    }


    void RealmPortalPanel::lock() {
        pimpl->is_locked = true;
    }   

}  // namespace Salix