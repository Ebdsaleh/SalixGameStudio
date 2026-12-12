// Editor/management/RealmLoader.cpp
#include <Salix/serialization/YamlConverters.h>
#include <Editor/management/RealmLoader.h>
#include <Salix/management/RealmFormat.h>
#include <Editor/Archetypes.h>
#include <yaml-cpp/yaml.h>
#include <Salix/core/SimpleGuid.h>
#include <unordered_set>
#include <unordered_map>
#include <charconv>
#include <stdexcept>
#include <initializer_list>
#include <filesystem>
#include <cmath>
#include <limits>
#include <utility>


namespace Salix {

    // This is the function DEFINITION.
    // It provides the actual implementation.
    std::vector<EntityArchetype> load_archetypes_from_file(const std::string& filepath) {
        std::vector<EntityArchetype> archetypes;
        
        try {
            if (is_native_realm_file(filepath)) {
                auto strict=read_authored_realm_for_conversion(filepath);
                if (!strict.document) throw std::runtime_error(strict.error);
                // Match the legacy vector API: inverse child links are
                // reconstructed by the manager, not by this recovery reader.
                for (auto& entity:strict.document->entities) entity.child_ids.clear();
                return std::move(strict.document->entities);
            }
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
                    if (const auto visible = entity_node["visible"])
                        entity.is_visible = visible.as<bool>(true);
                    if (const auto order = entity_node["display_order"])
                        entity.display_order = order.as<int>(0);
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
                                if (const auto visible = element_data["visible"])
                                    element.is_visible = visible.as<bool>(true);

                                if (const auto order = element_data["display_order"])
                                    element.display_order = order.as<int>(0);

                                if (element_data["allows_duplication"]) {
                                    element.allows_duplication = element_data["allows_duplication"].as<bool>();
                                }

                                // new implementation with a deep copy
                                element.data = YAML::Load(YAML::Dump(element_data)); // deep copy
                                element.data.remove("id");
                                element.data.remove("allows_duplication");
                                element.data.remove("display_order");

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

    static AuthoredRealmReadResult parse_authored_realm(const std::vector<YAML::Node>& documents) {
        std::string where = "Realm";
        try {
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
    AuthoredRealmReadResult read_authored_realm_for_conversion(const std::string& filepath) {
        try {
            if (is_native_realm_file(filepath)) {
                std::string error;
                const auto bytes=read_native_realm_bytes(filepath,error);
                if (!bytes) return {std::nullopt,std::move(error)};
                return read_authored_realm_source(*bytes,filepath);
            }
            return parse_authored_realm(YAML::LoadAllFromFile(filepath));
        } catch (const std::exception& error) {
            return {std::nullopt, std::string("Realm: ") + error.what()};
        }
    }

    namespace {
        // Bound the authoring-workspace input before copying or snapshotting
        // unknown properties. Recursive aliases also exhaust this depth limit.
        void check_workspace_yaml(const YAML::Node& node, unsigned depth, std::size_t& budget) {
            if (depth > 64 || budget == 0)
                throw std::runtime_error("authored document too deep or large");
            --budget;
            if (node.IsMap()) {
                require_mapping(node, "authored document");
                for (const auto& entry : node)
                    check_workspace_yaml(entry.second, depth+1, budget);
            } else if (node.IsSequence()) {
                for (const auto& item : node)
                    check_workspace_yaml(item, depth+1, budget);
            } else if (!node.IsScalar() && !node.IsNull()) {
                throw std::runtime_error("undefined authored property");
            }
        }
    }

    AuthoredRealmReadResult read_authored_realm_text(const std::string& bytes) {
        try {
            const auto documents = YAML::LoadAll(bytes);
            if (documents.size() != 1)
                throw std::runtime_error("expected exactly one YAML document");
            std::size_t budget = 1000000;
            check_workspace_yaml(documents.front(), 0, budget);
            return parse_authored_realm(documents);
        } catch (const std::exception& error) {
            return {std::nullopt, std::string("Realm: ") + error.what()};
        }
    }

    AuthoredRealmReadResult read_authored_realm_source(
        const std::string& bytes,const std::filesystem::path& source,
        std::string* document_guid) {
        try {
            const auto kind=realm_file_kind(source);
            const bool binary=has_native_realm_binary_magic(bytes);
            if (binary && kind!=RealmFileKind::NativeBinary)
                return {std::nullopt,"Native binary Realm has an incorrect suffix"};
            if (!binary && kind!=RealmFileKind::NativeYaml) {
                auto result=read_authored_realm_text(bytes);
                if (result.document && document_guid) document_guid->clear();
                return result;
            }
            std::string error;
            auto decoded=binary?decode_native_realm_binary(bytes,error):decode_native_realm_yaml(bytes,error);
            if (!decoded) return {std::nullopt,std::move(error)};
            auto result=parse_authored_realm({decoded->authored});
            if (!result.document) return result;
            // Native startup must not pass invalid names to debug validation
            // or exhaust the shared ID allocator. Match the established
            // workspace activation headroom; legacy recovery is unchanged.
            constexpr auto ceiling=(std::numeric_limits<std::uint64_t>::max)()-1000000;
            for (const auto& entity:result.document->entities) {
                if (entity.name.empty()) return {std::nullopt,"Native Realm: empty Entity name"};
                if (entity.id.get_value()>ceiling)
                    return {std::nullopt,"Native Realm: Entity ID exceeds allocation headroom"};
                for (const auto& element:entity.elements)
                    if (element.id.get_value()>ceiling)
                        return {std::nullopt,"Native Realm: Element ID exceeds allocation headroom"};
            }
            if (document_guid) document_guid->swap(decoded->document_guid);
            return result;
        } catch (const std::exception& e) {
            return {std::nullopt,std::string("Realm source: ")+e.what()};
        }
    }

    namespace {
        float finite_number(const YAML::Node& node) {
            const float value = node.as<float>();
            if (!std::isfinite(value)) throw std::runtime_error("nonfinite number");
            return value;
        }

        float number_or(const YAML::Node& data, const char* key, float fallback) {
            const auto node = data[key];
            return node ? finite_number(node) : fallback;
        }

        void validate_tuple(const YAML::Node& node, std::initializer_list<const char*> keys,
            bool unit_interval, bool nonzero, bool positive) {
            require_mapping(node, "numeric tuple", keys);
            for (const auto* key : keys) {
                const float value = finite_number(node[key]);
                if (unit_interval && (value < 0 || value > 1))
                    throw std::runtime_error("tuple value outside [0,1]");
                if (nonzero && value == 0) throw std::runtime_error("zero scale");
                if (positive && value <= 0) throw std::runtime_error("nonpositive size");
            }
        }

        void validate_texture_reference(const YAML::Node& node, const std::filesystem::path& root) {
            const auto value = node.as<std::string>();
            if (value.empty() || value.find_first_of(":\\") != std::string::npos ||
                value.find('\0') != std::string::npos)
                throw std::runtime_error("expected project-relative texture path");
            const std::filesystem::path relative(value);
            if (relative.is_absolute() || relative.has_root_name() || relative.has_root_directory())
                throw std::runtime_error("rooted texture path");
            auto first = relative.begin();
            if (first == relative.end() || *first != "Assets")
                throw std::runtime_error("texture must be below Assets");
            for (const auto& part : relative) {
                const auto name = part.string();
                if (name.empty() || name == "." || name == ".." ||
                    name.back() == '.' || name.back() == ' ')
                    throw std::runtime_error("invalid texture path segment");
            }
            const auto asset = std::filesystem::canonical(root / relative);
            auto actual = asset.begin();
            for (auto expected = root.begin(); expected != root.end(); ++expected, ++actual) {
                if (actual == asset.end() || *actual != *expected)
                    throw std::runtime_error("texture resolves outside project");
            }
            if (actual == asset.end() || *actual != "Assets" || !std::filesystem::is_regular_file(asset))
                throw std::runtime_error("texture is not a regular file below Assets");
        }

        void validate_builtin_properties(const ElementArchetype& element,
            const std::filesystem::path& root, bool selected_camera) {
            const auto& data = element.data;
            const auto& type = element.type_name;
            if (type == "Transform") {
                require_mapping(data, type, {"name", "visible", "position", "rotation", "scale", "parent_id"});
                if (const auto node = data["position"]) validate_tuple(node, {"x","y","z"}, false,false,false);
                if (const auto node = data["rotation"]) validate_tuple(node, {"x","y","z"}, false,false,false);
                if (const auto node = data["scale"]) validate_tuple(node, {"x","y","z"}, false,true,false);
                // Historical placeholder only. Entity.parent is authoritative.
                if (const auto node = data["parent_id"]; node && read_decimal_id(node, "parent_id", true).is_valid())
                    throw std::runtime_error("nonzero Transform.parent_id is unsupported; use Entity.parent");
            } else if (type == "BoxCollider") {
                require_mapping(data, type, {"name", "visible", "size"});
                if (const auto node = data["size"]) validate_tuple(node, {"x","y","z"}, false,false,true);
            } else if (type == "Camera") {
                require_mapping(data, type, {"name", "visible", "active", "projection_mode",
                    "field_of_view", "orthographic_size", "near_clip", "far_clip"});
                const auto mode = data["projection_mode"] ? data["projection_mode"].as<std::string>() : "Perspective";
                if (mode != "Perspective" && mode != "Orthographic")
                    throw std::runtime_error("unknown projection_mode");
                if (selected_camera && mode != "Orthographic")
                    throw std::runtime_error("selected planar Camera must be Orthographic");
                const float fov = number_or(data,"field_of_view",45.0f);
                const float height = number_or(data,"orthographic_size",10.0f);
                const float near_clip = number_or(data,"near_clip",.1f);
                const float far_clip = number_or(data,"far_clip",1000.0f);
                if (!(fov > 0 && fov < 180 && height > 0 && near_clip > 0 && far_clip > near_clip))
                    throw std::runtime_error("invalid Camera projection range");
            } else if (type == "Sprite2D") {
                require_mapping(data, type, {"name", "visible", "texture_path", "color", "offset",
                    "pivot", "flip_h", "flip_v", "use_entity_rotation", "local_rotation",
                    "sorting_layer", "width", "height"});
                validate_texture_reference(data["texture_path"], root);
                if (const auto node = data["color"]) validate_tuple(node, {"r","g","b","a"}, true,false,false);
                if (const auto node = data["offset"]) validate_tuple(node, {"x","y"}, false,false,false);
                if (const auto node = data["pivot"]) validate_tuple(node, {"x","y"}, true,false,false);
                for (const auto* key : {"flip_h","flip_v","use_entity_rotation"})
                    if (const auto node = data[key]) (void)node.as<bool>();
                (void)number_or(data,"local_rotation",0.0f);
                if (const auto node = data["sorting_layer"]) (void)node.as<int>();
                // Derived hints, not geometry. Verify actual decoded size later.
                for (const auto* key : {"width","height"})
                    if (const auto node = data[key]; node && node.as<int>() <= 0)
                        throw std::runtime_error("nonpositive texture dimension hint");
            } else {
                throw std::runtime_error("unsupported built-in conversion component");
            }
        }
    }

    AuthoredRealmReadResult read_planar_realm_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root) {
        auto result = read_authored_realm_for_conversion(filepath);
        if (!result.document) return result;
        std::string where = "project root";
        try {
            const std::filesystem::path requested(absolute_project_root);
            if (!requested.is_absolute() || !std::filesystem::is_directory(requested))
                throw std::runtime_error("expected existing absolute project directory");
            const auto root = std::filesystem::canonical(requested);
            const auto& document = *result.document;
            where = "Realm";
            if (!document.main_camera_entity_id.is_valid())
                throw std::runtime_error("explicit active Camera required");
            for (const auto& entity : document.entities) {
                where = "Entity " + std::to_string(entity.id.get_value());
                if (!entity.has_element_of_type("Transform") || !entity.has_element_of_type("BoxCollider"))
                    throw std::runtime_error("explicit Transform and BoxCollider required");
                const auto entity_where = where;
                for (const auto& element : entity.elements) {
                    where = entity_where + "." + element.type_name + " " + std::to_string(element.id.get_value());
                    const bool selected = element.type_name == "Camera" &&
                        document.main_camera_entity_id == entity.id;
                    if (selected && (!entity.is_visible || !element.is_visible))
                        throw std::runtime_error("selected Camera must be visible");
                    validate_builtin_properties(element,root,selected);
                }
            }
            return result;
        } catch (const std::exception& error) {
            return {std::nullopt, where + ": " + error.what()};
        }
    }
} // namespace Salix