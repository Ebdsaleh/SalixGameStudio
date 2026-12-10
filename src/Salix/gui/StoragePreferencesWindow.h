#pragma once
#include <Salix/core/Core.h>
#include <string>

namespace Salix {
    class ProjectManager;
    // Desktop authoring UI shared by Launcher and Editor. Caller owns transient
    // window state. No file mutation unless an explicit control is activated.
    SALIX_API void draw_storage_preferences_window(ProjectManager* projects,bool& visible,std::string& status);
}
