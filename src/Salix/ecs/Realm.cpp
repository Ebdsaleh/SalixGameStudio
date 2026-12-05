// Salix/ecs/Realm.cpp
#include <Salix/ecs/Realm.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Camera.h>
#include <Salix/events/EventManager.h>
#include <Salix/events/BeforeEntityPurgedEvent.h>
#include <Salix/core/SerializationRegistrations.h>
#include <Salix/management/FileManager.h>
#include <Salix/core/InitContext.h>
#include <fstream>
#include <cereal/archives/json.hpp>
#include <cereal/types/vector.hpp>
#include <unordered_map>
#include <unordered_set>
#include <typeinfo>
#include <type_traits>

namespace Salix {

    struct Realm::Pimpl {
        std::string name;
        std::string path;
        std::vector<std::unique_ptr<Entity>> entities;
        ICamera* active_camera = nullptr;
        SimpleGuid main_camera_entity_id = SimpleGuid::invalid();
        InitContext context{};
    };

    // Constructors
    Realm::Realm() : pimpl(std::make_unique<Pimpl>()) {
        set_name("New Realm");
        set_path("Undefined");
    }

    Realm::Realm(const std::string& name) : pimpl(std::make_unique<Pimpl>()) {
        set_name(name);
        set_path("Undefined");
    }

    Realm::Realm(const std::string& name, const std::string& path) : pimpl(std::make_unique<Pimpl>()) {
        set_name(name);
        set_path(path);
    }

    Realm::~Realm() = default;

    // Static Factory for Loading
    std::unique_ptr<Realm> Realm::load_from_file(const std::string& path, const InitContext& context) {
        if (!FileManager::path_exists(path)) {
            std::cerr << "Realm Error: File not found at '" << path << "'." << std::endl;
            return nullptr;
        }

        std::ifstream file_stream(path);
        if (!file_stream.is_open()) {
            std::cerr << "Realm Error: Could not open file '" << path << "'." << std::endl;
            return nullptr;
        }

        try {
            cereal::JSONInputArchive archive(file_stream);
            // Create a temporary unique_ptr and deserialize into it
            auto realm = std::make_unique<Realm>("", ""); // Temp name/path
            archive(*realm);
            
            // After loading, run the on_load lifecycle method for all entities
            realm->on_load(context);
            // Restore the runtime selection only after owner links and
            // elements have been initialized. Preserve unresolved IDs.
            realm->set_active_camera_entity(realm->get_main_camera_entity_id());
            return realm;
        } catch (const cereal::Exception& e) {
            std::cerr << "Realm Error: Failed to deserialize realm from '" << path << "': " << e.what() << std::endl;
        }

        return nullptr;
    }

    // Saving
    bool Realm::save_to_file(const std::string& path) const {
        std::ofstream file_stream(path);
        if (!file_stream.is_open()) {
            std::cerr << "Realm Error: Could not open file for writing: '" << path << "'." << std::endl;
            return false;
        }

        try {
            // Finish the archive (including its closing JSON delimiters)
            // before checking the underlying stream's write/close status.
            {
                cereal::JSONOutputArchive archive(file_stream);
                archive(*this);
            }
            file_stream.close();
            if (!file_stream) {
                std::cerr << "Realm Error: Could not finish writing file: '" << path << "'." << std::endl;
                return false;
            }
            return true;
        } catch (const cereal::Exception& e) {
            std::cerr << "Realm Error: Failed to serialize realm to '" << path << "': " << e.what() << std::endl;
        }

        return false;
    }

    // Retrieve name and path
    const std::string& Realm::get_path() {
        return pimpl->path;
    }

    const std::string& Realm::get_name() {
        return pimpl->name;
    }

    // Set name and path
    void Realm::set_path(const std::string& new_path) {
        if (new_path.empty()) return;
        pimpl->path = new_path;
    }

    void Realm::set_name(const std::string& new_name) {
        if (new_name.empty()) return;
        pimpl->name = new_name;
    }

    // Lifecycle
    void Realm::on_load(const InitContext& context) {
        for (auto& entity : pimpl->entities) {
            if (entity) {
                entity->on_load(context);
            }
        }
    }

    void Realm::update(float delta_time) {
        for (auto& entity : pimpl->entities) {
            if (entity && !entity->is_purged()) {
                entity->update(delta_time);
            }
        }
    }

    void Realm::render(IRenderer* renderer) {
        for (auto& entity : pimpl->entities) {
            if (entity && entity->is_visible() && !entity->is_purged()) {
                entity->render(renderer);
            }
        }
    }

    void Realm::maintain() {
        // Dispatch pre-purge events first
        if (pimpl->context.event_manager) {
            for (const auto& entity : pimpl->entities) {
                if (entity && entity->is_purged()) {
                    pimpl->context.event_manager->dispatch(std::make_unique<BeforeEntityPurgedEvent>(entity.get()));
                }
            }
        }

        // Remove the selected camera handle before its owning entity is destroyed.
        if (pimpl->main_camera_entity_id.is_valid()) {
            Entity* selected = get_entity_by_id(pimpl->main_camera_entity_id);
            if (selected && selected->is_purged()) {
                pimpl->active_camera = nullptr;
                pimpl->main_camera_entity_id = SimpleGuid::invalid();
            }
        }

        // Now, erase the purged entities
        auto it = std::remove_if(pimpl->entities.begin(), pimpl->entities.end(), 
            [](const std::unique_ptr<Entity>& entity) {
                return !entity || entity->is_purged();
        });
        pimpl->entities.erase(it, pimpl->entities.end());
    }

    // Asset loading
    void Realm::load_assets(InitContext& context) {
        if (context.asset_manager == nullptr) return;
        on_load(context);
    }

    void Realm::set_context(const InitContext& context) {
        pimpl->context = context;
    }
    
    // Entity Management
    Entity* Realm::create_entity(const std::string& name) {
        auto new_entity = std::make_unique<Entity>();
        new_entity->set_name(name);
        Entity* ptr = new_entity.get();
        pimpl->entities.push_back(std::move(new_entity));
        return ptr;
    }

    Entity* Realm::create_entity(SimpleGuid id, const std::string& name) {
        auto new_entity = std::make_unique<Entity>();
        new_entity->set_name(name);
        new_entity->set_id(id);
        Entity* ptr = new_entity.get();
        pimpl->entities.push_back(std::move(new_entity));
        return ptr;
    }

    void Realm::clear_all_entities() {
        // Camera pointers are non-owning; discard them before their entities.
        pimpl->active_camera = nullptr;
        pimpl->main_camera_entity_id = SimpleGuid::invalid();
        pimpl->entities.clear();
    }

    // Retrieval
    Entity* Realm::get_entity_by_id(SimpleGuid id) {
        for (const auto& entity : pimpl->entities) {
            if (entity && entity->get_id() == id) {
                return entity.get();
            }
        }
        return nullptr;
    }

    Entity* Realm::get_entity_by_name(const std::string& name) {
        for (const auto& entity : pimpl->entities) {
            if (entity && entity->get_name() == name) {
                return entity.get();
            }
        }
        return nullptr;
    }

    std::vector<Entity*> Realm::get_entities() {
        std::vector<Entity*> raw_pointers;
        raw_pointers.reserve(pimpl->entities.size());
        for (const auto& entity_ptr : pimpl->entities) {
            raw_pointers.push_back(entity_ptr.get());
        }
        return raw_pointers;
    }

    // Camera Management
    ICamera* Realm::get_active_camera() {
        return pimpl->active_camera;
    }

    // Set active Camera
    void Realm::set_active_camera(ICamera* camera) {
        if (!camera) return;
        pimpl->active_camera = camera;
    }

    void Realm::set_main_camera_entity(SimpleGuid entity_id) { pimpl->main_camera_entity_id = entity_id; }
    SimpleGuid Realm::get_main_camera_entity_id() const { return pimpl->main_camera_entity_id; }
    
    void Realm::set_active_camera_entity(SimpleGuid entity_id) {
        // 1. Deactivate the OLD active camera (if one exists).
        if (pimpl->main_camera_entity_id.is_valid()) {
            Entity* old_camera_entity = get_entity_by_id(pimpl->main_camera_entity_id);
            if (old_camera_entity) {
                // Get the general ICamera interface first.
                if (ICamera* i_camera = old_camera_entity->get_element<ICamera>()) {
                    // Safely cast it to the concrete Camera to access activate/deactivate.
                    if (Camera* old_camera = dynamic_cast<Camera*>(i_camera)) {
                        old_camera->deactivate();
                    }
                }
            }
        }

        // 2. Discard the old raw pointer, including for invalid selections.
        pimpl->active_camera = nullptr;
        pimpl->main_camera_entity_id = entity_id;

        // 3. Activate the NEW camera component (if the new ID is valid).
        if (pimpl->main_camera_entity_id.is_valid()) {
            Entity* new_camera_entity = get_entity_by_id(pimpl->main_camera_entity_id);
            if (new_camera_entity) {
                if (ICamera* i_camera = new_camera_entity->get_element<ICamera>()) {
                    if (Camera* new_camera = dynamic_cast<Camera*>(i_camera)) {
                        set_active_camera(new_camera);
                        new_camera->activate();
                    }
                }
            }
        }
    }
    

    namespace {
        // Keep the standalone Entity/Element archives unchanged. Visibility
        // belongs to this versioned, optional Realm-level JSON extension.
        struct HiddenElementRef {
            uint64_t owner_id = 0;
            uint64_t element_id = 0;
            template<class Archive>
            void serialize(Archive& archive) {
                archive(cereal::make_nvp("owner_id", owner_id),
                        cereal::make_nvp("element_id", element_id));
            }
        };

        struct RealmVisibility {
            int version = 1;
            std::vector<uint64_t> hidden_entities;
            std::vector<HiddenElementRef> hidden_elements;
            template<class Archive>
            void serialize(Archive& archive) {
                archive(cereal::make_nvp("version", version),
                        cereal::make_nvp("hidden_entities", hidden_entities),
                        cereal::make_nvp("hidden_elements", hidden_elements));
            }
            bool empty() const { return hidden_entities.empty() && hidden_elements.empty(); }
        };

        // The built-ins serialize persistent component identity. Custom
        // native script serialization does not yet guarantee that contract.
        bool supports_visibility_record(Element& element) {
            return typeid(element) == typeid(Transform) ||
                   typeid(element) == typeid(BoxCollider) ||
                   typeid(element) == typeid(Camera) ||
                   typeid(element) == typeid(Sprite2D);
        }

        struct VisibilityTargets {
            std::vector<Entity*> entities;
            std::vector<Element*> elements;
        };

        VisibilityTargets resolve_visibility_targets(
            const std::vector<std::unique_ptr<Entity>>& entities,
            const RealmVisibility& visibility) {
            if (visibility.version != 1)
                throw cereal::Exception("Unsupported Realm visibility version");
            std::unordered_map<uint64_t, Entity*> owners;
            for (const auto& entity : entities) {
                if (!entity) continue;
                const auto id = entity->get_id().get_value();
                const auto inserted = owners.emplace(id, entity.get());
                if (!inserted.second) inserted.first->second = nullptr;
            }
            const auto resolve_owner = [&](uint64_t id) {
                const auto found = owners.find(id);
                if (!id || found == owners.end() || !found->second)
                    throw cereal::Exception("Missing or ambiguous Realm visibility owner");
                return found->second;
            };
            VisibilityTargets targets;
            std::unordered_set<Entity*> seen_entities;
            std::unordered_set<Element*> seen_elements;
            for (const auto id : visibility.hidden_entities) {
                auto* owner = resolve_owner(id);
                if (!seen_entities.insert(owner).second)
                    throw cereal::Exception("Duplicate hidden Entity record");
                targets.entities.push_back(owner);
            }
            for (const auto& record : visibility.hidden_elements) {
                auto* owner = resolve_owner(record.owner_id);
                Element* match = nullptr;
                for (auto* element : owner->get_all_elements()) {
                    if (!element || element->get_id().get_value() != record.element_id) continue;
                    if (match) throw cereal::Exception("Ambiguous hidden Element identity");
                    match = element;
                }
                if (!record.element_id || !match || !supports_visibility_record(*match))
                    throw cereal::Exception("Missing or unsupported hidden Element");
                if (!seen_elements.insert(match).second)
                    throw cereal::Exception("Duplicate hidden Element record");
                targets.elements.push_back(match);
            }
            return targets;
        }

        RealmVisibility capture_visibility(const std::vector<std::unique_ptr<Entity>>& entities) {
            RealmVisibility visibility;
            for (const auto& entity : entities) {
                if (!entity) continue;
                const auto id = entity->get_id().get_value();
                if (!entity->is_visible()) visibility.hidden_entities.push_back(id);
                for (auto* element : entity->get_all_elements()) {
                    if (element && !element->is_visible())
                        visibility.hidden_elements.push_back({id, element->get_id().get_value()});
                }
            }
            if (!visibility.empty()) (void)resolve_visibility_targets(entities, visibility);
            return visibility;
        }
    }

    namespace {
        struct RealmParentLink {
            uint64_t child_id = 0;
            uint64_t parent_id = 0;
            template<class Archive>
            void serialize(Archive& archive) {
                archive(cereal::make_nvp("child_id", child_id),
                        cereal::make_nvp("parent_id", parent_id));
            }
        };
        struct RealmHierarchy {
            int version = 1;
            std::vector<RealmParentLink> links;
            template<class Archive>
            void serialize(Archive& archive) {
                archive(cereal::make_nvp("version", version),
                        cereal::make_nvp("links", links));
            }
        };
        struct ResolvedParentLink { Entity* child; Entity* parent; };

        // Optional at the Realm level only. Do not catch errors in a present
        // payload; the vendored Cereal reader differentiates missing NVP.
        template<class Record>
        bool read_optional_extension(cereal::JSONInputArchive& archive,
                                     const char* name, Record& record) {
            archive.setNextName(name);
            try {
                archive.startNode();
            } catch (const cereal::Exception& e) {
                if (std::string(e.what()) ==
                    "JSON Parsing failed - provided NVP (" + std::string(name) + ") not found")
                    return false;
                throw;
            }
            if (!archive.getNodeName())
                throw cereal::Exception("Realm extension must be a nonempty object");
            record.serialize(archive);
            archive.finishNode();
            return true;
        }

        std::vector<ResolvedParentLink> resolve_hierarchy(
            const std::vector<std::unique_ptr<Entity>>& entities,
            const RealmHierarchy& hierarchy) {
            if (hierarchy.version != 1)
                throw cereal::Exception("Unsupported Realm hierarchy version");
            std::unordered_map<uint64_t, Entity*> owners;
            for (const auto& entity : entities) {
                if (!entity) continue;
                const auto inserted = owners.emplace(entity->get_id().get_value(), entity.get());
                if (!inserted.second) inserted.first->second = nullptr;
            }
            const auto resolve = [&](uint64_t id) {
                auto it = owners.find(id);
                if (!id || it == owners.end() || !it->second)
                    throw cereal::Exception("Missing or ambiguous Realm hierarchy endpoint");
                return it->second;
            };
            std::unordered_set<Entity*> checked;
            const auto require_transform = [&](Entity* entity) {
                if (!checked.insert(entity).second) return;
                size_t count = 0;
                for (auto* element : entity->get_all_elements())
                    if (dynamic_cast<Transform*>(element)) ++count;
                if (count != 1)
                    throw cereal::Exception("Realm hierarchy endpoint requires exactly one Transform");
            };
            std::vector<ResolvedParentLink> links;
            std::unordered_map<Entity*, Entity*> parents;
            for (const auto& record : hierarchy.links) {
                auto* child = resolve(record.child_id);
                auto* parent = resolve(record.parent_id);
                if (child == parent || !parents.emplace(child, parent).second)
                    throw cereal::Exception("Self-parent or duplicate Realm hierarchy edge");
                require_transform(child);
                require_transform(parent);
                links.push_back({child, parent});
            }
            // Bounded iterative validation before touching any link.
            for (const auto& link : links) {
                auto* current = link.child;
                size_t depth = 0;
                std::unordered_set<Entity*> visited;
                while (parents.count(current)) {
                    if (!visited.insert(current).second || ++depth > 256)
                        throw cereal::Exception("Cyclic or excessively deep Realm hierarchy");
                    current = parents.at(current);
                }
            }
            return links;
        }

        RealmHierarchy capture_hierarchy(const std::vector<std::unique_ptr<Entity>>& entities) {
            RealmHierarchy hierarchy;
            std::unordered_set<Entity*> members;
            for (const auto& entity : entities) if (entity) members.insert(entity.get());
            std::unordered_set<Entity*> listed;
            for (const auto& entity : entities) {
                if (!entity) continue;
                // Serialize actual sibling order, not just the entity vector order.
                for (auto* child : entity->get_children()) {
                    if (!members.count(child) || child->get_parent() != entity.get() ||
                        !listed.insert(child).second)
                        throw cereal::Exception("Inconsistent or external Realm child link");
                    hierarchy.links.push_back({child->get_id().get_value(), entity->get_id().get_value()});
                }
            }
            for (const auto& entity : entities) {
                if (!entity) continue;
                auto* parent = entity->get_parent();
                if (parent && (!members.count(parent) || !listed.count(entity.get())))
                    throw cereal::Exception("Inconsistent or external Realm parent link");
                auto* transform = entity->get_element<Transform>();
                auto* expected = parent ? parent->get_element<Transform>() : nullptr;
                if ((parent && (!transform || !expected)) ||
                    (transform && transform->get_parent() != expected))
                    throw cereal::Exception("Entity and Transform hierarchy disagree");
            }
            if (!hierarchy.links.empty()) (void)resolve_hierarchy(entities, hierarchy);
            return hierarchy;
        }
    }

    // Serialization
    template <class Archive>
    void Realm::serialize(Archive& archive) {
        archive(
            cereal::make_nvp("name", pimpl->name),
            cereal::make_nvp("path", pimpl->path),
            cereal::make_nvp("main_camera_entity_id", pimpl->main_camera_entity_id),
            cereal::make_nvp("entities", pimpl->entities)
        );
        if constexpr (std::is_same_v<Archive, cereal::JSONOutputArchive>) {
            auto visibility = capture_visibility(pimpl->entities);
            if (!visibility.empty())
                archive(cereal::make_nvp("realm_visibility", visibility));
            auto hierarchy = capture_hierarchy(pimpl->entities);
            if (!hierarchy.links.empty())
                archive(cereal::make_nvp("realm_hierarchy", hierarchy));
        } else if constexpr (std::is_same_v<Archive, cereal::JSONInputArchive>) {
            RealmVisibility visibility;
            RealmHierarchy hierarchy;
            const bool has_visibility = read_optional_extension(archive, "realm_visibility", visibility);
            const bool has_hierarchy = read_optional_extension(archive, "realm_hierarchy", hierarchy);
            const auto targets = has_visibility
                ? resolve_visibility_targets(pimpl->entities, visibility) : VisibilityTargets{};
            const auto links = has_hierarchy
                ? resolve_hierarchy(pimpl->entities, hierarchy) : std::vector<ResolvedParentLink>{};
            // Cereal replaced the constructor-created elements. Rebuild all
            // caches and owner pointers before attaching any archive edge.
            for (auto& entity : pimpl->entities)
                if (entity) entity->prepare_loaded_elements();
            for (auto* entity : targets.entities) entity->set_visible(false);
            for (auto* element : targets.elements) element->set_visibility(false);
            for (const auto& link : links) link.child->restore_parent_link(link.parent);
        }
    }

} // namespace Salix