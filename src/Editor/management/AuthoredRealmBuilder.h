// Editor/management/AuthoredRealmBuilder.h
#pragma once
#include <Editor/management/RealmLoader.h>
#include <Salix/ecs/Realm.h>
#include <Salix/management/ProjectRenderingSettings.h>
#include <memory>
#include <cstdint>

namespace Salix {
    class IRenderer;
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

    // Synchronous asset/geometry verification using a caller-owned renderer
    // ready to load and destroy textures. Empty diagnostic means success.
    // Uses a fresh local cache; no texture or Realm ownership escapes.
    // Texture acquisition may touch backend graphics state.
    // Does not run gameplay lifecycle or write a runtime artifact.
    EDITOR_API std::string validate_planar_realm_assets_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer);

    struct AuthoredRealmStageResult {
        std::uintmax_t bytes_written = 0;
        std::string error;
    };

    // Serialize the same asset-verified detached candidate into an exclusively
    // created child directory of an existing absolute staging parent. Discard
    // the temporary archive before returning, even on failure. No final output
    // path, reload, publication, descriptor edit or live session mutation.
    // Success reports nonzero bytes_written and an empty diagnostic; failure
    // reports zero bytes and a diagnostic (including cleanup failure).
    // Same renderer/thread/context requirements as asset verification.
    EDITOR_API AuthoredRealmStageResult validate_planar_realm_staging_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer,
        const std::string& absolute_staging_parent);

    // Same private stage, then load the self-generated runtime archive via
    // Realm::load_from_file using a second isolated asset cache. Compare the
    // supported live semantics before discarding both candidates and the file.
    // No arbitrary archive input, publication or gameplay session activation.
    EDITOR_API AuthoredRealmStageResult validate_planar_realm_roundtrip_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer,
        const std::string& absolute_staging_parent);

    struct AuthoredRealmPublicationResult {
        bool published = false;
        std::uintmax_t bytes_written = 0;
        std::string error;
        // A successful move is irreversible here. Cleanup failure after it
        // is a warning, not a false report that nothing was published.
        std::string cleanup_warning;
    };

    // Create-only authored draft from current archetypes, not the saved
    // file or live runtime Realm. Structural roundtrip only: no asset
    // decoding, script loading, snapshot changes or descriptor updates.
    // YAML v1, destination .yaml/.yml or native .realmy/.rlmy below project Assets/Realms.
    // Reject duplicate component types (v1 mapping cannot represent them).
    EDITOR_API AuthoredRealmPublicationResult publish_authored_realm_draft(
        const std::vector<EntityArchetype>& entities, const std::string& realm_name,
        const std::string& absolute_project_root, const std::string& absolute_destination);

    // Workspace save only: expected_source enables replacement of an
    // existing authored file after exact-byte conflict checks. Otherwise
    // create-only. Verified bytes are prepared before the publication point.
    // Cooperative filesystem, not an atomic compare-and-swap with other writers.
    EDITOR_API AuthoredRealmPublicationResult publish_workspace_realm_save(
        const std::vector<EntityArchetype>& entities, const std::string& realm_name,
        const std::string& absolute_project_root, const std::string& absolute_destination,
        const std::optional<std::string>& expected_source, std::string& verified_bytes);

    // Native workspace caller may supply a preallocated document identity.
    // Ordinary native Save must match the identity in the captured source.
    // Empty identity generates one for a new native document.
    EDITOR_API AuthoredRealmPublicationResult publish_workspace_realm_save(
        const std::vector<EntityArchetype>& entities, const std::string& realm_name,
        const std::string& absolute_project_root, const std::string& absolute_destination,
        const std::optional<std::string>& expected_source, std::string& verified_bytes,
        const std::string& document_guid);

    // Create-only publication of the exact verified staged JSON. Destination
    // must be absolute, with an existing canonical parent below (or equal to)
    // project Assets/Realms, and an unused ordinary filename. Never replace.
    // No descriptor changes, launch, authored saves or live Realm activation.
    // Same synchronous renderer/context requirements as roundtrip validation.
    // On failure published=false and bytes_written=0. On success published=true,
    // bytes_written>0 and error.empty(); cleanup_warning may be nonempty.
    EDITOR_API AuthoredRealmPublicationResult publish_planar_realm_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer,
        const std::string& absolute_destination);
}
