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
}
