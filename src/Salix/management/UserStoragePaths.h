#pragma once
#include <Salix/core/Core.h>
#include <filesystem>
#include <string>

namespace Salix {
    // Value-only desktop host policy. Empty fields mean unavailable or disabled.
    // The Cache child is deliberate: legacy personal layout data in its parent
    // is not disposable. No path here implies permission to remove a directory.
    struct UserStoragePaths {
        std::filesystem::path preferences_directory;
        std::filesystem::path projects_directory;
        std::filesystem::path cache_directory;
    };

    struct UserStoragePathResolution {
        UserStoragePaths paths;
        std::string documents_error;
        std::string local_app_data_error;
    };

    // Pure composition: suitable for isolated test roots and redirected folders.
    // No existence checks, directory creation, environment lookup or CWD changes.
    SALIX_API UserStoragePaths derive_user_storage_paths(
        const std::filesystem::path& documents,
        const std::filesystem::path& local_app_data);

    // Desktop host explicitly calls this once. Current Windows Known Folders,
    // not their original defaults. Resolves each root independently; failure
    // leaves the corresponding paths empty with an explanatory diagnostic.
    // Does not create directories or read/write preference files.
    SALIX_API UserStoragePathResolution resolve_user_storage_paths();
}
