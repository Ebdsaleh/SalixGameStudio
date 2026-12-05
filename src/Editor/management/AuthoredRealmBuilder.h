// Editor/management/AuthoredRealmBuilder.h
#pragma once
#include <Editor/management/RealmLoader.h>
#include <Salix/ecs/Realm.h>
#include <Salix/management/ProjectRenderingSettings.h>
#include <memory>

namespace Salix {
    // Detached construction only. The document retains authoring metadata
    // and derived texture hints that are not live component properties.
    struct AuthoredRealmBuildResult {
        std::optional<AuthoredRealmDocument> document;
        std::unique_ptr<Realm> realm;
        std::string error;
    };

    // Re-read and preflight the source, construct only known built-ins,
    // link hierarchy before applying local TRS, validate selected camera.
    // No asset decoding, on_load, script factories, save or publication.
    EDITOR_API AuthoredRealmBuildResult build_planar_realm_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings);
}
