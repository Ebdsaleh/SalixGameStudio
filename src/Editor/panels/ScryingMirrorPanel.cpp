#include <Editor/management/RealmSnapshot.h>
// Editor/panels/ScryingMirrorPanel.cpp
#include <Salix/serialization/YamlConverters.h>
#include <Editor/panels/ScryingMirrorPanel.h>
#include <Editor/events/EntitySelectedEvent.h>
#include <Editor/events/ElementSelectedEvent.h>
#include <Editor/events/PropertyValueChangedEvent.h>
#include <Editor/Archetypes.h>
#include <Editor/reflection/PropertyHandleFactory.h>
#include <Salix/events/EventManager.h>
#include <imgui/imgui.h>
#include <Salix/gui/IGui.h>
#include <Salix/gui/DialogBox.h>
#include <Salix/gui/imgui/ImGuiIconManager.h>
#include <Salix/gui/IconInfo.h>
#include <Salix/management/FileManager.h>
#include <Salix/rendering/opengl/OpenGLRenderer.h>
#include <Salix/reflection/EditorDataMode.h>
#include <Salix/reflection/ByteMirror.h>
#include <Salix/reflection/PropertyHandleLive.h>
#include <Salix/reflection/PropertyHandleYaml.h>
#include <Editor/reflection/ui/TypeDrawer.h>
#include <Salix/reflection/ui/TypeDrawerLive.h>
#include <Salix/ecs/Camera.h>
#include <Salix/ecs/CameraPresets.h>
#include <Salix/reflection/EnumRegistry.h>
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Element.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include <Salix/core/StringUtils.h>
#include <algorithm>
#include <map>
#include <string>
#include <iostream>
#include <vector>
#include <utility>


namespace Salix {

    struct ScryingMirrorPanel::Pimpl {
        std::string name;
        EditorContext* context = nullptr;
        ImGuiIconManager* icon_manager = nullptr;
        std::shared_ptr<int> callback_lifetime = std::make_shared<int>(0);
        SimpleGuid selected_entity_id = SimpleGuid::invalid();
        SimpleGuid selected_element_id = SimpleGuid::invalid();
        void handle_media_file_selection(PropertyHandle& handle, ElementArchetype* element_archetype, const TypeInfo* type_info);
        void handle_box_collider_resize_button(ElementArchetype* box_collider_archetype, const ElementArchetype* source_renderable);
        std::pair<int, int> texture_dimensions(const ElementArchetype& source) const;
        void handle_camera_activation(const ElementArchetype& archetype, const PropertyHandle& handle);
        bool apply_camera_preset(SimpleGuid owner, SimpleGuid camera, CameraPreset preset);
        void queue_visibility(SimpleGuid owner, bool visible);
        void queue_collider_resize(SimpleGuid owner, SimpleGuid collider, SimpleGuid source);
    };

    ScryingMirrorPanel::ScryingMirrorPanel() : pimpl(std::make_unique<Pimpl>() ) {
        set_name("Scrying Mirror Panel");
        set_title("Scrying Mirror");
        set_lock_icon_size(ImVec2(16, 16));
    }
    ScryingMirrorPanel::~ScryingMirrorPanel() = default;


    void ScryingMirrorPanel::initialize(EditorContext* context) {
        if(!context) { return; } // Cannot accept a null EditorContext pointer.
        LockablePanel::initialize(context); // CRUCIAL: Base init first
        if (pimpl->context != context) {
            pimpl->callback_lifetime = std::make_shared<int>(0);
            reset_realm_interaction();
        }
        pimpl->context = context;
        set_visibility(true);
        
        // Configure lock visuals
        set_locked_state_tint_color(ImVec4(0.5f, 0.0f, 0.0f, 1.0f));
        set_unlocked_state_tint_color(ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
        set_lock_icon("Panel Unlocked");
        // Subscribe this panel to the Editor event category
        pimpl->context->event_manager->subscribe(EventCategory::Editor, this);
        std::cout << "ScryingMirrorPanel Initialized and subscribed to Editor events." << std::endl;
    }

    void ScryingMirrorPanel::reset_realm_interaction() noexcept {
        pimpl->selected_entity_id = SimpleGuid::invalid();
        pimpl->selected_element_id = SimpleGuid::invalid();
    }

    ImGuiWindowFlags ScryingMirrorPanel::get_window_flags() const {
        return ImGuiWindowFlags_None; // Add any custom flags here
    }
   


    void ScryingMirrorPanel::Pimpl::handle_media_file_selection(PropertyHandle& handle, ElementArchetype* element_archetype, const TypeInfo* type_info) {
        if (!context || !context->gui || !context->event_manager || !element_archetype || !type_info) return;
        UIHint hint = handle.get_hint();
        std::string dialog_key, filters;

        switch (hint) {
            case UIHint::ImageFile:
                dialog_key = "SelectImageFile";
                filters = "Image Files (*.png, *.jpg, *.jpeg){.png,.jpg,.jpeg},All Files (*.*){.*}";
                break;
            case UIHint::AudioFile:
                dialog_key = "SelectAudioFile";
                filters = "Audio Files (*.wav, *.mp3, *.ogg){.wav,.mp3,.ogg},All Files (*.*){.*}";
                break;
            case UIHint::SourceFile:
                dialog_key = "SelectSourceFile";
                filters = "Source Files (*.h, *.cpp){.h,.cpp},All Files (*.*){.*}";
                break;
            default:
                dialog_key = "SelectFile";
                filters = "All Files (*.*){.*}";
                break;
        }

        if (DialogBox* dialog = context->gui->get_dialog(dialog_key)) {
            dialog->set_default_path(Salix::g_project_root_path.string());
            dialog->set_filters(filters);

            const std::string property_name = handle.get_name();
            const SimpleGuid entity_id = element_archetype->owner_id;
            const SimpleGuid element_id = element_archetype->id;
            const std::string type_name = type_info->name;

            std::weak_ptr<int> lifetime = callback_lifetime;
            const auto realm_scope = context->realm_edit_token();
            dialog->set_callback([this, lifetime, realm_scope, entity_id, element_id, type_name, property_name](const FileDialogResult& result) {
                // A dialog can return after the active document changed,
                // including a switch away and back to the original document.
                if (lifetime.expired() || realm_scope.expired() || !context) return;
                if (result.is_ok) {
                    const std::string selected_path = result.file_path_name;
                    context->add_deferred_command([this, lifetime, realm_scope, entity_id, element_id, type_name, property_name, selected_path]() {
                        if (lifetime.expired() || realm_scope.expired() || !context || !context->editor_realm_manager || !context->event_manager) return;
                        auto* owner = context->editor_realm_manager->get_archetype(entity_id);
                        if (!owner || !owner->get_element_by_id(element_id)) return;
                        std::string relative_path = FileManager::convert_to_relative_path(
                            Salix::g_project_root_path.string(), selected_path);
                        context->event_manager->dispatch(std::make_unique<PropertyValueChangedEvent>(
                            entity_id, element_id, type_name, property_name, relative_path, true));
                    });
                }
            });
            context->gui->show_dialog_by_key(dialog_key);
        }
    }
    
 
    
    std::pair<int, int> ScryingMirrorPanel::Pimpl::texture_dimensions(const ElementArchetype& source) const {
        // The loaded preview texture owns its derived dimensions. A matching
        // live sprite supersedes legacy serialized dimensions, but a stale
        // or unloaded preview must not supply dimensions for a different image.
        if (source.type_name == "Sprite2D" && context && context->preview_realm) {
            if (auto* owner = context->preview_realm->get_entity_by_id(source.owner_id)) {
                if (auto* sprite = dynamic_cast<Sprite2D*>(owner->get_element_by_id(source.id))) {
                    const auto authored_path = source.data["texture_path"].as<std::string>("");
                    if (authored_path != sprite->get_texture_path() || !sprite->get_texture())
                        return {0, 0};
                    return {sprite->get_texture_width(), sprite->get_texture_height()};
                }
            }
        }
        // Legacy data remains usable when a preview has not been instantiated.
        return {source.data["width"].as<int>(0), source.data["height"].as<int>(0)};
    }

    void ScryingMirrorPanel::Pimpl::handle_box_collider_resize_button(ElementArchetype* box_collider_archetype, const ElementArchetype* source_renderable) {
        if (!box_collider_archetype || !source_renderable || !context || !context->renderer || !context->event_manager) {
            return;
        }

        const auto [tex_width, tex_height] = texture_dimensions(*source_renderable);

        if (tex_width > 0 && tex_height > 0) {
            float ppu = context->renderer->get_pixels_per_unit();
            if (ppu <= 0.0f) ppu = 100.0f; // Safety fallback

            // 2. Calculate the new size, preserving the original Z-depth.
            Vector3 new_size = Vector3(
                (float)tex_width / ppu,
                (float)tex_height / ppu,
                std::max(0.1f, box_collider_archetype->data["size"].as<Vector3>().z) 
            );

            // 3. Fire the event to update the BoxCollider's size property.
            
            context->event_manager->dispatch(
                std::make_unique<PropertyValueChangedEvent>(
                box_collider_archetype->owner_id,
                box_collider_archetype->id,
                "BoxCollider",
                "size",
                new_size)
            );
        }
    }



    void ScryingMirrorPanel::Pimpl::handle_camera_activation(const ElementArchetype& archetype, const PropertyHandle& handle) {
        if (!context) return;
        const auto value = handle.get_value();
        const auto* activated = std::get_if<bool>(&value);
        if (!activated) return;
        bool was_just_activated = *activated;

        if (was_just_activated) {
            Realm* realm = context->preview_realm.get();
            if (realm) {
                // Ignore stale owners and components; select the actual live camera.
                auto* owner = realm->get_entity_by_id(archetype.owner_id);
                if (!owner || !owner->get_element<Camera>()) return;
                realm->set_active_camera_entity(archetype.owner_id);

                // Loop through ALL entities to find and deactivate other cameras.
                for (Entity* entity : realm->get_entities()) {
                    // Don't deactivate the camera we just turned on.
                    if (entity->get_id() != archetype.owner_id) {
                        if (Camera* other_camera = entity->get_element<Camera>()) {
                            // Use your new method to safely deactivate it.
                            other_camera->deactivate();
                        }
                    }
                }
            }
        }
    }



    bool ScryingMirrorPanel::Pimpl::apply_camera_preset(SimpleGuid owner_id, SimpleGuid camera_id, CameraPreset preset) {
        const auto settings = get_camera_preset(preset);
        if (!settings || !context || context->data_mode != EditorDataMode::Yaml ||
            !context->editor_realm_manager || !context->event_manager) return false;
        auto* owner = context->editor_realm_manager->get_archetype(owner_id);
        if (!owner) return false;
        auto* camera = owner->get_element_by_id(camera_id);
        auto* transform = owner->get_element_by_id(owner->get_primary_transform_id());
        if (!camera || camera->type_name != "Camera" || !transform ||
            transform->type_name != "Transform" ||
            !camera->data.IsMap() || !transform->data.IsMap()) return false;

        // Use the reflected properties, even if an older authored map omitted
        // them. Resolve and validate both handles before changing either node.
        const auto make_handle = [](ElementArchetype& element, const char* name,
                                     PropertyType type) -> std::unique_ptr<PropertyHandleYaml> {
            const auto* info = ByteMirror::get_type_info_by_name(element.type_name);
            if (!info) return nullptr;
            for (const auto& property : ByteMirror::get_all_properties_for_type(info)) {
                if (property.name == name && property.type == type &&
                    !property.is_read_only && property.set_data) {
                    return std::make_unique<PropertyHandleYaml>(property, &element.data);
                }
            }
            return nullptr;
        };
        auto projection = make_handle(*camera, "projection_mode", PropertyType::EnumClass);
        auto rotation = make_handle(*transform, "rotation", PropertyType::Vector3);
        if (!projection || !rotation) return false;
        const auto* enum_type = projection->get_contained_type_info();
        if (!enum_type || !enum_type->type_index.has_value() ||
            *enum_type->type_index != std::type_index(typeid(ProjectionMode))) return false;
        const auto* values = EnumRegistry::get_enum_data_as_ptr(*enum_type->type_index);
        const int mode = static_cast<int>(settings->projection);
        if (!values || values->get_name(mode) == "Unknown") return false;

        const PropertyValue mode_value = mode;
        const PropertyValue rotation_value = Vector3(settings->local_rotation);
        // Like normal inspector widgets, write the authored values first.
        // WorldTree deliberately preserves the enum name rather than writing
        // the integer event payload over it. RealmDesigner consumes the event
        // to update the matching live Element through ByteMirror.
        projection->set_value(mode_value);
        rotation->set_value(rotation_value);
        context->event_manager->dispatch(std::make_unique<PropertyValueChangedEvent>(
            owner_id, camera_id, "Camera", "projection_mode", mode_value));
        context->event_manager->dispatch(std::make_unique<PropertyValueChangedEvent>(
            owner_id, transform->id, "Transform", "rotation", rotation_value));
        return true;
    }

#ifdef SALIX_TESTS_ENABLED
    bool ScryingMirrorPanel::apply_camera_preset_for_testing(SimpleGuid owner, SimpleGuid camera, CameraPreset preset) {
        return pimpl->apply_camera_preset(owner, camera, preset);
    }
#endif

    void ScryingMirrorPanel::Pimpl::queue_collider_resize(SimpleGuid owner, SimpleGuid collider, SimpleGuid source) {
        if (!context || !context->editor_realm_manager) return;
        std::weak_ptr<int> lifetime = callback_lifetime;
        context->add_deferred_command([this, lifetime, owner, collider, source]() {
            if (lifetime.expired() || !context || !context->editor_realm_manager) return;
            auto* entity = context->editor_realm_manager->get_archetype(owner);
            if (!entity) return;
            auto* target = entity->get_element_by_id(collider);
            auto* texture = entity->get_element_by_id(source);
            if (!target || !texture || target->type_name != "BoxCollider") return;
            handle_box_collider_resize_button(target, texture);
        });
    }
#ifdef SALIX_TESTS_ENABLED
    void ScryingMirrorPanel::queue_collider_resize_for_testing(SimpleGuid owner, SimpleGuid collider, SimpleGuid source) {
        pimpl->queue_collider_resize(owner, collider, source);
    }
#endif

    void ScryingMirrorPanel::Pimpl::queue_visibility(SimpleGuid owner, bool visible) {
        if (!context || !context->editor_realm_manager) return;
        std::weak_ptr<int> lifetime = callback_lifetime;
        context->add_deferred_command([this, lifetime, owner, visible]() {
            if (lifetime.expired() || !context || !context->editor_realm_manager) return;
            auto* a = context->editor_realm_manager->get_archetype(owner);
            if (!a) return;
            a->is_visible = visible;
            if (a->state != ArchetypeState::New) {
                a->state = context->editor_realm_manager->get_snapshot()->is_entity_modified(*a)
                    ? ArchetypeState::Modified : ArchetypeState::UnModified;
            }
            context->editor_realm_manager->update_ancestor_states(a->id);
            if (context->preview_realm) {
                if (auto* live = context->preview_realm->get_entity_by_id(owner)) live->set_visible(visible);
            }
        });
    }

#ifdef SALIX_TESTS_ENABLED
    void ScryingMirrorPanel::queue_visibility_for_testing(SimpleGuid owner, bool visible) { pimpl->queue_visibility(owner, visible); }
#endif

    void ScryingMirrorPanel::on_panel_gui_update() {
        if (!get_visibility() || !pimpl->context || !pimpl->context->editor_realm_manager) {
            return;
        }

        ImGui::Text("Properties:");
        ImGui::Separator();

        // The main logic is now nested inside this check for the data mode.
        if (pimpl->context->data_mode == EditorDataMode::Yaml) {
            EntityArchetype* selected_archetype = pimpl->context->editor_realm_manager->get_archetype(pimpl->selected_entity_id);

            if (selected_archetype) {
                // YAML/Archetype drawing logic.
                // It correctly handles displaying either a whole entity or a single selected element.
                std::vector<ElementArchetype*> elements_to_display;
                std::string header_name = "Entity: " + selected_archetype->name;

                if (pimpl->selected_element_id.is_valid()) {
                    for (auto& element_archetype : selected_archetype->elements) {
                        if (element_archetype.id == pimpl->selected_element_id) {
                            elements_to_display.push_back(&element_archetype);
                            header_name = "Element: " + element_archetype.name;
                            break;
                        }
                    }
                } else {
                    for (auto& element_archetype : selected_archetype->elements) {
                        elements_to_display.push_back(&element_archetype);
                    }
                }
                
                ImGui::Text("%s", header_name.c_str());
                ImGui::Separator();

                // If we have an entity selected (but not a specific element), show the visibility checkbox.
                if (!pimpl->selected_element_id.is_valid()) {
                    bool is_visible = selected_archetype->is_visible;
                    if (ImGui::Checkbox("Visible", &is_visible)) {
                        pimpl->queue_visibility(selected_archetype->id, is_visible);
                    }

                    ImGui::Separator();
                }

                for (auto* element_archetype : elements_to_display) {
                    ImGui::PushID(element_archetype);
                    const TypeInfo* type_info = ByteMirror::get_type_info_by_name(element_archetype->type_name);
                    if (!type_info) {
                        ImGui::Text("Unsupported component: %s", element_archetype->type_name.c_str());
                        ImGui::PopID();
                        continue;
                    }
                    if (ImGui::CollapsingHeader(StringUtils::convert_from_pascal_case(type_info->name).c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
                        if (element_archetype->type_name == "Camera") {
                            // One-shot choices: no persistent preset identity and
                            // no automatic reapplication after manual editing.
                            if (ImGui::BeginCombo("Camera preset", "Apply preset...")) {
                                const struct { const char* name; CameraPreset preset; } choices[] = {
                                    {"Perspective", CameraPreset::Perspective},
                                    {"Orthographic", CameraPreset::Orthographic},
                                    {"Isometric", CameraPreset::Isometric},
                                    {"Dimetric (2:1)", CameraPreset::Dimetric2To1},
                                    {"Top-down", CameraPreset::TopDown},
                                    {"Side-scrolling", CameraPreset::SideScrolling},
                                    {"First-person", CameraPreset::FirstPerson},
                                    {"Third-person", CameraPreset::ThirdPerson},
                                    {"Custom (keep current)", CameraPreset::Custom}
                                };
                                for (const auto& choice : choices) {
                                    if (ImGui::Selectable(choice.name)) {
                                        pimpl->apply_camera_preset(selected_archetype->id,
                                            element_archetype->id, choice.preset);
                                    }
                                }
                                ImGui::EndCombo();
                            }
                            ImGui::TextWrapped("Sets projection and Entity local rotation only. Position and zoom stay editable.");
                        }
                        auto handles = PropertyHandleFactory::create_handles_for_element_archetype(element_archetype);
                        
                        // Sort the handles based on the display_order of their underlying property
                        std::sort(handles.begin(), handles.end(), [](const auto& a, const auto& b) {
                            return a->get_display_order() < b->get_display_order();
                        });
                        
                        if (!handles.empty() && ImGui::BeginTable(type_info->name.c_str(), 2, ImGuiTableFlags_SizingFixedFit)) {
                            ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 130.0f);
                            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
                            for (const auto& handle : handles) {
                                ImGui::TableNextRow();
                                ImGui::TableSetColumnIndex(0); 
                                std::string display_name = StringUtils::to_title_case(handle->get_name(), true);
                                ImGui::Text("%s", display_name.c_str());
                                ImGui::TableSetColumnIndex(1); ImGui::PushItemWidth(-FLT_MIN);
                                std::string widget_id = "##" + handle->get_name();
                                if(TypeDrawer::draw_property(widget_id.c_str(), *handle, pimpl->context)) {
                                    if (handle->get_hint() != UIHint::None) {
                                        
                                        pimpl->handle_media_file_selection(*handle, element_archetype, type_info);
                                        
                                    } 
                                    else if (element_archetype->type_name == "Camera" && handle->get_name() == "active") {
                                            pimpl->handle_camera_activation(*element_archetype, *handle);
                                        }
                                        
                                    // If it returns true, a value was changed. FIRE THE EVENT!
                                    
                                    if (ImGui::IsItemActive()) {
                                        pimpl->context->is_editing_property = true;
                                    }
                                    pimpl->context->event_manager->dispatch(
                                        std::make_unique<PropertyValueChangedEvent>(
                                        pimpl->selected_entity_id,
                                        element_archetype->id,
                                        type_info->name,
                                        handle->get_name(),
                                        handle->get_value())
                                    );
                                    
                                }
                                
                                ImGui::PopItemWidth();
                            }
                            ImGui::EndTable();
                            
                        }
                        // --- FIT TO TEXTURE ---
                        // If the element drawn is a BoxCollider...
                        if (element_archetype->type_name == "BoxCollider") {
    
                                std::vector<const ElementArchetype*> suitable_siblings;
                                const SimpleGuid& owner_id = element_archetype->owner_id;
                                EntityArchetype* owner_entity = pimpl->context->editor_realm_manager->get_archetype(owner_id);

                                if (owner_entity) {
                                    for (const auto& sibling_element : owner_entity->elements) {
                                        const TypeInfo* sibling_type_info = ByteMirror::get_type_info_by_name(sibling_element.type_name);
                                        bool is_renderable2d = false;
                                        
                                        // This corrected loop now uses the correct variable, fixing the bug with duplicates
                                        while (sibling_type_info) {
                                            if (sibling_type_info->name == "RenderableElement2D") {
                                                is_renderable2d = true;
                                                break;
                                            }
                                            sibling_type_info = sibling_type_info->ancestor;
                                        }

                                        if (is_renderable2d) {
                                            const auto [width, height] = pimpl->texture_dimensions(sibling_element);
                                            if (width > 0 && height > 0)
                                                suitable_siblings.push_back(&sibling_element);
                                        }
                                    }
                                }

                                if (!suitable_siblings.empty()) {
                                    ImGui::Separator();
                                    ImGui::Text("Resize To Texture");
                                    // Push a unique ID scope for this specific BoxCollider's UI
                                    ImGui::PushID(static_cast<int>(element_archetype->id.get_value()));
                                    
                                    static int selected_sibling_index = 0;
                                    std::vector<const char*> sibling_names;
                                    for (const auto* sibling : suitable_siblings) {
                                        sibling_names.push_back(sibling->name.c_str());
                                    }
                                    
                                    if (selected_sibling_index >= suitable_siblings.size()) {
                                        selected_sibling_index = 0;
                                    }

                                    ImGui::PushItemWidth(-120.0f); // Leave space for the button
                                    ImGui::Combo("Select Texture", &selected_sibling_index, sibling_names.data(), (int)sibling_names.size());
                                    ImGui::PopItemWidth();

                                    if (ImGui::Button("Apply Resize", ImVec2(-1, 0))) {
                                        pimpl->queue_collider_resize(owner_id, element_archetype->id, suitable_siblings[selected_sibling_index]->id);
                                    }

                                    // Pop the unique ID scope
                                    ImGui::PopID();
                            }
                            
                        }
                        
                    }
                    ImGui::PopID();
                }
            } else {
                ImGui::Text("No object selected.");
            }
        }
        // Might add 'else if' blocks here later for other data modes
        // else if (pimpl->context->data_mode == EditorDataMode::Json) { ... }
    }



    void ScryingMirrorPanel::on_event(IEvent& event) {
        // ADD THIS LINE FOR DEBUGGING
        std::cout << "[DEBUG:] [ScryingMirrorPanel] RECEIVED an event of type: " << static_cast<int>(event.get_event_type()) << std::endl;

        if (event.get_event_type() == EventType::EditorEntitySelected) {
            EntitySelectedEvent& e = static_cast<EntitySelectedEvent&>(event);

            // --- CORRECTED LOGIC ---
            // Check the ID, not the pointer. If the ID is valid, it's a selection.
            if (e.selected_id.is_valid()) {
                pimpl->selected_entity_id = e.selected_id;
                pimpl->selected_element_id = SimpleGuid::invalid(); // Clear element selection
                std::cout << "Scrying Mirror received selection for entity ID: " << e.selected_id.get_value() << std::endl;
            } else {
                // This is a deselection event
                pimpl->selected_entity_id = SimpleGuid::invalid();
                pimpl->selected_element_id = SimpleGuid::invalid();
                std::cout << "Scrying Mirror received deselection event" << std::endl;
            }

            
        }
        else if (event.get_event_type() == EventType::EditorElementSelected) {
            ElementSelectedEvent& e = static_cast<ElementSelectedEvent&>(event);

            
            // Check the ID.
            if (e.selected_id.is_valid()) {
                pimpl->selected_entity_id = e.owner_id;
                pimpl->selected_element_id = e.selected_id;
                std::cout << "Scrying Mirror received selection for element ID: " << e.selected_id.get_value() << std::endl;
            } else {
                // This is a deselection event
                pimpl->selected_entity_id = SimpleGuid::invalid();
                pimpl->selected_element_id = SimpleGuid::invalid();
                std::cout << "Scrying Mirror received deselection event" << std::endl;
            }

           
        }

        
    }

#ifdef SALIX_TESTS_ENABLED
    SimpleGuid ScryingMirrorPanel::get_selected_entity_id_for_testing() const { return pimpl->selected_entity_id; }
    SimpleGuid ScryingMirrorPanel::get_selected_element_id_for_testing() const { return pimpl->selected_element_id; }
    void ScryingMirrorPanel::select_media_for_testing(PropertyHandle& handle, ElementArchetype* element, const TypeInfo* type) { pimpl->handle_media_file_selection(handle, element, type); }
    void ScryingMirrorPanel::resize_collider_for_testing(ElementArchetype* collider, const ElementArchetype* source) { pimpl->handle_box_collider_resize_button(collider, source); }
    void ScryingMirrorPanel::activate_camera_for_testing(const ElementArchetype& archetype, const PropertyHandle& handle) { pimpl->handle_camera_activation(archetype, handle); }
#endif

}  // namespace Salix