#pragma once
#include <filesystem>
#include <optional>
#include <string>

namespace Salix::project_navigation {
    // Private Engine implementation. Main-thread navigation only.
    // No OS folder lookup, global state, project activation or destructor writes.
    class Preferences {
    public:
        std::filesystem::path load(const std::filesystem::path& preferences_directory);
        void remember(const std::filesystem::path& directory);
        bool is_enabled() const { return enabled; }
        bool is_available() const { return !file.empty() && !blocked; }
        const std::string& diagnostic() const { return error; }
        bool set_enabled(bool value,const std::filesystem::path& session_directory);
    private:
        std::filesystem::path file;
        std::filesystem::path persisted_directory;
        std::optional<std::string> baseline; // exact bytes; nullopt means absent
        bool enabled=true;
        bool blocked=false;
        std::string error;
    };

    // Independent workspace policy in a separate versioned preference file.
    // Absent file/default host preserves historical automatic behaviour.
    class WorkspacePreferences {
    public:
        void load(const std::filesystem::path& preferences_directory);
        bool is_enabled() const { return enabled; }
        bool is_available() const { return !file.empty() && !blocked; }
        const std::string& diagnostic() const { return error; }
        bool set_enabled(bool value);
    private:
        std::filesystem::path file;
        std::optional<std::string> baseline;
        bool enabled=true;
        bool blocked=false;
        std::string error;
    };

    // Preserve the existing narrow dialog API; reject lossy conversion.
    std::string picker_directory(const std::filesystem::path& directory);
    // Only create the two app-owned children below an existing Documents root.
    std::string prepare_projects_directory(const std::filesystem::path& directory);
    bool prepare_preferences_directory(const std::filesystem::path& directory,std::string& error);
    bool open_preferences_directory(const std::filesystem::path& directory,std::string& error);
}
