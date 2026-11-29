// Editor/Archetypes.cpp
#include <Salix/serialization/YamlConverters.h>
#include <Editor/Archetypes.h>
#include <algorithm>


namespace Salix {

    // --- Implementation for ElementArchetype ---

    bool ElementArchetype::base_properties_are_different(const ElementArchetype& other) const {
        // Compare authored metadata only; the derived editor state is not data.
        return id != other.id ||
               type_name != other.type_name ||
               name != other.name ||
               owner_id != other.owner_id ||
               allows_duplication != other.allows_duplication ||
               is_visible != other.is_visible ||
               display_order != other.display_order;
    }

    bool ElementArchetype::data_is_different(const ElementArchetype& other) const {
        // Property values include maps, sequences and nulls, not just scalars.
        return !YAML::debug_compare_yaml(data, other.data);
    }

    bool ElementArchetype::is_different_from(const ElementArchetype& other) const {
        return base_properties_are_different(other) || data_is_different(other);
    }

    // --- Implementation for EntityArchetype ---

    bool EntityArchetype::is_different_from(const EntityArchetype& other) const {
        if (id != other.id || name != other.name ||
            parent_id != other.parent_id || child_ids != other.child_ids ||
            is_visible != other.is_visible || display_order != other.display_order ||
            elements.size() != other.elements.size()) {
            return true;
        }

        // Component storage order is not significant. Match stable IDs, then
        // compare the full authored component, including nested property data.
        for (const auto& element : elements) {
            const auto match = std::find_if(other.elements.begin(), other.elements.end(),
                [&](const ElementArchetype& candidate) { return candidate.id == element.id; });
            if (match == other.elements.end() || element.is_different_from(*match)) {
                return true;
            }
        }
        return false;
    }

    const std::vector<ElementArchetype*> EntityArchetype::get_elements_by_type_name(const std::string& type_name)  {
        std::vector<ElementArchetype*> found_elements;
        if (type_name.empty()) { return found_elements; }
        for (auto& element_it : this->elements) {
            if (element_it.type_name == type_name) {
                found_elements.push_back(&element_it);
            }
        }
        return found_elements;
    }

    ElementArchetype* EntityArchetype::get_element_by_id(const SimpleGuid& element_id) {
        ElementArchetype* found_element = nullptr;
        for (auto& element_it : this->elements) {
            if (element_it.id == element_id) {
                found_element = &element_it;
                break;
            }
        }
        return found_element;
    }

    SimpleGuid EntityArchetype::get_primary_transform_id() {
        ElementArchetype* primary_transform = nullptr;

        // Find the first transform that is marked as non-duplicable.
        for (auto& element : elements) {
            if (element.type_name == "Transform" && !element.allows_duplication) {
                primary_transform = &element;
                break; // Found the primary, no need to search further.
            }
        }

        // If we found a primary one, return its ID.
        if (primary_transform) {
            return primary_transform->id;
        }

        // If no primary was found, fall back to returning the ID of the very first transform in the list.
        for (auto& element : elements) {
            if (element.type_name == "Transform") {
                return element.id; // Return the first one we find.
            }
        }

        // If no transforms were found at all, return invalid.
        return SimpleGuid::invalid();
    }
    
    bool EntityArchetype::has_element_of_type(const std::string& type_name) const {
        for (const auto& element : elements) {
            if (element.type_name == type_name) {
                // As soon as we find one, we can stop and return true.
                return true;
            }
        }
        // If we finish the loop without finding one, return false.
        return false;
    }
}  // namespace Salix