// Editor/management/RealmLoader.cpp
#include <Salix/serialization/YamlConverters.h>
#include <Editor/management/RealmLoader.h>
#include <Editor/Archetypes.h>
#include <yaml-cpp/yaml.h>
#include <Salix/core/SimpleGuid.h>
#include <unordered_set>
#include <unordered_map>
#include <charconv>
#include <stdexcept>
#include <initializer_list>


namespace Salix {

    // This is the function DEFINITION.
    // It provides the actual implementation.
    std::vector<EntityArchetype> load_archetypes_from_file(const std::string& filepath) {
        std::vector<EntityArchetype> archetypes;
        
        try {
            YAML::Node realm_yaml = YAML::LoadFile(filepath);
            
            if (!realm_yaml["Entities"] || !realm_yaml["Entities"].IsSequence()) {
                std::cerr << "[RealmLoader] Invalid or missing 'Entities' node in YAML file: " << filepath << std::endl;
                return archetypes;
            }

            std::unordered_set<SimpleGuid> entity_ids;
            std::unordered_set<SimpleGuid> element_ids;
            std::cout << "[RealmLoader] Parsing " << realm_yaml["Entities"].size() << " entities..." << std::endl;

            for (const auto& entity_node : realm_yaml["Entities"]) {
                try {
                    if (!entity_node.IsMap()) {
                        std::cerr << "[RealmLoader] Invalid entity node (expected map)" << std::endl;
                        continue;
                    }

                    EntityArchetype entity;

                    // Required fields
                    if (!entity_node["name"] || !entity_node["id"]) {
                        std::cerr << "[RealmLoader] Entity missing required fields (name or id)" << std::endl;
                        continue;
                    }

                    entity.name = entity_node["name"].as<std::string>();
                    entity.id = entity_node["id"].as<SimpleGuid>();
                    if (!entity.id.is_valid() || entity_ids.count(entity.id)) {
                        std::cerr << "[RealmLoader] Invalid or duplicate entity ID: " << entity.id.get_value() << std::endl;
                        continue;
                    }

                    // Optional parent
                    if (entity_node["parent"] && !entity_node["parent"].IsNull()) {
                        // Convert parent to uint64_t first
                        uint64_t parent_value = entity_node["parent"].as<uint64_t>(0); // default to 0 if missing
                        entity.parent_id = (parent_value != 0) ? SimpleGuid::from_value(parent_value) : SimpleGuid::invalid();

                        // Safety check: prevent self-parenting
                        if (entity.parent_id == entity.id) {
                            std::cerr << "[RealmLoader] WARNING: Entity " << entity.id.get_value()
                                    << " cannot be its own parent! Setting as root." << std::endl;
                            entity.parent_id = SimpleGuid::invalid();
                        }
                    } else {
                        entity.parent_id = SimpleGuid::invalid(); // root entity
                    }

                    // Parse elements if they exist
                    if (entity_node["elements"] && entity_node["elements"].IsMap()) {
                        for (const auto& element_kv : entity_node["elements"]) {
                            // A malformed component key must not discard its owning entity.
                            if (!element_kv.first.IsScalar()) {
                                std::cerr << "    [Element] Invalid non-scalar component type" << std::endl;
                                continue;
                            }
                            const std::string type_name = element_kv.first.as<std::string>();
                            const YAML::Node& element_data = element_kv.second;

                            if (!element_data.IsMap()) {
                                std::cerr << "    [Element] Invalid element data for type: " << type_name << std::endl;
                                continue;
                            }

                            if (!element_data["id"]) {
                                std::cerr << "    [Element] Missing ID for element of type: " << type_name << std::endl;
                                continue;
                            }

                            try {
                                ElementArchetype element;
                                element.type_name = type_name;
                                element.id = element_data["id"].as<SimpleGuid>();
                                if (!element.id.is_valid() || element_ids.count(element.id)) {
                                    std::cerr << "    [Element] Invalid or duplicate element ID: " << element.id.get_value() << std::endl;
                                    continue;
                                }
                                // If the flag exists in the file, load it. Otherwise, the C++
                                // default of 'true' will be used. This makes it backwards-compatible.

                                // Assign the parent entity's ID to the element archetype
                                element.owner_id = entity.id;

                                if (element_data["allows_duplication"]) {
                                    element.allows_duplication = element_data["allows_duplication"].as<bool>();
                                }

                                // new implementation with a deep copy
                                element.data = YAML::Load(YAML::Dump(element_data)); // deep copy
                                element.data.remove("id");
                                element.data.remove("allows_duplication");

                                if (element.data["name"]) {
                                    // If a 'name' property exists in the YAML, use it.
                                    element.name = element.data["name"].as<std::string>();
                                } else {
                                    // Otherwise (for older files), default the name to the type_name
                                    // and add it to the data node for future saves.
                                    element.name = element.type_name;
                                    element.data["name"] = element.type_name;
                                }

                                entity.elements.push_back(element);
                                element_ids.insert(element.id);
                            } catch (const YAML::Exception& e) {
                                std::cerr << "    [Element] Error parsing element '" << type_name 
                                        << "': " << e.what() << std::endl;
                            }
                        }
                    }

                    archetypes.push_back(entity);
                    entity_ids.insert(entity.id);

                } catch (const YAML::Exception& e) {
                    std::cerr << "[RealmLoader] Error parsing entity: " << e.what() 
                            << " (line " << e.mark.line << ")" << std::endl;
                }
            }

            std::cout << "[RealmLoader] Successfully loaded " << archetypes.size() << " entities" << std::endl;
            
        } catch (const YAML::Exception& e) {
            std::cerr << "[RealmLoader] YAML error: " << e.what() 
                    << " (line " << e.mark.line << ")" << std::endl;
        } catch (const std::exception& e) {
            std::cerr << "[RealmLoader] Unexpected error: " << e.what() << std::endl;
        }

        return archetypes;
    }
    namespace {
        // Conversion must reject, never repair, an ambiguous record.
        void require_mapping(const YAML::Node& node, const std::string& where,
            std::initializer_list<const char*> allowed = {}) {
            if (!node.IsMap()) throw std::runtime_error(where + ": expected map");
            std::unordered_set<std::string> keys;
            for (const auto& entry : node) {
                if (!entry.first.IsScalar())
                    throw std::runtime_error(where + ": non-scalar key");
                const auto key = entry.first.as<std::string>();
                if (key.empty() || !keys.insert(key).second)
                    throw std::runtime_error(where + ": empty or duplicate key '" + key + "'");
                if (allowed.size() != 0) {
                    bool known = false;
                    for (const char* field : allowed) if (key == field) known = true;
                    if (!known) throw std::runtime_error(where + ": unsupported field '" + key + "'");
                }
            }
        }

        SimpleGuid read_decimal_id(const YAML::Node& node, const std::string& where, bool allow_zero) {
            if (!node.IsScalar()) throw std::runtime_error(where + ": expected decimal ID");
            const auto value = node.as<std::string>();
            uint64_t number = 0;
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), number, 10);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() ||
                (!allow_zero && number == 0))
                throw std::runtime_error(where + ": invalid decimal ID");
            return number == 0 ? SimpleGuid::invalid() : SimpleGuid::from_value(number);
        }
    }

    AuthoredRealmReadResult read_authored_realm_for_conversion(const std::string& filepath) {
        std::string where = "Realm";
        try {
            const auto documents = YAML::LoadAllFromFile(filepath);
            if (documents.size() != 1) throw std::runtime_error("expected exactly one YAML document");
            const auto& root = documents.front();
            require_mapping(root, where, {"RealmFileVersion", "Settings", "Entities"});
            AuthoredRealmDocument document;
            if (const auto version = root["RealmFileVersion"]) {
                where = "RealmFileVersion";
                const auto value = version.as<double>();
                if (value != 1.0) throw std::runtime_error("unsupported authored Realm version");
                document.file_version = value;
            }
            if (const auto settings = root["Settings"]) {
                where = "Settings";
                require_mapping(settings, where, {"name"});
                if (const auto name = settings["name"]) document.name = name.as<std::string>();
            }
            where = "Entities";
            const auto entities = root["Entities"];
            if (!entities || !entities.IsSequence())
                throw std::runtime_error("expected entity sequence");
            std::unordered_map<SimpleGuid, size_t> entity_indices;
            std::unordered_set<SimpleGuid> element_ids;
            for (const auto& node : entities) {
                where = "Entities[" + std::to_string(document.entities.size()) + "]";
                require_mapping(node, where, {"id", "name", "parent", "visible", "display_order", "elements"});
                EntityArchetype entity;
                entity.id = read_decimal_id(node["id"], where + ".id", false);
                entity.name = node["name"].as<std::string>();
                if (!entity_indices.emplace(entity.id, document.entities.size()).second)
                    throw std::runtime_error("duplicate entity ID");
                if (const auto parent = node["parent"]; parent && !parent.IsNull())
                    entity.parent_id = read_decimal_id(parent, where + ".parent", true);
                if (const auto visible = node["visible"]) entity.is_visible = visible.as<bool>();
                if (const auto order = node["display_order"]) entity.display_order = order.as<int>();
                if (const auto elements = node["elements"]) {
                    const auto entity_where = where;
                    require_mapping(elements, where + ".elements");
                    for (const auto& entry : elements) {
                        ElementArchetype element;
                        element.type_name = entry.first.as<std::string>();
                        where = entity_where + ".elements." + element.type_name;
                        const auto data = entry.second;
                        require_mapping(data, where);
                        element.id = read_decimal_id(data["id"], where + ".id", false);
                        if (!element_ids.insert(element.id).second)
                            throw std::runtime_error("duplicate element ID");
                        element.owner_id = entity.id;
                        if (const auto name = data["name"]) element.name = name.as<std::string>();
                        else element.name = element.type_name;
                        if (const auto visible = data["visible"]) element.is_visible = visible.as<bool>();
                        if (const auto duplicate = data["allows_duplication"])
                            element.allows_duplication = duplicate.as<bool>();
                        if (const auto order = data["display_order"]) element.display_order = order.as<int>();
                        element.data = YAML::Clone(data);
                        element.data.remove("id");
                        element.data.remove("allows_duplication");
                        element.data.remove("display_order");
                        element.data["name"] = element.name;
                        if (element.type_name == "Camera") {
                            if (const auto active = data["active"]; active && active.as<bool>()) {
                                if (document.main_camera_entity_id.is_valid())
                                    throw std::runtime_error("multiple active Cameras");
                                document.main_camera_entity_id = entity.id;
                            }
                        }
                        entity.elements.push_back(std::move(element));
                    }
                }
                document.entities.push_back(std::move(entity));
            }

            // Parent links are authoritative; reconstruct inverse child lists
            // in source order. Do not use the preview's cycle repair policy.
            for (const auto& child : document.entities) {
                if (!child.parent_id.is_valid()) continue;
                where = "Entity " + std::to_string(child.id.get_value()) + ".parent";
                const auto parent = entity_indices.find(child.parent_id);
                if (parent == entity_indices.end()) throw std::runtime_error("missing parent");
                document.entities[parent->second].child_ids.push_back(child.id);
            }
            std::unordered_set<SimpleGuid> complete;
            for (const auto& entity : document.entities) {
                if (complete.count(entity.id)) continue;
                std::unordered_set<SimpleGuid> path;
                auto current = entity.id;
                while (current.is_valid() && !complete.count(current)) {
                    where = "Entity " + std::to_string(current.get_value()) + ".parent";
                    if (!path.insert(current).second) throw std::runtime_error("cyclic parent hierarchy");
                    current = document.entities[entity_indices.at(current)].parent_id;
                }
                complete.insert(path.begin(), path.end());
            }
            return {std::move(document), {}};
        } catch (const std::exception& error) {
            return {std::nullopt, where + ": " + error.what()};
        }
    }
} // namespace Salix