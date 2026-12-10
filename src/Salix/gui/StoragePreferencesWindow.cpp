#include <Salix/gui/StoragePreferencesWindow.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <imgui.h>
#include <exception>
#include <iostream>

namespace Salix {
    namespace {
        std::string display_path(const std::filesystem::path& path) {
            if (path.empty()) return "(unavailable)";
            try {return path.u8string();}
            catch (const std::exception&) {return "(path cannot be displayed)";}
        }
    }

    void draw_storage_preferences_window(ProjectManager* projects,bool& visible,std::string& status) {
        if (!visible) return;
        const auto* viewport=ImGui::GetMainViewport();
        ImGui::SetNextWindowSize(ImVec2(560,340),ImGuiCond_Appearing);
        ImGui::SetNextWindowPos(viewport->GetCenter(),ImGuiCond_Appearing,ImVec2(.5f,.5f));
        if (ImGui::Begin("Preferences",&visible,ImGuiWindowFlags_NoDocking|ImGuiWindowFlags_NoSavedSettings)) {
            ImGui::TextUnformatted("Storage and project navigation");
            ImGui::Separator();
            if (projects) {
                const auto& paths=projects->user_storage_paths();
                ImGui::TextWrapped("Preferences: %s",display_path(paths.preferences_directory).c_str());
                ImGui::TextWrapped("Default Projects: %s",display_path(paths.projects_directory).c_str());
                ImGui::TextWrapped("Regenerable Cache: %s",display_path(paths.cache_directory).c_str());
                ImGui::Separator();
                bool remember=projects->project_navigation_persistence_enabled();
                const bool available=projects->project_navigation_persistence_available();
                ImGui::BeginDisabled(!available);
                if (ImGui::Checkbox("Remember last project directory across restarts",&remember)) {
                    status=projects->set_project_navigation_persistence(remember)
                        ?"Navigation preference saved.":"Preference change not verified; see diagnostic.";
                }
                ImGui::EndDisabled();
                ImGui::TextWrapped("Session navigation remains available even when restart persistence is off.");
                const auto diagnostic=projects->project_navigation_diagnostic();
                if (!diagnostic.empty()) ImGui::TextWrapped("Storage diagnostic: %s",diagnostic.c_str());
                ImGui::BeginDisabled(paths.preferences_directory.empty());
                if (ImGui::Button("Open Preferences Folder")) {
                    std::string error;
                    if (projects->open_preferences_folder(error)) status="Windows accepted the folder-open request.";
                    else {
                        status="Open Preferences Folder failed: "+error;
                        std::cerr<<"[User Storage] "<<status<<'\n';
                    }
                }
                ImGui::EndDisabled();
            } else ImGui::TextUnformatted("No project manager available.");
            if (!status.empty()) ImGui::TextWrapped("%s",status.c_str());
            if (ImGui::Button("Close")) visible=false;
        }
        ImGui::End();
    }
}
