#include <utility>
#include <algorithm>
#include <cmath>
#include <limits>
// Editor/panels/RealmDesignerPanel.cpp
#include <Salix/serialization/YamlConverters.h>
#include <Editor/panels/RealmDesignerPanel.h>
#include <Salix/gui/imgui/ImGuiIconManager.h>
#include <Salix/gui/IGui.h>
#include <Salix/gui/IconInfo.h>
#include <Editor/EditorContext.h>
#include <Salix/core/SDLTimer.h>
#include <Salix/core/SimpleGuid.h>
#include <Editor/camera/EditorCamera.h>
#include <Salix/core/InitContext.h>
#include <Salix/reflection/EditorDataMode.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/IRenderer3D.h>
#include <Salix/rendering/IRenderTargetProvider.h>
#include <Salix/rendering/PlanarSpritePass.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/RenderableElement2D.h>
#include <Salix/ecs/RenderableElement3D.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/BoxCollider.h>
#include <Salix/math/Color.h>
#include <Salix/math/Vector2.h>
#include <Salix/math/Vector3.h>
#include <imgui/imgui.h>
#include <ImGuizmo/ImGuizmo.h>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <Salix/math/RayCasting.h>
#include <Salix/events/EventManager.h>
#include <yaml-cpp/yaml.h>
#include <Editor/Archetypes.h>
#include <Editor/ArchetypeInstantiator.h>
#include <Editor/ArchetypeFactory.h>
#include <Editor/events/EntitySelectedEvent.h>
#include <Editor/events/PropertyValueChangedEvent.h>
#include <Editor/events/OnHierarchyChangedEvent.h>
#include <Editor/events/OnRootEntityAddedEvent.h>
#include <Editor/events/OnChildEntityAddedEvent.h>
#include <Editor/events/OnEntityAddedEvent.h>
#include <Editor/events/OnEntityFamilyAddedEvent.h>
#include <Editor/events/OnEntityPurgedEvent.h>
#include <Editor/events/OnEntityFamilyPurgedEvent.h>
#include <Editor/events/OnElementAddedEvent.h>
#include <iostream>
#include <memory>
#include <optional>
#include <unordered_set>
#include <thread>
#include <cassert>
#include <SDL.h>


namespace Salix {

    // A small struct to hold all the info needed for a single draw call
    struct RenderJob {
        const Sprite2D* sprite;
        const Transform* transform;
        int sorting_layer;
    };

    // One ephemeral draw queue for rendering and hit testing. Never retain
    // borrowed entity/texture pointers across preview synchronization.
    struct PlanarAuthoringJob {
        SimpleGuid owner;
        ITexture* texture;
        glm::mat4 model;
        Color color;
        int layer;
    };

    struct RealmDesignerPanel::Pimpl { 
        EditorContext* context = nullptr;
        ImGuiIconManager* icon_manager = nullptr;
        bool is_visible = true;
        bool is_locked = false;
        std::string name = "Realm Designer";
        uint32_t framebuffer_id = 0;
        ImVec2 viewport_size = { 1280, 720 };
        bool is_panel_focused_this_frame = false;
        SimpleGuid selected_entity_id = SimpleGuid::invalid();
        Ray last_picking_ray;
        ImGuizmo::OPERATION CurrentGizmoOperation = ImGuizmo::TRANSLATE;

        
        // YAML update Methods
        void update_camera_and_buttons();
        EntityArchetype* get_selected_archetype();
        void handle_gizmos_for_archetype(EditorCamera* camera);
        void apply_gizmo_matrix(const glm::mat4& matrix);
        bool planar_gizmo_mode() const;
        ImGuizmo::OPERATION effective_gizmo_operation() const;
        void apply_planar_gizmo(Transform& transform, const EntityArchetype& owner,
                                const glm::mat4& matrix, SimpleGuid transform_id);
        std::optional<glm::mat4> get_world_matrix(const EntityArchetype& archetype);
        std::optional<glm::mat4> get_picking_box(const EntityArchetype& archetype, const ElementArchetype& collider, glm::vec3& half_extents);
        bool planar_authoring_incomplete = false;
        void draw_scene(IRenderer3D* renderer);
        void draw_planar_authoring_sprites(Realm& realm, IRenderer3D& renderer);
        std::vector<PlanarAuthoringJob> collect_planar_authoring_jobs(Realm& realm, bool& incomplete);
        SimpleGuid pick_planar_sprite(const glm::dvec2& ndc);
        void draw_test_cube(IRenderer3D* renderer);
        void draw_lock_button();
        void draw_gizmo_toolbar();
        bool update_viewport(IRenderTargetProvider* renderer);
        // void handle_gizmos_for_live_entity(EditorCamera* camera, Entity* selected_entity);
        void handle_input();
        void handle_mouse_picking(const ImVec2& viewport_min, const ImVec2& viewport_max);
        void pick_at(const ImVec2& mouse_pos, const ImVec2& viewport_min, const ImVec2& viewport_max, bool double_click);
        void draw_bounding_boxes(IRenderer3D* renderer);
        void draw_grid(IRenderer3D* renderer);

        // Events
        void handle_property_value_changed_event(const PropertyValueChangedEvent& e);
        void handle_hierarchy_changed_event(const OnHierarchyChangedEvent& e);
        void handle_root_entity_added_event(const OnRootEntityAddedEvent& e);
        void handle_entity_added_event(const OnEntityAddedEvent& e);
        void handle_child_entity_added_event(const OnChildEntityAddedEvent& e);
        void handle_entity_purged_event(const OnEntityPurgedEvent& e);
        void handle_entity_family_added_event(const OnEntityFamilyAddedEvent& e);
        void handle_entity_family_purged_event(const OnEntityFamilyPurgedEvent& e);
        void handle_element_added_event(const OnElementAddedEvent& e);
        
    };

    RealmDesignerPanel::RealmDesignerPanel() : pimpl(std::make_unique<Pimpl>()) {

    }


    RealmDesignerPanel::~RealmDesignerPanel() = default;


    void RealmDesignerPanel::initialize(EditorContext* context) {

        pimpl->context = context;
        pimpl->planar_authoring_incomplete = false;

        if (!pimpl->context || !pimpl->context->init_context || !pimpl->context->init_context->renderer) {
            std::cerr << "RealmDesignerPanel Error: Renderer is not available, cannot create framebuffer!" << std::endl;
            return;
        }
        
        if (!pimpl->context->gui || !pimpl->context->event_manager) return;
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
            std::cerr << "RealmDesignerPanel Error: Failed to create framebuffer!" << std::endl;
        } else {
            std::cout << "RealmDesignerPanel Initialized and created framebuffer with ID: " << 
                pimpl->framebuffer_id << std::endl;
        }
         // The preview scene also needs a context to function properly

        // --- Create the scene and give it to the context ---
        pimpl->context->preview_realm = std::make_unique<Realm>("Preview");
        if (pimpl->context->preview_realm) {
            pimpl->context->preview_realm->set_context(*pimpl->context->init_context);
        }
        
        pimpl->context->event_manager->subscribe(EventCategory::Editor, this);
        std::cout << "RealmDesignerPanel Initialized and subscribed to Editor events." << std::endl;
    }

    // YAML PATHWAY Update helpers


    namespace {
        Vector3 authored_vector(const ElementArchetype& element, const char* name, const Vector3& fallback) {
            const YAML::Node node = element.data[name];
            // Missing properties retain the same defaults as live instantiation.
            return node ? node.as<Vector3>() : fallback;
        }
    }

    std::optional<glm::mat4> RealmDesignerPanel::Pimpl::get_world_matrix(const EntityArchetype& archetype) {
        glm::mat4 world(1.0f);
        std::unordered_set<SimpleGuid> visited;
        const EntityArchetype* current = &archetype;
        while (current) {
            // A partially edited hierarchy must not recurse indefinitely.
            if (!visited.insert(current->id).second) return std::nullopt;

            const auto transform = std::find_if(current->elements.begin(), current->elements.end(),
                [](const ElementArchetype& element) { return element.type_name == "Transform"; });
            if (transform != current->elements.end()) {
                const auto p = authored_vector(*transform, "position", Vector3(0,0,0));
                const auto r = authored_vector(*transform, "rotation", Vector3(0,0,0));
                const auto scale = authored_vector(*transform, "scale", Vector3(1,1,1));
                glm::mat4 local;
                ImGuizmo::RecomposeMatrixFromComponents(glm::value_ptr(p.to_glm()), glm::value_ptr(r.to_glm()), glm::value_ptr(scale.to_glm()), glm::value_ptr(local));
                world = local * world;
            }
            // A transform-less intermediate parent contributes identity locally,
            // but does not discard the remaining ancestors.
            if (!current->parent_id.is_valid()) break;
            current = context->editor_realm_manager->get_archetype(current->parent_id);
        }
        return world;
    }

    std::optional<glm::mat4> RealmDesignerPanel::Pimpl::get_picking_box(const EntityArchetype& archetype, const ElementArchetype& collider, glm::vec3& half_extents) {
        std::optional<glm::mat4> model;
        try {
            model = get_world_matrix(archetype);
            if (model) {
                half_extents = authored_vector(collider, "size", Vector3(1,1,1)).to_glm() * 0.5f;
            }
        } catch (const YAML::Exception&) {
            // Invalid authored geometry is not a selectable box. Continue
            // testing other entities without mutating their YAML or preview.
            model.reset();
        }
        return model;
    }

    // --- Implementation of Archetype Helper Functions ---
    EntityArchetype* RealmDesignerPanel::Pimpl::get_selected_archetype() {
        if (!context || !context->editor_realm_manager || !context->selected_entity_id.is_valid()) {
            return nullptr;
        }
        return context->editor_realm_manager->get_archetype(context->selected_entity_id);
    }


    // --- Implementation of Archetype Helper Functions End ---



    void RealmDesignerPanel::Pimpl::update_camera_and_buttons() {
        // --- Camera Control Logic ---
        bool camera_can_move = false;
        // This logic determines if the viewport is focused and not locked
        if (!is_locked &&
            ImGui::IsWindowFocused(ImGuiFocusedFlags_RootWindow) && 
            ImGui::IsWindowHovered(ImGuiHoveredFlags_RootWindow)) {
            camera_can_move = true;
        }
        context->editor_camera->set_mouse_inside_scene(camera_can_move);

        // --- Panel UI Button Logic ---
        draw_lock_button();
        draw_gizmo_toolbar();
    }



    namespace {
        // Every successful Begin call requires End, including collapsed windows,
        // early returns and exceptions from deferred synchronization callbacks.
        struct DesignerWindowScope {
            ~DesignerWindowScope() {
                ImGui::End();
                ImGui::PopStyleVar();
            }
        };
    }
    
    // End of YAML PATHWAYS Helper methods


    // MODIFIED: This is now the single entry point for interactions.
    void RealmDesignerPanel::Pimpl::handle_input() {
        ImVec2 min_bound = ImGui::GetItemRectMin();
        ImVec2 max_bound = ImGui::GetItemRectMax();

        if (!is_locked) {
            /* if (context->data_mode == EditorDataMode::Live) {
                Entity* selected_entity = context->active_scene ? context->active_scene->get_entity_by_id(context->selected_entity_id) : nullptr;
                if (selected_entity) {
                    // handle_gizmos_for_live_entity(context->editor_camera, selected_entity);
                }
            }
            else */
            if (context->data_mode == EditorDataMode::Yaml) {
                // In YAML mode, we don't need to pass an entity pointer.
                handle_gizmos_for_archetype(context->editor_camera);                
            }
        }

        if (ImGui::IsItemHovered() && !EntitySelectedEvent::block_selection && !is_locked) {
            handle_mouse_picking(min_bound, max_bound);
        }
        
        // --- NEW: Handle the 'F' to Focus keyboard shortcut ---
        // We check if the window is focused so this shortcut only applies to this panel.
        if (!is_locked && ImGui::IsWindowFocused(ImGuiFocusedFlags_AnyWindow)) {
            if (!context->is_editing_property && ImGui::IsKeyPressed(ImGuiKey_F)) {
                // Check if there is a selected entity
                if (context->selected_entity_id.is_valid()) {
                    Entity* selected_entity = nullptr;

                    // Find the selected entity in the correct scene (Preview or Live)
                    if (context->data_mode == EditorDataMode::Yaml && context->preview_realm) {
                        selected_entity = context->preview_realm->get_entity_by_id(context->selected_entity_id);
                    }
                    /*
                    else if (context->data_mode == EditorDataMode::Live) {
                        if (context->active_scene) {
                            selected_entity = context->active_scene->get_entity_by_id(context->selected_entity_id);
                        }
                    }
                    */


                    if (selected_entity) {
                        if (Transform* transform = selected_entity->get_transform()) {
                            context->editor_camera->focus_on(transform, 3.0f);
                        }
                    }
                }
            }
        }
    }

    


  

    // MODIFIED: The main update loop now calls the new handle_input function.
    void RealmDesignerPanel::release_render_target() {
        if (pimpl->framebuffer_id==0) return;
        if (!pimpl->context || !pimpl->context->init_context) return;
        auto* targets=dynamic_cast<IRenderTargetProvider*>(pimpl->context->init_context->renderer);
        if (!targets) return;
        targets->delete_framebuffer(pimpl->framebuffer_id);
        pimpl->framebuffer_id=0;
        reset_realm_interaction();
    }

    void RealmDesignerPanel::reset_realm_interaction() noexcept {
        pimpl->selected_entity_id = SimpleGuid::invalid();
        pimpl->is_panel_focused_this_frame = false;
        pimpl->planar_authoring_incomplete = false;
        EntitySelectedEvent::block_selection = false;
    }

    void RealmDesignerPanel::on_gui_update() {
        // The gizmo owns this transient selection block for the current frame.
        // A hidden/locked viewport, missing framebuffer, or missing selection
        // must not retain the previous frame's hover/drag state.
        EntitySelectedEvent::block_selection = false;
        if (!pimpl->is_visible || !pimpl->context || !pimpl->context->init_context || !pimpl->icon_manager || !pimpl->context->editor_camera) return;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        const bool draw_contents = ImGui::Begin("Realm Designer", &pimpl->is_visible);
        const DesignerWindowScope window_scope;
        if (draw_contents) {
            auto* renderer = dynamic_cast<IRenderTargetProvider*>(pimpl->context->init_context->renderer);
            if (!renderer) return;

            // --- Scene Preparation ---
            if (pimpl->context->data_mode == EditorDataMode::Yaml) {
                // --- Process the sync queue ---
                if (!pimpl->context->sync_queue.empty()) {
                    // Detach this frame's batch before invoking callbacks.
                    // Newly enqueued synchronization work belongs to the next frame.
                    auto pending = std::move(pimpl->context->sync_queue);
                    pimpl->context->sync_queue.clear();
                    for (const auto& command : pending) {
                        command();
                    }
                }
                // --- TEST CODE COMMENTING OUT ---
                /*
                // 1. Check if the realm data has changed.
                if (pimpl->context->realm_is_dirty) {
                    Scene* preview_scene = pimpl->context->preview_scene.get();
                    auto& realm_archetypes = pimpl->context->current_realm;
                    preview_scene->clear_all_entities();
                    if (!realm_archetypes.empty()) {
                        
                        ArchetypeInstantiator::instantiate_realm(realm_archetypes, preview_scene, *pimpl->context->init_context);
                    }
                    // 3. Clear the flag so this doesn't run again.
                    pimpl->context->realm_is_dirty = false;
                }
                */
               // --- END TEST CODE COMMENTNG OUT ---
            }
            

            pimpl->update_camera_and_buttons();
            if (!pimpl->update_viewport(renderer)) {
                pimpl->context->editor_camera->set_mouse_inside_scene(false);
                ImGui::TextUnformatted("Designer viewport unavailable");
                return;
            }

            if (pimpl->framebuffer_id != 0) {
                ImTextureID tex_id = renderer->get_framebuffer_texture_id(pimpl->framebuffer_id);
                if (tex_id != 0) {
                    ImGui::Image(tex_id, pimpl->viewport_size, ImVec2(0, 1), ImVec2(1, 0));
                    const auto image_min = ImGui::GetItemRectMin();
                    // This single call now handles everything.
                    pimpl->handle_input();
                    if (pimpl->context->project_config.rendering_settings.intent == ProjectRenderingIntent::Planar2D &&
                        pimpl->planar_authoring_incomplete) {
                        // Overlay the notice rather than changing the image's input rectangle.
                        ImGui::GetWindowDrawList()->AddText(
                            ImVec2(image_min.x + 8, image_min.y + 8),
                            IM_COL32(255, 210, 80, 255), "Planar content incomplete - check Realm Portal");
                    }
                }
            }
        }
    }



    

    void RealmDesignerPanel::Pimpl::draw_lock_button() {
        const IconInfo& lock_icon = is_locked ? 
            icon_manager->get_icon_by_name("Panel Locked") :
            icon_manager->get_icon_by_name("Panel Unlocked");

        ImVec4 tint_color = is_locked ? ImVec4(0.50f, 0.0f, 0.0f, 1.0f) : ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        if (ImGui::ImageButton("##PanelLockBtn", lock_icon.texture_id, ImVec2(16, 16), 
                            ImVec2(0,0), ImVec2(1,1), ImVec4(0,0,0,0), tint_color)) {
            is_locked = !is_locked;
        }
    }


    void RealmDesignerPanel::Pimpl::draw_gizmo_toolbar() {
        if (ImGui::RadioButton("Translate", CurrentGizmoOperation == ImGuizmo::TRANSLATE))
            CurrentGizmoOperation = ImGuizmo::TRANSLATE;
        ImGui::SameLine();
        if (ImGui::RadioButton("Rotate", CurrentGizmoOperation == ImGuizmo::ROTATE))
            CurrentGizmoOperation = ImGuizmo::ROTATE;
        ImGui::SameLine();
        if (ImGui::RadioButton("Scale", CurrentGizmoOperation == ImGuizmo::SCALE))
            CurrentGizmoOperation = ImGuizmo::SCALE;

        if (!is_locked && !context->is_editing_property) {
            if (ImGui::IsKeyPressed(ImGuiKey_W) && ImGui::IsWindowHovered()) CurrentGizmoOperation = ImGuizmo::TRANSLATE;
            if (ImGui::IsKeyPressed(ImGuiKey_E) && ImGui::IsWindowHovered()) CurrentGizmoOperation = ImGuizmo::ROTATE;
            if (ImGui::IsKeyPressed(ImGuiKey_R) && ImGui::IsWindowHovered()) CurrentGizmoOperation = ImGuizmo::SCALE;
        }
    }


    bool RealmDesignerPanel::Pimpl::update_viewport(IRenderTargetProvider* renderer) {
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const double max_dimension = (std::numeric_limits<int>::max)();
        if (!std::isfinite(available.x) || !std::isfinite(available.y) ||
            available.x < 1 || available.y < 1 ||
            available.x > max_dimension || available.y > max_dimension) return false;
        const int width = static_cast<int>(available.x);
        const int height = static_cast<int>(available.y);
        if (framebuffer_id != 0 && width == viewport_size.x && height == viewport_size.y)
            return true;

        // Do not discard the last usable target or publish a new camera aspect
        // until allocation succeeds. Unchanged requested size can retry.
        const auto replacement = renderer->create_framebuffer(width, height);
        if (replacement == 0) return false;
        if (framebuffer_id != 0 && framebuffer_id != replacement)
            renderer->delete_framebuffer(framebuffer_id);
        framebuffer_id = replacement;
        viewport_size = ImVec2(static_cast<float>(width), static_cast<float>(height));
        if (context->editor_camera)
            context->editor_camera->set_viewport_size(width, height);
        return true;
    }


    


    /*
    void RealmDesignerPanel::Pimpl::handle_gizmos_for_live_entity(EditorCamera* camera, Entity* selected_entity) {
        if (is_locked || !selected_entity || selected_entity->is_purged()) return;

        ImGuizmo::SetOrthographic(false);
        ImGuizmo::SetDrawlist();
        
        // Set viewport rect
        ImVec2 viewport_min = ImGui::GetItemRectMin();
        ImVec2 viewport_max = ImGui::GetItemRectMax();
        ImGuizmo::SetRect(viewport_min.x, viewport_min.y, 
                        viewport_max.x - viewport_min.x, 
                        viewport_max.y - viewport_min.y);

        // Get matrices
        const glm::mat4& camera_view = camera->get_view_matrix();
        const glm::mat4& camera_projection = camera->get_projection_matrix();
        Transform* transform = selected_entity->get_transform();
        
        // Get the world matrix of the entity
        glm::mat4 entity_matrix = transform->get_model_matrix();
        
        // Handle interaction
        bool manipulated = ImGuizmo::Manipulate(
            glm::value_ptr(camera_view),
            glm::value_ptr(camera_projection),
            CurrentGizmoOperation,
            ImGuizmo::LOCAL, // Always use local space for the gizmo
            glm::value_ptr(entity_matrix)
        );

        // Update transform if manipulated
        if (manipulated) {
            // For child entities, we need to convert the world matrix back to local space
            if (transform->get_parent()) {
                // Get parent's world matrix and its inverse
                glm::mat4 parent_matrix = transform->get_parent()->get_model_matrix();
                glm::mat4 parent_inverse = glm::inverse(parent_matrix);
                
                // Calculate the new local matrix
                glm::mat4 new_local_matrix = parent_inverse * entity_matrix;
                
                // Decompose the new local matrix
                glm::vec3 translation, rotation, scale;
                ImGuizmo::DecomposeMatrixToComponents(
                    glm::value_ptr(new_local_matrix),
                    glm::value_ptr(translation),
                    glm::value_ptr(rotation),
                    glm::value_ptr(scale)
                );
                
                // Apply the local transform
                transform->set_position(Vector3(translation.x, translation.y, translation.z));
                transform->set_scale(Vector3(scale.x, scale.y, scale.z));
                
                // Handle rotation based on entity type
                if (selected_entity->get_element<RenderableElement3D>()) {
                    transform->set_rotation(rotation.x, rotation.y, rotation.z);
                } else if (selected_entity->get_element<RenderableElement2D>()) {
                    transform->set_rotation(0.0f, 0.0f, rotation.z);
                } else {
                    transform->set_rotation(rotation.x, rotation.y, rotation.z);
                }
            } else {
                // For root entities, decompose directly
                glm::vec3 translation, rotation, scale;
                ImGuizmo::DecomposeMatrixToComponents(
                    glm::value_ptr(entity_matrix),
                    glm::value_ptr(translation),
                    glm::value_ptr(rotation),
                    glm::value_ptr(scale)
                );
                
                transform->set_position(Vector3(translation.x, translation.y, translation.z));
                transform->set_scale(Vector3(scale.x, scale.y, scale.z));
                
                if (selected_entity->get_element<RenderableElement3D>()) {
                    transform->set_rotation(rotation.x, rotation.y, rotation.z);
                } else if (selected_entity->get_element<RenderableElement2D>()) {
                    transform->set_rotation(0.0f, 0.0f, rotation.z);
                } else {
                    transform->set_rotation(rotation.x, rotation.y, rotation.z);
                }
            }
        }

        // Block selection when gizmo is active
        EntitySelectedEvent::block_selection = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
        
        // Set cursor
        if (ImGuizmo::IsOver()) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
    }
    */

    // NEW: The complete implementation for the Archetype gizmo handler.
    bool RealmDesignerPanel::Pimpl::planar_gizmo_mode() const {
        return context && context->editor_camera &&
            context->editor_camera->is_planar_authoring_mode() &&
            context->project_config.rendering_settings.intent == ProjectRenderingIntent::Planar2D;
    }

    ImGuizmo::OPERATION RealmDesignerPanel::Pimpl::effective_gizmo_operation() const {
        if (!planar_gizmo_mode()) return CurrentGizmoOperation;
        if (CurrentGizmoOperation == ImGuizmo::TRANSLATE)
            return ImGuizmo::TRANSLATE_X | ImGuizmo::TRANSLATE_Y;
        if (CurrentGizmoOperation == ImGuizmo::ROTATE) return ImGuizmo::ROTATE_Z;
        return ImGuizmo::SCALE_X | ImGuizmo::SCALE_Y;
    }

    namespace {
        bool finite_gizmo_matrix(const glm::mat4& matrix) {
            for (int c=0;c<4;++c) for(int r=0;r<4;++r)
                if (!std::isfinite(matrix[c][r])) return false;
            return true;
        }

        bool finite_gizmo_vector(const Vector3& v) {
            return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
        }

        // A proxy avoids decomposing the signed/sheared live model in ImGuizmo.
        // Translation is world XY; rotation and scale are local authored axes
        // under an orientation-preserving XY similarity parent only.
        struct PlanarGizmoProxy {
            glm::mat4 matrix{1.0f};
            glm::dmat2 parent_xy{1.0};
        };

        std::optional<PlanarGizmoProxy> planar_gizmo_proxy(const Transform& transform,
                                                            ImGuizmo::OPERATION operation) {
            const auto world=transform.get_model_matrix();
            if (!finite_gizmo_matrix(world) || !finite_gizmo_vector(transform.get_position()) ||
                !finite_gizmo_vector(transform.get_rotation()) || !finite_gizmo_vector(transform.get_scale()))
                return std::nullopt;
            PlanarGizmoProxy proxy;
            // The planar gizmo shares the sprite presentation plane.
            // Writeback uses XY delta/basis only and preserves authored Z.
            proxy.matrix[3]=glm::vec4(world[3].x,world[3].y,0.0f,world[3].w);
            double parent_angle=0;
            if (const auto* parent=transform.get_parent()) {
                const auto p=parent->get_model_matrix();
                if (!finite_gizmo_matrix(p)) return std::nullopt;
                // XY changes must not affect local/world Z through a tilted parent.
                for (int i=0;i<2;++i) {
                    const auto axis=glm::dvec3(p[i]);
                    if (std::abs(axis.z)>1e-6*glm::length(axis)) return std::nullopt;
                }
                const auto z=glm::dvec3(p[2]);
                if (glm::length(glm::dvec2(z))>1e-6*glm::length(z) || z.z==0) return std::nullopt;
                proxy.parent_xy=glm::dmat2(glm::dvec2(p[0]),glm::dvec2(p[1]));
                const double det=glm::determinant(proxy.parent_xy);
                const double x=glm::length(proxy.parent_xy[0]), y=glm::length(proxy.parent_xy[1]);
                if (!std::isfinite(det) || x<=0 || y<=0 || std::abs(det)<=1e-6*x*y) return std::nullopt;
                if (operation!=ImGuizmo::TRANSLATE) {
                    if (det<=0 || std::abs(x-y)>1e-5*(std::max)(x,y) ||
                        std::abs(glm::dot(proxy.parent_xy[0],proxy.parent_xy[1]))>1e-5*x*y)
                        return std::nullopt;
                    parent_angle=std::atan2(proxy.parent_xy[0].y,proxy.parent_xy[0].x);
                }
            }
            if (operation!=ImGuizmo::TRANSLATE) {
                const auto& r=transform.get_rotation();
                const auto& s=transform.get_scale();
                // Never silently flatten an authored tilt or revive a zero axis.
                if (std::abs(std::remainder(r.x,360.f))>1e-5f ||
                    std::abs(std::remainder(r.y,360.f))>1e-5f ||
                    std::abs(s.x)<1e-6f || std::abs(s.y)<1e-6f) return std::nullopt;
                const double angle=parent_angle+glm::radians(double(std::remainder(r.z,360.f)));
                const float co=float(std::cos(angle)), si=float(std::sin(angle));
                // Positive proxy axes; authored signs are preserved on writeback.
                proxy.matrix[0]=glm::vec4(co,si,0,0)*std::abs(s.x);
                proxy.matrix[1]=glm::vec4(-si,co,0,0)*std::abs(s.y);
            }
            return proxy;
        }
    }

    void RealmDesignerPanel::Pimpl::apply_planar_gizmo(Transform& transform,
        const EntityArchetype& owner, const glm::mat4& matrix, SimpleGuid transform_id) {
        if (!transform_id.is_valid() || !finite_gizmo_matrix(matrix) ||
            context->is_editing_property || !owner.is_visible) return;
        const auto proxy=planar_gizmo_proxy(transform,CurrentGizmoOperation);
        if (!proxy) return;
        const char* property=nullptr;
        Vector3 value;
        if (CurrentGizmoOperation==ImGuizmo::TRANSLATE) {
            const glm::dvec2 delta=glm::dvec2(matrix[3])-glm::dvec2(proxy->matrix[3]);
            const glm::dvec2 local=glm::inverse(proxy->parent_xy)*delta;
            value=transform.get_position();
            value.x+=float(local.x);value.y+=float(local.y);
            if (!finite_gizmo_vector(value) || value==transform.get_position()) return;
            transform.set_position(value);
            property="position";
        } else {
            const glm::dvec2 x(matrix[0]), y(matrix[1]);
            const double lx=glm::length(x), ly=glm::length(y);
            if (lx<1e-6 || ly<1e-6 || std::abs(matrix[0].z)>1e-5*lx ||
                std::abs(matrix[1].z)>1e-5*ly ||
                glm::determinant(glm::dmat2(x,y))<=0 ||
                std::abs(glm::dot(x,y))>1e-5*lx*ly) return;
            const glm::dvec2 old_x(proxy->matrix[0]), old_y(proxy->matrix[1]);
            if (CurrentGizmoOperation==ImGuizmo::ROTATE) {
                const double angle=std::atan2(old_x.x*x.y-old_x.y*x.x,glm::dot(old_x,x));
                value=transform.get_rotation();
                value.z+=float(glm::degrees(angle));
                if (!finite_gizmo_vector(value) || value==transform.get_rotation()) return;
                transform.set_rotation(value);
                property="rotation";
            } else if (CurrentGizmoOperation==ImGuizmo::SCALE) {
                // Reject rotation/reflection in a scale edit; preserve authored
                // reflection signs and the untouched Z magnitude.
                const double rx=glm::dot(x,old_x)/glm::dot(old_x,old_x);
                const double ry=glm::dot(y,old_y)/glm::dot(old_y,old_y);
                if (rx<=0 || ry<=0 || glm::length(x-rx*old_x)>1e-5*lx ||
                    glm::length(y-ry*old_y)>1e-5*ly) return;
                value=transform.get_scale();
                value.x*=float(rx);value.y*=float(ry);
                if (!finite_gizmo_vector(value) || std::abs(value.x)<1e-6f ||
                    std::abs(value.y)<1e-6f || value==transform.get_scale()) return;
                transform.set_scale(value);
                property="scale";
            }
        }
        if (property) context->event_manager->dispatch(std::make_unique<PropertyValueChangedEvent>(
            owner.id,transform_id,"Transform",property,value));
    }

    void RealmDesignerPanel::Pimpl::handle_gizmos_for_archetype(EditorCamera* camera) {
    EntityArchetype* selected_archetype = get_selected_archetype();
    if (is_locked || !selected_archetype || !context->preview_realm || !camera) return;

    // --- STEP 1: GET THE LIVE ENTITY AND ITS TRANSFORM ---
    Entity* live_entity = context->preview_realm->get_entity_by_id(selected_archetype->id);
    if (!live_entity) return;
    
    Transform* live_transform = live_entity->get_transform();
    if (!live_transform) return;

    // --- SETUP IMGUIZMO (Now correctly handles Orthographic mode) ---
    ImGuizmo::SetOrthographic(camera->get_projection_mode() == ProjectionMode::Orthographic);
    ImGuizmo::SetDrawlist();
    ImVec2 viewport_min = ImGui::GetItemRectMin();
    ImVec2 viewport_max = ImGui::GetItemRectMax();
    ImGuizmo::SetRect(viewport_min.x, viewport_min.y, viewport_max.x - viewport_min.x, viewport_max.y - viewport_min.y);

    const glm::mat4& camera_view = camera->get_view_matrix();
    const glm::mat4& camera_projection = camera->get_projection_matrix();

    // Use an independent positive-axis proxy for explicit planar edits.
    glm::mat4 entity_world_matrix = live_transform->get_model_matrix();
    const bool planar=planar_gizmo_mode();
    if (planar) {
        if (context->is_editing_property || live_entity->is_purged() ||
            !live_entity->is_visible() || !selected_archetype->is_visible ||
            !selected_archetype->get_primary_transform_id().is_valid()) return;
        const auto proxy=planar_gizmo_proxy(*live_transform,CurrentGizmoOperation);
        if (!proxy) {
            ImGui::GetWindowDrawList()->AddText(ImVec2(viewport_min.x+8,viewport_min.y+24),
                IM_COL32(255,190,80,255),"Planar gizmo unavailable - use spatial mode or Inspector");
            return;
        }
        entity_world_matrix=proxy->matrix;
    }

    // --- STEP 2: MANIPULATE THE LIVE TRANSFORM'S MATRIX ---
    const glm::vec2 input_xy(entity_world_matrix[3]);
    const bool manipulated=ImGuizmo::Manipulate(glm::value_ptr(camera_view), glm::value_ptr(camera_projection),
        effective_gizmo_operation(), planar && CurrentGizmoOperation==ImGuizmo::SCALE ? ImGuizmo::LOCAL : ImGuizmo::WORLD,
        glm::value_ptr(entity_world_matrix));

    // ImGuizmo's translation return value compares consecutive incremental
    // deltas, not the input and output positions. Equal mouse steps can return
    // false while still writing a new matrix. Consume the actual planar XY
    // change; the existing writeback validates it and suppresses no-op events.
    const bool changed=planar && CurrentGizmoOperation==ImGuizmo::TRANSLATE
        ? glm::vec2(entity_world_matrix[3])!=input_xy
        : manipulated;
    if (changed) {
        apply_gizmo_matrix(entity_world_matrix);
    }
    
    EntitySelectedEvent::block_selection = ImGuizmo::IsOver() || ImGuizmo::IsUsing();
    if (ImGuizmo::IsOver()) { ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); }
}




    void RealmDesignerPanel::Pimpl::apply_gizmo_matrix(const glm::mat4& matrix) {
        if (is_locked || !context || context->data_mode != EditorDataMode::Yaml ||
            !context->preview_realm || !context->event_manager) return;
        auto* selected_archetype = get_selected_archetype();
        if (!selected_archetype) return;
        auto* live_entity = context->preview_realm->get_entity_by_id(selected_archetype->id);
        if (!live_entity) return;
        auto* live_transform = live_entity->get_transform();
        if (!live_transform) return;
        if (planar_gizmo_mode()) {
            if (live_entity->is_purged() || !live_entity->is_visible()) return;
            const auto id=selected_archetype->get_primary_transform_id();
            const auto* authored=selected_archetype->get_element_by_id(id);
            if (!authored || authored->type_name!="Transform" || live_transform->get_id()!=id) return;
            apply_planar_gizmo(*live_transform,*selected_archetype,matrix,id);
            return;
        }
        // Decompose the newly manipulated world matrix
        glm::vec3 new_world_pos, new_world_rot_deg, new_world_scale;
        ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(matrix), glm::value_ptr(new_world_pos), glm::value_ptr(new_world_rot_deg), glm::value_ptr(new_world_scale));
        
        // --- STEP 3: UPDATE THE LIVE TRANSFORM ---
        live_transform->set_world_position(Vector3(new_world_pos.x, new_world_pos.y, new_world_pos.z));
        live_transform->set_world_rotation(Vector3(new_world_rot_deg.x, new_world_rot_deg.y, new_world_rot_deg.z));
        live_transform->set_world_scale(Vector3(new_world_scale.x, new_world_scale.y, new_world_scale.z));
        
        // --- STEP 4: SYNC BACK TO ARCHETYPE VIA EVENTS ---
        ElementArchetype* transform_arch = selected_archetype->get_element_by_id(selected_archetype->get_primary_transform_id());
        if (transform_arch) {
            
            context->event_manager->dispatch(
                std::make_unique<PropertyValueChangedEvent>(
                selected_archetype->id,
                 transform_arch->id,
                 "Transform",
                 "position", 
                 live_transform->get_position())
            );

            
            context->event_manager->dispatch(
                std::make_unique<PropertyValueChangedEvent>(
                selected_archetype->id,
                 transform_arch->id,
                 "Transform",
                 "rotation",
                 live_transform->get_rotation()
                )
            );

            
            context->event_manager->dispatch(
                std::make_unique<PropertyValueChangedEvent>(
                selected_archetype->id,
                 transform_arch->id,
                 "Transform",
                 "scale",
                 live_transform->get_scale()
                )
            );
        }
    }

#ifdef SALIX_TESTS_ENABLED
    void RealmDesignerPanel::apply_gizmo_matrix_for_testing(const glm::mat4& matrix) { pimpl->apply_gizmo_matrix(matrix); }
    int RealmDesignerPanel::get_gizmo_operation_for_testing() const { return static_cast<int>(pimpl->CurrentGizmoOperation); }
    int RealmDesignerPanel::get_effective_gizmo_operation_for_testing() const { return static_cast<int>(pimpl->effective_gizmo_operation()); }
    void RealmDesignerPanel::set_gizmo_operation_for_testing(int operation) {
        if (operation==ImGuizmo::TRANSLATE || operation==ImGuizmo::ROTATE || operation==ImGuizmo::SCALE)
            pimpl->CurrentGizmoOperation=static_cast<ImGuizmo::OPERATION>(operation);
    }
    void RealmDesignerPanel::begin_gizmo_frame_for_testing() { ImGuizmo::BeginFrame(); }
    void RealmDesignerPanel::reset_gizmo_for_testing() { ImGuizmo::Enable(false); ImGuizmo::Enable(true); }
    bool RealmDesignerPanel::is_gizmo_over_for_testing() const { return ImGuizmo::IsOver(); }
    bool RealmDesignerPanel::is_gizmo_using_for_testing() const { return ImGuizmo::IsUsing(); }
#endif

    void RealmDesignerPanel::Pimpl::handle_mouse_picking(const ImVec2& viewport_min, const ImVec2& viewport_max) {
        if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            return;
        }

        pick_at(ImGui::GetMousePos(), viewport_min, viewport_max, ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left));
    }

    void RealmDesignerPanel::Pimpl::pick_at(const ImVec2& mouse_pos, const ImVec2& viewport_min, const ImVec2& viewport_max, bool double_click) {
        if (!context || !context->editor_camera || !context->editor_realm_manager || !context->preview_realm) return;
        if (viewport_max.x <= viewport_min.x || viewport_max.y <= viewport_min.y) return;
        const ImVec2 pick_size(viewport_max.x-viewport_min.x, viewport_max.y-viewport_min.y);
        const bool planar = context->editor_camera->is_planar_authoring_mode() &&
                            context->project_config.rendering_settings.intent == ProjectRenderingIntent::Planar2D &&
                            context->data_mode == EditorDataMode::Yaml;
        if (planar) {
            if (!std::isfinite(pick_size.x) || !std::isfinite(pick_size.y) ||
                !std::isfinite(mouse_pos.x) || !std::isfinite(mouse_pos.y) ||
                mouse_pos.x < viewport_min.x || mouse_pos.x > viewport_max.x ||
                mouse_pos.y < viewport_min.y || mouse_pos.y > viewport_max.y) return;
        } else {
            viewport_size = pick_size; // Retain existing spatial behavior.
        }
        float closest_hit_distance = FLT_MAX;
        SimpleGuid closest_hit_id = SimpleGuid::invalid();
        if (planar) {
            const glm::dvec2 ndc(2.0*(mouse_pos.x-viewport_min.x)/pick_size.x-1.0,
                                1.0-2.0*(mouse_pos.y-viewport_min.y)/pick_size.y);
            closest_hit_id=pick_planar_sprite(ndc);
        }

        // Non-sprite entities retain authored collider selection. A sprite
        // owner never falls back to an unrelated automatic BoxCollider.
        if (!closest_hit_id.is_valid() && context->editor_camera->get_projection_mode() == ProjectionMode::Orthographic) {
            // --- ORTHOGRAPHIC MODE: 2D Screen-Space Check ---

            const glm::mat4& view = context->editor_camera->get_view_matrix();
            const glm::mat4& proj = context->editor_camera->get_projection_matrix();

            for (const auto& archetype : context->editor_realm_manager->get_realm()) {
                if (planar) {
                    auto* live=context->preview_realm->get_entity_by_id(archetype.id);
                    if (!archetype.is_visible || !live || live->is_purged() || !live->is_visible() ||
                        !live->get_elements_by_type_name("Sprite2D").empty()) continue;
                    bool authored_sprite=false;
                    for (const auto& element:archetype.elements)
                        if (element.type_name=="Sprite2D") authored_sprite=true;
                    if (authored_sprite) continue;
                }
                const ElementArchetype* collider_archetype = nullptr;
                for (const auto& element : archetype.elements) {
                    if (element.type_name == "BoxCollider" && (!planar || element.is_visible)) {
                        collider_archetype = &element;
                        break;
                    }
                }

                if (collider_archetype) {
                    if (planar) {
                        auto* live=context->preview_realm->get_entity_by_id(archetype.id);
                        auto* collider=live->get_element<BoxCollider>();
                        if (!collider || !collider->is_visible()) continue;
                    }
                    glm::vec3 half_extents;
                    const auto box = get_picking_box(archetype, *collider_archetype, half_extents);
                    if (!box) continue;
                    const glm::mat4& model_matrix = *box;

                    // Define the 8 corners of the bounding box
                    glm::vec3 corners[8] = {
                        {-half_extents.x, -half_extents.y, -half_extents.z}, {half_extents.x, -half_extents.y, -half_extents.z},
                        {half_extents.x,  half_extents.y, -half_extents.z}, {-half_extents.x,  half_extents.y, -half_extents.z},
                        {-half_extents.x, -half_extents.y,  half_extents.z}, {half_extents.x, -half_extents.y,  half_extents.z},
                        {half_extents.x,  half_extents.y,  half_extents.z}, {-half_extents.x,  half_extents.y,  half_extents.z}
                    };

                    // Project all 8 corners to screen space to find the 2D bounding box
                    ImVec2 screen_min(FLT_MAX, FLT_MAX);
                    ImVec2 screen_max(-FLT_MAX, -FLT_MAX);
                    float avg_depth = 0.0f;
                    float min_depth = FLT_MAX, max_depth = -FLT_MAX;
                    bool valid = true;

                    for(int i = 0; i < 8; ++i) {
                        glm::vec4 clip_pos = proj * view * model_matrix * glm::vec4(corners[i], 1.0f);
                        glm::vec3 ndc_pos = glm::vec3(clip_pos) / clip_pos.w;
                        if (planar && (!std::isfinite(ndc_pos.x) || !std::isfinite(ndc_pos.y) || !std::isfinite(ndc_pos.z))) {
                            valid=false; break;
                        }
                        min_depth=(std::min)(min_depth,ndc_pos.z);
                        max_depth=(std::max)(max_depth,ndc_pos.z);
                        
                        ImVec2 screen_pos;
                        screen_pos.x = viewport_min.x + (ndc_pos.x + 1.0f) * 0.5f * pick_size.x;
                        screen_pos.y = viewport_min.y + (1.0f - ndc_pos.y) * 0.5f * pick_size.y;
                        
                        screen_min.x = std::min(screen_min.x, screen_pos.x);
                        screen_min.y = std::min(screen_min.y, screen_pos.y);
                        screen_max.x = std::max(screen_max.x, screen_pos.x);
                        screen_max.y = std::max(screen_max.y, screen_pos.y);
                        avg_depth += ndc_pos.z;
                    }

                    if (planar && (!valid || min_depth>1 || max_depth< -1)) continue;
                    // Check if the mouse is inside this 2D screen-space rectangle
                    if (mouse_pos.x >= screen_min.x && mouse_pos.x <= screen_max.x &&
                        mouse_pos.y >= screen_min.y && mouse_pos.y <= screen_max.y) {
                        
                        // If it is, check if it's closer than the previous closest hit
                        if (avg_depth < closest_hit_distance) {
                            closest_hit_distance = avg_depth;
                            closest_hit_id = archetype.id;
                        }
                    }
                }
            }
        } else if (!closest_hit_id.is_valid()) {
            // --- PERSPECTIVE MODE: 3D Raycasting (Existing, correct logic) ---
            Ray world_ray = Raycast::CreateRayFromScreen(context->editor_camera, mouse_pos, viewport_min, viewport_size);
            last_picking_ray = world_ray;

            for (const auto& archetype : context->editor_realm_manager->get_realm()) {
                const ElementArchetype* transform_archetype = nullptr;
                const ElementArchetype* collider_archetype = nullptr;
                for (const auto& element : archetype.elements) {
                    if (element.type_name == "Transform") transform_archetype = &element;
                    if (element.type_name == "BoxCollider") collider_archetype = &element;
                }
                if (transform_archetype && collider_archetype) {
                    glm::vec3 half_extents;
                    const auto box = get_picking_box(archetype, *collider_archetype, half_extents);
                    if (!box) continue;
                    const glm::mat4& model_matrix = *box;
                    float distance = 0.0f;
                    if (Raycast::IntersectsOBB(world_ray, model_matrix, half_extents, distance)) {
                        if (distance < closest_hit_distance) {
                            closest_hit_distance = distance;
                            closest_hit_id = archetype.id;
                        }
                    }
                }
            }
        }

        // --- Fire the selection event (This is the same for both modes) ---
        if (context->event_manager) {
            context->selected_entity_id = closest_hit_id;
            context->selected_entity = context->preview_realm->get_entity_by_id(context->selected_entity_id);
            
            context->event_manager->dispatch(
                std::make_unique<EntitySelectedEvent>(closest_hit_id, context->selected_entity)
            );
        }
        
        if (double_click && closest_hit_id.is_valid()) {
            Entity* entity_to_focus = context->preview_realm->get_entity_by_id(closest_hit_id);
            if (entity_to_focus && entity_to_focus->get_transform()) {
                context->editor_camera->focus_on(entity_to_focus->get_transform(), 3.0f);
            }
        }
    }


#ifdef SALIX_TESTS_ENABLED
    void RealmDesignerPanel::pick_at_for_testing(const ImVec2& mouse, const ImVec2& min, const ImVec2& max, bool double_click) {
        pimpl->pick_at(mouse, min, max, double_click);
    }
#endif

    void RealmDesignerPanel::on_gui_render() {
        
    }


    void RealmDesignerPanel::on_render() {
        pimpl->planar_authoring_incomplete = false;
        if (!pimpl->is_visible || !pimpl->context || !pimpl->context->renderer || !pimpl->context->editor_camera || pimpl->framebuffer_id == 0) {
            return;
        }
        if (pimpl->context->data_mode == EditorDataMode::Live) {
            if (!pimpl->context->active_realm) return;
        }
        else if (pimpl->context->data_mode == EditorDataMode::Yaml) {
            if (!pimpl->context->preview_realm) return;
            
        }
        
        auto* renderer = dynamic_cast<IRenderer3D*>(pimpl->context->renderer);
        if (!renderer) return;
        auto* targets = dynamic_cast<IRenderTargetProvider*>(renderer);
        if (!targets) return;

        // 1. Prepare the render pass (state management)
        targets->begin_render_pass(pimpl->framebuffer_id);
        renderer->set_viewport(0, 0, (int)pimpl->viewport_size.x, (int)pimpl->viewport_size.y);
        renderer->set_active_camera(pimpl->context->editor_camera);       
        renderer->clear();

         
        const bool planar_authoring = pimpl->context->editor_camera->is_planar_authoring_mode();
        if (!planar_authoring) pimpl->draw_test_cube(renderer); // Spatial diagnostic only.
        pimpl->draw_scene(renderer); // draw 2D (in game gui/HUD elements).
        pimpl->draw_bounding_boxes(renderer);
        if (!planar_authoring) renderer->draw_line(
            pimpl->last_picking_ray.origin,
            pimpl->last_picking_ray.origin + pimpl->last_picking_ray.direction * 1000.0f, // A long line
            {1.0f, 1.0f, 0.0f, 1.0f} // Yellow
    );
        pimpl->draw_grid(renderer);
        targets->end_render_pass();
    }

    void RealmDesignerPanel::Pimpl::draw_scene(IRenderer3D* renderer) {
        Realm* active_realm = nullptr;
        if (context->data_mode == EditorDataMode::Yaml) { 
            active_realm = context->preview_realm.get();
        }
        

        if (!active_realm) return;

        if (context->project_config.rendering_settings.intent == ProjectRenderingIntent::Planar2D) {
            // Explicit authoring representation, not a gameplay pass or fallback.
            draw_planar_authoring_sprites(*active_realm, *renderer);
            return;
        }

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
            glm::mat4 entity_model_matrix = transform->get_model_matrix();

            if (sprite->use_entity_rotation) {
                // If TRUE, use the entity's full world matrix, including its rotation and scale.
                entity_model_matrix = transform->get_model_matrix();
            } else {
                // If FALSE, create a matrix from ONLY the entity's world position.
                // This makes the sprite a "billboard" that ignores the parent's rotation.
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
            // The order is important: Pivot Correction -> Scale -> Final Offset
            glm::mat4 local_sprite_matrix = glm::mat4(1.0f);
            local_sprite_matrix = glm::translate(local_sprite_matrix, glm::vec3(offset.x, offset.y, 0.0f));
            local_sprite_matrix = glm::rotate(local_sprite_matrix, glm::radians(local_rotation_deg), glm::vec3(0.0f, 0.0f, 1.0f));
            local_sprite_matrix = glm::scale(local_sprite_matrix, glm::vec3(scale_x, scale_y, 1.0f));
            
            // The pivot correction shifts the quad so the pivot point is at the origin before scaling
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
 

    std::vector<PlanarAuthoringJob> RealmDesignerPanel::Pimpl::collect_planar_authoring_jobs(Realm& realm, bool& incomplete) {
        const auto& settings = context->project_config.rendering_settings;
        if (!settings.is_valid()) {
            incomplete = true;
            return {};
        }
        // The Designer intentionally edits a sprite subset with spatial
        // overlays. Unsupported content remains editable, not silently
        // accepted as a compatible gameplay Realm.
        incomplete = !realm_has_only_planar_renderables(realm);
        std::vector<PlanarAuthoringJob> jobs;
        for (auto* entity : realm.get_entities()) {
            if (!entity || entity->is_purged() || !entity->is_visible()) continue;
            auto* transform = entity->get_transform();
            for (auto* element : entity->get_elements_by_type_name("Sprite2D")) {
                auto* sprite = dynamic_cast<Sprite2D*>(element);
                if (!sprite || !sprite->is_visible()) continue;
                if (typeid(*sprite) != typeid(Sprite2D) || !transform || sprite->get_owner() != entity) {
                    incomplete = true;
                    continue;
                }
                const auto resolved = resolve_planar_sprite(*sprite, *transform, settings.pixels_per_unit);
                if (!resolved) {
                    incomplete = true;
                    continue;
                }
                const auto& r = *resolved;
                // Adapt a centered resolved XY quad to the existing
                // spatial authoring camera. Reflect about its center for
                // UV flips; never reapply the pivot after reflection.
                // In top-down planar authoring, Z is not sprite visibility
                // or painter order. Spatial inspection retains world Z.
                // This is a presentation matrix, never a Transform write.
                const double sx = (r.flip == SpriteFlip::Horizontal || r.flip == SpriteFlip::Both) ? -1.0 : 1.0;
                const double sy = (r.flip == SpriteFlip::Vertical || r.flip == SpriteFlip::Both) ? -1.0 : 1.0;
                glm::mat4 model(1.0f);
                model[0] = glm::vec4(glm::vec2(r.unit_to_world[0] * sx), 0, 0);
                model[1] = glm::vec4(glm::vec2(r.unit_to_world[1] * sy), 0, 0);
                const float presentation_z = planar_gizmo_mode() ? 0.0f : transform->get_model_matrix()[3].z;
                model[3] = glm::vec4(glm::vec2(r.world_center), presentation_z, 1);
                const auto clamp = [](float value) { return (std::clamp)(value, 0.0f, 1.0f); };
                jobs.push_back({entity->get_id(), sprite->get_texture(), model,
                    Color{clamp(r.tint.r), clamp(r.tint.g), clamp(r.tint.b), clamp(r.tint.a)},
                    sprite->get_sorting_layer()});
            }
        }
        std::stable_sort(jobs.begin(), jobs.end(), [](const PlanarAuthoringJob& a, const PlanarAuthoringJob& b) {
            return a.layer < b.layer;
        });
        return jobs;
    }

    void RealmDesignerPanel::Pimpl::draw_planar_authoring_sprites(Realm& realm, IRenderer3D& renderer) {
        const auto jobs = collect_planar_authoring_jobs(realm, planar_authoring_incomplete);
        for (const auto& job : jobs)
            renderer.draw_sprite(job.texture, job.model, job.color);
    }

    SimpleGuid RealmDesignerPanel::Pimpl::pick_planar_sprite(const glm::dvec2& ndc) {
        bool incomplete = false; // Picking must not change render diagnostics.
        const auto jobs = collect_planar_authoring_jobs(*context->preview_realm, incomplete);
        const glm::mat4 vp = context->editor_camera->get_projection_matrix() *
                             context->editor_camera->get_view_matrix();
        // Reverse actual stable draw order. Sprite draws do not write depth.
        // This is geometric selection, not a texture-alpha readback.
        for (auto it=jobs.rbegin(); it!=jobs.rend(); ++it) {
            if (it->color.a <= 0) continue;
            const auto* authored = context->editor_realm_manager->get_archetype(it->owner);
            if (!authored || !authored->is_visible) continue;
            const glm::dmat4 clip(vp * it->model);
            const auto center = clip[3];
            if (!std::isfinite(center.w) || center.w <= 0 ||
                !std::isfinite(center.z) || std::abs(center.z)>center.w) continue;
            const glm::dmat2 basis(glm::dvec2(clip[0])/center.w,
                                   glm::dvec2(clip[1])/center.w);
            const double det=glm::determinant(basis);
            if (!std::isfinite(det) || det==0) continue;
            const glm::dvec2 local=glm::inverse(basis)*(ndc-glm::dvec2(center)/center.w);
            if (std::isfinite(local.x) && std::isfinite(local.y) &&
                std::abs(local.x)<=.5+1e-6 && std::abs(local.y)<=.5+1e-6)
                return it->owner;
        }
        return SimpleGuid::invalid();
    }

#ifdef SALIX_TESTS_ENABLED
    bool RealmDesignerPanel::has_incomplete_planar_content_for_testing() const {
        return pimpl->planar_authoring_incomplete;
    }
#endif

    void RealmDesignerPanel::on_event(IEvent& event) {
        if (!pimpl->context || !pimpl->context->init_context) return;
        // This switch statement cleanly dispatches the event to the correct handler.
        switch (event.get_event_type()) {
            case EventType::EditorPropertyValueChanged:
                pimpl->handle_property_value_changed_event(static_cast<PropertyValueChangedEvent&>(event));
                break;
            case EventType::EditorOnHierarchyChanged:
                pimpl->handle_hierarchy_changed_event(static_cast<OnHierarchyChangedEvent&>(event));
                break;
            case EventType::EditorOnRootEntityAdded:
                pimpl->handle_root_entity_added_event(static_cast<OnRootEntityAddedEvent&>(event));
                break;
            case EventType::EditorOnChildEntityAdded:
                pimpl->handle_child_entity_added_event(static_cast<OnChildEntityAddedEvent&>(event));
                break;
            case EventType::EditorOnEntityAdded:
                pimpl->handle_entity_added_event(static_cast<OnEntityAddedEvent&>(event));
                break;
            case EventType::EditorOnEntityPurged: 
                pimpl->handle_entity_purged_event(static_cast<OnEntityPurgedEvent&>(event));
                break;
            case EventType::EditorOnEntityFamilyAdded: 
                pimpl->handle_entity_family_added_event(static_cast<OnEntityFamilyAddedEvent&>(event));
                break;
            case EventType::EditorOnEntityFamilyPurged: 
                pimpl->handle_entity_family_purged_event(static_cast<OnEntityFamilyPurgedEvent&>(event));
                break;
            case EventType::EditorOnElementAdded:
                pimpl->handle_element_added_event(static_cast<OnElementAddedEvent&>(event));
                break;
            default:
                break;
        }
    }
    // Implementation of the Pimpl's Event handler methods ---

    void RealmDesignerPanel::Pimpl::handle_property_value_changed_event(const PropertyValueChangedEvent& e) {
        // 1. Initial safety checks.
        if (context->data_mode != EditorDataMode::Yaml || !context->preview_realm) {
            return;
        }

        Entity* entity_to_update = context->preview_realm->get_entity_by_id(e.entity_id);
        if (!entity_to_update) return;

        Element* element_to_update = entity_to_update->get_element_by_id(e.element_id);
        if (!element_to_update) return;

        const TypeInfo* type_info = ByteMirror::get_type_info(typeid(*element_to_update));
        if (!type_info) return;

        // 2. Apply the incoming property change to the live element.
        for (const auto& prop : ByteMirror::get_all_properties_for_type(type_info)) {
            if (prop.name == e.property_name) {
                if (prop.is_read_only || !prop.set_data) break;
                std::visit([&](auto&& arg) {
                    auto value_copy = arg;
                    prop.set_data(element_to_update, &value_copy);
                }, e.new_value);
                break;
            }
        }
        
        // 3. --- GENERIC RELOADER LOGIC ---
        // If the event indicates a reload is needed (e.g., a texture path changed)...
        if (e.requires_reload) {
            // ...call on_load() to allow the live element to update itself.
            element_to_update->on_load(*context->init_context);

            // Check if this element type has any "derived properties" that need to be synced back.
            if (!type_info->derived_properties.empty()) {
                // Loop through the names of the derived properties (e.g., "width", "height").
                for (const std::string& derived_prop_name : type_info->derived_properties) {
                    // Use our new ByteMirror helper to get the new value from the live element.
                    PropertyValue new_derived_value = ByteMirror::get_property_value(element_to_update, derived_prop_name);

                    // Dispatch a new event to sync this derived value back to the archetype data.
                    
                    context->event_manager->dispatch(
                        std::make_unique<PropertyValueChangedEvent>(
                        e.entity_id,
                        e.element_id,
                        type_info->name,
                        derived_prop_name,
                        new_derived_value)
                    );
                }
            }
        }
    }

    
    void RealmDesignerPanel::Pimpl::handle_hierarchy_changed_event(const OnHierarchyChangedEvent& e) {
        if (!context || context->data_mode != EditorDataMode::Yaml || !context->preview_realm || !context->editor_realm_manager || !context->event_manager) return;
        Entity* dragged_live_entity = context->preview_realm->get_entity_by_id(e.entity_id);
        
        Entity* target_live_entity = context->preview_realm->get_entity_by_id(e.parent_id);

        if (!dragged_live_entity || (e.parent_id.is_valid() && !target_live_entity)) return;
        for (auto* ancestor = target_live_entity; ancestor; ancestor = ancestor->get_parent()) {
            if (ancestor == dragged_live_entity) return;
        }

        std::vector<Entity*> family_to_move;
        std::function<void(Entity*)> find_descendants = 
            [&](Entity* current) {
            family_to_move.push_back(current);
            for (Entity* child : current->get_children()) {
                find_descendants(child);
            }
        };
        find_descendants(dragged_live_entity);
        dragged_live_entity->release_from_parent();  // <-- I Added this!
        dragged_live_entity->set_parent(target_live_entity);

        for (Entity* live_member : family_to_move) {
            // REFACTORED: Use the manager's public getter.
            EntityArchetype* member_archetype = context->editor_realm_manager->get_archetype(live_member->get_id());
            if (member_archetype) {
                ElementArchetype* transform_arch = member_archetype->get_element_by_id(member_archetype->get_primary_transform_id());
                
                Transform* live_transform = live_member->get_transform();
                if (transform_arch && live_transform) {
                    
                    context->event_manager->dispatch(
                        std::make_unique<PropertyValueChangedEvent>(
                            live_member->get_id(),
                            transform_arch->id,
                            "Transform",
                            "position", 
                            live_transform->get_position()
                        )
                    );

                    
                    context->event_manager->dispatch(
                        std::make_unique<PropertyValueChangedEvent>(
                            live_member->get_id(),
                            transform_arch->id, "Transform",
                            "rotation", 
                            live_transform->get_rotation()
                        )
                    );

                    
                    context->event_manager->dispatch(
                        std::make_unique<PropertyValueChangedEvent>(
                            live_member->get_id(),
                            transform_arch->id,
                            "Transform",
                            "scale", 
                            live_transform->get_scale()
                        )
                    );
                }
            }
        }
        
        context->event_manager->dispatch(
            std::make_unique<EntitySelectedEvent>(e.entity_id)
        );
    }
   

    void RealmDesignerPanel::Pimpl::handle_root_entity_added_event(const OnRootEntityAddedEvent& e) {
        if (context->preview_realm) {
            ArchetypeInstantiator::instantiate(e.archetype, context->preview_realm.get(), *context->init_context);
            
        }
    }

    void RealmDesignerPanel::Pimpl::handle_entity_added_event(const OnEntityAddedEvent& e) {
        if (context->preview_realm) {
            ArchetypeInstantiator::instantiate(e.archetype, context->preview_realm.get(), *context->init_context);
            
            if (e.archetype.parent_id.is_valid()) {
                Entity* live_child = context->preview_realm->get_entity_by_id(e.archetype.id);
                Entity* live_parent = context->preview_realm->get_entity_by_id(e.archetype.parent_id);
                if (live_child && live_parent) {
                    live_child->set_parent(live_parent);
                }
                
                context->event_manager->dispatch(
                    std::make_unique<EntitySelectedEvent>(e.archetype.id)
                );
            }
        }
    }

    void RealmDesignerPanel::Pimpl::handle_child_entity_added_event(const OnChildEntityAddedEvent& e) {
        if (!context || !context->preview_realm) return;

        // 1. Instantiate the new archetype to create the live entity in the preview scene.
        ArchetypeInstantiator::instantiate(e.archetype, context->preview_realm.get(), *context->init_context);

        // 2. Find the newly created live entity and its live parent.
        Entity* live_child = context->preview_realm->get_entity_by_id(e.archetype.id);
        Entity* live_parent = context->preview_realm->get_entity_by_id(e.archetype.parent_id);
        // 3. If both exist, set the parent to establish the correct transform hierarchy.
        if (!live_child || !live_parent) return;
        live_child->set_parent(live_parent);
        context->event_manager->dispatch(
            std::make_unique<OnHierarchyChangedEvent>(live_child->get_id(), live_parent->get_id())
        );

        // 4. (Optional) Automatically select the new entity for immediate user feedback.
        
        context->event_manager->dispatch(
            std::make_unique<EntitySelectedEvent>(live_child->get_id(), live_child)
        );
    }

    void RealmDesignerPanel::Pimpl::handle_entity_purged_event(const OnEntityPurgedEvent& e) {
        if (context->preview_realm) {
            Entity* entity_to_purge = context->preview_realm->get_entity_by_id(e.entity_id);
            assert(entity_to_purge != nullptr && "FATAL: Entity to 'purge' was not found in the live preview scene!"); // Sanity Check
            if (entity_to_purge) {
                entity_to_purge->simple_purge();
            }
        }
    }

    void RealmDesignerPanel::Pimpl::handle_entity_family_added_event(const OnEntityFamilyAddedEvent& e) {
        if (context->preview_realm) {
            for (const auto& archetype : e.archetypes) {
                ArchetypeInstantiator::instantiate(archetype, context->preview_realm.get(), *context->init_context);
            }
            for (const auto& archetype : e.archetypes) {
                if (archetype.parent_id.is_valid()) {
                    Entity* live_child = context->preview_realm->get_entity_by_id(archetype.id);
                    Entity* live_parent = context->preview_realm->get_entity_by_id(archetype.parent_id);
                    if (live_child && live_parent) {
                        live_child->set_parent(live_parent);
                    }
                }
            }
        }
    }
    

    void RealmDesignerPanel::Pimpl::handle_entity_family_purged_event(const OnEntityFamilyPurgedEvent& e) {
        if (context->preview_realm) {
            for (const auto& entity_id : e.entity_ids) {
                Entity* entity_to_purge = context->preview_realm->get_entity_by_id(entity_id);
                if (entity_to_purge) {
                    entity_to_purge->purge();
                }
            }
        }
    }


    void RealmDesignerPanel::Pimpl::handle_element_added_event(const OnElementAddedEvent& e) {
        if (!context || !context->preview_realm) return;

        // 1. Find the live parent entity in the preview scene.
        Entity* live_parent_entity = context->preview_realm->get_entity_by_id(e.parent_entity_id);
        if (!live_parent_entity) return;

        // 2. Create the new live element using the archetype's type name.
        Element* new_live_element = ByteMirror::create_element_by_name(e.element_archetype.type_name);
        if (!new_live_element) return;

        // 3. Set the new element's ID to match its archetype and add it to the live parent.
        new_live_element->set_id(e.element_archetype.id);
        live_parent_entity->add_element(new_live_element);

        // 4. THIS IS THE KEY: Call on_load() to initialize the element and load its assets.
        new_live_element->on_load(*context->init_context);

        // 5. Dispatch an event to sync derived data (like width/height) back to the archetype.
        
        context->event_manager->dispatch(
            std::make_unique<PropertyValueChangedEvent>(
                e.parent_entity_id,
                e.element_archetype.id,
                e.element_archetype.type_name,
                "__internal_sync__", // This is just to trigger the handler, the name doesn't matter
                Salix::PropertyValue{}
            )
        );
    }





    void RealmDesignerPanel::set_visibility(bool visibility) {
         pimpl->is_visible = visibility; 
    }


    bool RealmDesignerPanel::get_visibility() const {
        return pimpl->is_visible; 
    }


    void RealmDesignerPanel::set_name(const std::string& new_name) { pimpl->name = new_name; }


    const std::string& RealmDesignerPanel::get_name() { return pimpl->name; }


    uint32_t RealmDesignerPanel::get_framebuffer_id() const {
        
        return pimpl->framebuffer_id;
    }


    ImVec2 RealmDesignerPanel::get_viewport_size() const {
        return pimpl->viewport_size;
    }

    void RealmDesignerPanel::Pimpl::draw_test_cube(IRenderer3D* renderer) {
        auto* backend = dynamic_cast<OpenGLRenderer*>(renderer);
        OpenGLRenderer* cube_renderer = backend ? backend->as_opengl_renderer() : nullptr;
        if (!cube_renderer) return;

        glm::mat4 model_matrix = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -5.0f));
        Color cube_color = {1.0f, 0.0f, 1.0f, 1.0f}; // Magenta
        cube_renderer->draw_cube(model_matrix, cube_color);
    }

    bool RealmDesignerPanel::is_locked() {
        return pimpl->is_locked;
    }


    void RealmDesignerPanel::unlock() {
        pimpl->is_locked = false;
    }


    void RealmDesignerPanel::lock() {
        pimpl->is_locked = true;
    }   

    void RealmDesignerPanel::Pimpl::draw_bounding_boxes(IRenderer3D* renderer) {
        // Define a color for the bounding boxes
        Color box_color = {0.0f, 1.0f, 0.0f, 1.0f}; // Green
        Realm* active_realm = nullptr;
        
        if (context->data_mode == EditorDataMode::Yaml) {
            active_realm = context->preview_realm.get();
        }

        if (!active_realm) return;
        for (Entity* entity : active_realm->get_entities()) {
            if (!entity || entity->is_purged()) continue;
            Transform* transform = entity->get_transform(); 
            BoxCollider* collider = entity->get_element<BoxCollider>(); 

            // Only draw boxes for entities that have a transform and a collider
            if (transform && collider && collider->is_visible()) { 
                // Get the base model matrix from the entity's transform
                glm::mat4 model_matrix = transform->get_model_matrix();

                // Get the size from the collider and scale the model matrix
                glm::vec3 collider_size = collider->get_size().to_glm();
                model_matrix = glm::scale(model_matrix, collider_size);

                // Draw the wireframe box
                renderer->draw_wire_box(model_matrix, box_color);
            }
        }
    }





    void RealmDesignerPanel::Pimpl::draw_grid(IRenderer3D* renderer) {
        if (!context || !context->grid_settings.snap_enabled) 
            return;

        const auto& grid = context->grid_settings;
        if (context->editor_camera->is_planar_authoring_mode()) {
            // Authoring grid in world XY, independent of descriptor Fit.
            // Bound work even for extreme zoom or malformed UI settings.
            const auto& projection = context->editor_camera->get_projection_matrix();
            const auto pos = context->editor_camera->get_transform()->get_position();
            if (!std::isfinite(grid.size) || grid.size <= 0 || !std::isfinite(grid.major_division) || grid.major_division <= 0 ||
                !std::isfinite(pos.x) || !std::isfinite(pos.y) || !std::isfinite(projection[0][0]) || !std::isfinite(projection[1][1]) ||
                projection[0][0] <= 0 || projection[1][1] <= 0) return;
            const double hx = 1.0 / projection[0][0], hy = 1.0 / projection[1][1];
            const double xmin = (std::max)(-double(grid.size),double(pos.x)-hx);
            const double xmax = (std::min)(double(grid.size),double(pos.x)+hx);
            const double ymin = (std::max)(-double(grid.size),double(pos.y)-hy);
            const double ymax = (std::min)(double(grid.size),double(pos.y)+hy);
            if (xmin > xmax || ymin > ymax) return;
            const auto axis = [&](double lo,double hi,double interval,bool vertical,bool minor) {
                if (!std::isfinite(interval) || interval <= 0) return;
                const double first = std::ceil(lo/interval), last = std::floor(hi/interval);
                if (!std::isfinite(first) || !std::isfinite(last) || last-first > 2047 || std::abs(first)>1e12 || std::abs(last)>1e12) return;
                for (double i=first;i<=last;++i) {
                    const double value = i*interval;
                    const double major = value/grid.major_division;
                    if (minor && std::abs(major-std::round(major))<1e-5) continue;
                    const float v=static_cast<float>(value);
                    const Color color=minor ? grid.color*.7f : grid.color;
                    if (vertical) renderer->draw_line({v,float(ymin),0},{v,float(ymax),0},color);
                    else renderer->draw_line({float(xmin),v,0},{float(xmax),v,0},color);
                }
            };
            axis(xmin,xmax,grid.major_division,true,false);
            axis(ymin,ymax,grid.major_division,false,false);
            if (grid.minor_division < grid.major_division) {
                axis(xmin,xmax,grid.minor_division,true,true);
                axis(ymin,ymax,grid.minor_division,false,true);
            }
            return;
        }
        
        // Get camera information
        Vector3 camera_pos = context->editor_camera->get_transform()->get_position();
        float visible_range = context->editor_camera->get_far_plane(); // Assuming this is now available
        
        // Calculate grid bounds based on camera position and visible range
        float min_x = std::floor((camera_pos.x - visible_range) / grid.major_division) * grid.major_division;
        float max_x = std::ceil((camera_pos.x + visible_range) / grid.major_division) * grid.major_division;
        float min_z = std::floor((camera_pos.z - visible_range) / grid.major_division) * grid.major_division;
        float max_z = std::ceil((camera_pos.z + visible_range) / grid.major_division) * grid.major_division;
        
        // Clamp to grid size limits
        min_x = std::max(min_x, -grid.size);
        max_x = std::min(max_x, grid.size);
        min_z = std::max(min_z, -grid.size);
        max_z = std::min(max_z, grid.size);
        
        // Draw grid lines
        for (float x = min_x; x <= max_x; x += grid.major_division) {
            renderer->draw_line(
                {x, 0, min_z}, 
                {x, 0, max_z},
                grid.color
            );
        }
        
        for (float z = min_z; z <= max_z; z += grid.major_division) {
            renderer->draw_line(
                {min_x, 0, z}, 
                {max_x, 0, z},
                grid.color
            );
        }
        
        // Draw minor grid lines if enabled
        if (grid.minor_division > 0 && grid.minor_division < grid.major_division) {
            Color minor_color = grid.color * 0.7f; // Slightly dimmer color for minor lines
            
            for (float x = min_x; x <= max_x; x += grid.minor_division) {
                // Skip major division lines
                if (std::fmod(x, grid.major_division) < 0.001f) continue;
                
                renderer->draw_line(
                    {x, 0, min_z}, 
                    {x, 0, max_z},
                    minor_color
                );
            }
            
            for (float z = min_z; z <= max_z; z += grid.minor_division) {
                // Skip major division lines
                if (std::fmod(z, grid.major_division) < 0.001f) continue;
                
                renderer->draw_line(
                    {min_x, 0, z}, 
                    {max_x, 0, z},
                    minor_color
                );
            }
        }
    }
}  // namespace Salix