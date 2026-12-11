// Editor/management/RealmLoader.h

#pragma once
#include <Editor/EditorAPI.h>
#include <Editor/Archetypes.h>
#include <vector>
#include <string>
#include <optional>
#include <filesystem>

namespace Salix {

    // This is the function DECLARATION.
    // It tells the compiler "this function exists somewhere."
    EDITOR_API std::vector<EntityArchetype> load_archetypes_from_file(const std::string& filepath);

    // Strict conversion input; distinct from the permissive Editor preview
    // reader above. A valid empty document is not a parse failure.
    struct AuthoredRealmDocument {
        std::optional<double> file_version;
        std::string name;
        std::vector<EntityArchetype> entities;
        SimpleGuid main_camera_entity_id = SimpleGuid::invalid();
    };

    struct AuthoredRealmReadResult {
        std::optional<AuthoredRealmDocument> document;
        std::string error;
    };

    // Structural validation only. No live entities, reflection setters,
    // asset loads, script lifecycle or output file writes.
    EDITOR_API AuthoredRealmReadResult read_authored_realm_for_conversion(const std::string& filepath);

    // Strict read of the exact captured source bytes; additionally bounds
    // nested property traversal for detached authoring documents.
    EDITOR_API AuthoredRealmReadResult read_authored_realm_text(const std::string& bytes);

    // Path-aware strict read of the exact captured source. Native YAML requires
    // its envelope and native suffix; legacy paths retain the old text parser.
    // On success optional identity is set (empty for legacy); on failure unchanged.
    EDITOR_API AuthoredRealmReadResult read_authored_realm_source(
        const std::string& bytes, const std::filesystem::path& source,
        std::string* document_guid = nullptr);

    // Initial built-in Planar2D conversion profile. Includes structural
    // parsing, property checks and project-relative asset preflight.
    // Success does not establish runtime readiness or persistence.
    EDITOR_API AuthoredRealmReadResult read_planar_realm_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root);

} // namespace Salix