// Salix/management/ProjectDescriptor.h
#pragma once
#include <Salix/core/Core.h>
#include <Salix/management/ProjectConfig.h>
#include <vector>

namespace Salix {
    // Read a single project descriptor into the shared typed model.
    // No project activation, asset loading, DLL loading, cwd/global
    // changes or writes. On failure output is unchanged and error is set.
    // Project root and filename are derived from the selected file.
    SALIX_API bool read_project_descriptor(const std::filesystem::path& file,
                                           ProjectConfig& output,
                                           std::string& error);

    // Capture the exact bytes from the same read used to validate the model.
    // All outputs except error remain unchanged on failure.
    SALIX_API bool read_project_descriptor_snapshot(const std::filesystem::path& file,
        ProjectConfig& output,std::string& saved_bytes,std::string& error);

    // Compare modeled configuration with captured bytes, without disk I/O.
    // Derived descriptor location fields are not authored configuration.
    SALIX_API bool project_configuration_matches_snapshot(const ProjectConfig& config,
        const std::string& saved_bytes);

    // Existing descriptor only. saved_bytes is the captured baseline, and is
    // updated only on success. Unchanged config never rewrites the file.
    // Changed canonical V1 YAML supported; reject unknown fields/JSON edits
    // rather than lose unmodeled data. No workspace/Realm publication.
    SALIX_API bool save_project_descriptor(const std::filesystem::path& file,
        const ProjectConfig& config,std::string& saved_bytes,std::string& error,
        std::string& warning);

    // Create a minimal authored Planar2D project in an existing empty
    // directory. Exact absolute .salixproj target; never overwrite. Stage
    // and preflight before publication. No selection, activation or root
    // changes. On failure error explains rejection/partial cleanup.
    SALIX_API bool create_authored_project(const std::filesystem::path& file,
                                           std::string& error);

    // Preflight an Editor selection without activating a runtime Project.
    // Require a declared starting Realm with the authored Entities sequence.
    // This checks the document shape, not the validity of every Entity.
    // On failure both outputs remain unchanged.
    SALIX_API bool read_editor_project_selection_snapshot(const std::filesystem::path& file,
        ProjectConfig& output,std::filesystem::path& realm_file,std::string& saved_bytes,
        std::string& error);
    SALIX_API bool read_editor_project_selection(const std::filesystem::path& file,
                                                 ProjectConfig& output,
                                                 std::filesystem::path& realm_file,
                                                 std::string& error);
    // Resolve an explicit authored Realm under one canonical project
    // Assets/Realms tree. Require exactly one root .salixproj and a valid
    // declared startup. Shape preflight only; no selection or writes.
    SALIX_API bool resolve_editor_realm_target(const std::filesystem::path& requested,
        std::filesystem::path& descriptor,std::filesystem::path& realm,std::string& error);
    // Host argument adapter: --open-realm PATH or one positional Realm path.
    // Other historical arguments remain ignored. An explicit malformed
    // request fails without mutating the output.
    SALIX_API bool parse_external_realm_arguments(const std::vector<std::string>& args,
        std::string& target,std::string& error);
}
