// Salix/management/ProjectDescriptor.h
#pragma once
#include <Salix/core/Core.h>
#include <Salix/management/ProjectConfig.h>

namespace Salix {
    // Read a single project descriptor into the shared typed model.
    // No project activation, asset loading, DLL loading, cwd/global
    // changes or writes. On failure output is unchanged and error is set.
    // Project root and filename are derived from the selected file.
    SALIX_API bool read_project_descriptor(const std::filesystem::path& file,
                                           ProjectConfig& output,
                                           std::string& error);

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
    SALIX_API bool read_editor_project_selection(const std::filesystem::path& file,
                                                 ProjectConfig& output,
                                                 std::filesystem::path& realm_file,
                                                 std::string& error);
}
