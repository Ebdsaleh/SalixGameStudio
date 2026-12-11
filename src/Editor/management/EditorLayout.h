#pragma once
#include <Salix/core/Core.h>
#include <optional>
#include <array>
#include <filesystem>
#include <string>
#include <vector>
#include <imgui/imgui.h>

namespace Salix { class ProjectManager; struct UserStoragePaths; }

namespace Salix::editor_layout {
    // Private Editor workspace data, separate from project/Realm serialization.
    inline constexpr std::array<const char*,7> titles{
        "World Tree","Scrying Mirror","Realm Designer","Realm Portal",
        "Theme Editor Panel","Project Settings","Camera Debug Info"};
    inline constexpr std::array<const char*,6> panel_names{
        "World Tree Panel","Scrying Mirror Panel","Realm Designer Panel",
        "Realm Portal Panel","Theme Editor Panel","Project Settings Panel"};
    struct Node { char axis='L'; float ratio=0; };
    struct Panel {
        int leaf=-1; // Index in preorder tree; -1 = individual floating window.
        bool visible=true;
        float x=.1f,y=.1f,w=.4f,h=.4f;
        bool collapsed=false;
        int order=-1;
    };
    struct Layout {
        std::vector<Node> nodes;
        int central_leaf=0;
        std::array<Panel,titles.size()> panels;
    };
    Layout initial_layout();
    // Session-owned personal layout store. The host supplies resolved paths;
    // no environment discovery, implicit writes on configuration, or CWD changes.
    class PersonalLayout {
    public:
        EDITOR_API void configure(const UserStoragePaths&);
        EDITOR_API bool restore(const ProjectManager&,Layout&,std::string& detail);
        EDITOR_API bool save(const ProjectManager&,const Layout&,std::string& detail);
        const std::filesystem::path& path() const {return file;}
    private:
        std::filesystem::path file,legacy;
        std::optional<std::string> baseline;
        std::string blocked_reason;
        bool baseline_valid=true;
    };
    bool read(const std::filesystem::path&,Layout&,std::string& error);
    bool write(const std::filesystem::path&,const Layout&,std::string& error);
    // Called only on the ImGui thread, with the Editor host begun but
    // before its DockSpace/panels are submitted.
    void apply(const Layout&,ImGuiID dockspace,ImVec2 display_size);
    Layout capture(ImGuiID dockspace,ImVec2 display_size,
                   const std::array<bool,titles.size()>& visible);
}
