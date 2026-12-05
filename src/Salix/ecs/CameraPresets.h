// Salix/ecs/CameraPresets.h
#pragma once
#include <Salix/ecs/Camera.h>
#include <optional>

namespace Salix {

    // One-shot authoring choices, not additional projection modes or
    // persisted camera types. Angles use the existing canonical local
    // Transform convention (degrees, -Z forward).
    enum class CameraPreset {
        Perspective, Orthographic, Isometric, Dimetric2To1,
        TopDown, SideScrolling, FirstPerson, ThirdPerson, Custom
    };

    struct CameraPresetSettings {
        ProjectionMode projection;
        glm::vec3 local_rotation;
    };

    inline std::optional<CameraPresetSettings> get_camera_preset(CameraPreset preset) {
        using P = ProjectionMode;
        switch (preset) {
            case CameraPreset::Perspective:
                return CameraPresetSettings{P::Perspective, {0.0f, 0.0f, 0.0f}};
            case CameraPreset::Orthographic:
            case CameraPreset::SideScrolling:
                return CameraPresetSettings{P::Orthographic, {0.0f, 0.0f, 0.0f}};
            case CameraPreset::Isometric:
                return CameraPresetSettings{P::Orthographic, {-35.2643897f, 45.0f, 0.0f}};
            case CameraPreset::Dimetric2To1:
                return CameraPresetSettings{P::Orthographic, {-30.0f, 45.0f, 0.0f}};
            case CameraPreset::TopDown:
                return CameraPresetSettings{P::Orthographic, {-90.0f, 0.0f, 0.0f}};
            case CameraPreset::FirstPerson:
                return CameraPresetSettings{P::Perspective, {0.0f, 0.0f, 0.0f}};
            case CameraPreset::ThirdPerson:
                return CameraPresetSettings{P::Perspective, {-15.0f, 0.0f, 0.0f}};
            case CameraPreset::Custom:
                return std::nullopt;
        }
        return std::nullopt;
    }

    // Explicitly apply to one Camera and its owner's LOCAL rotation.
    // Preserve position, scale, projection sizes, clipping and activation.
    // Parented cameras inherit their rig's orientation as before. The
    // named world views assume an unrotated rig. No controller or target
    // positioning is installed. Custom, unknown and ownerless are no-ops.
    inline bool apply_camera_preset(Camera& camera, CameraPreset preset) {
        const auto settings = get_camera_preset(preset);
        if (!settings) return false;
        auto* transform = camera.get_transform();
        if (!transform) return false;
        const auto& r = settings->local_rotation;
        transform->set_rotation(r.x, r.y, r.z);
        camera.set_projection_mode(settings->projection);
        return true;
    }

} // namespace Salix
