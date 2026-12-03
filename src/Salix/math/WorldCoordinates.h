// Salix/math/WorldCoordinates.h
#pragma once
#include <glm/glm.hpp>

namespace Salix {

    // Mathematical conventions only; not yet persisted project settings.
    // Existing engine math is Legacy. New projects will expose SalixStandard
    // after the project, authoring and gameplay boundaries are integrated.
    enum class WorldCoordinateConvention {
        Legacy,         // +X right, +Y up, -Z forward
        SalixStandard   // +X right, +Y up, +Z forward
    };

    // Convert a position or ordinary direction between the two conventions.
    // Both share the same world origin and units. No camera or screen mapping.
    // Callers must supply valid conventions; serialized values will require
    // validation at the eventual project-loading boundary.
    inline glm::vec3 convert_world_vector(const glm::vec3& value,
                                         WorldCoordinateConvention source,
                                         WorldCoordinateConvention destination) {
        if (source == destination) return value;
        return glm::vec3(value.x, value.y, -value.z);
    }

    // Convert an affine transform whose input AND output coordinate bases
    // change together: M' = S * M * S, where S = diag(1,1,-1,1).
    // This preserves composition, translation, rotation and signed scale.
    // Do not pass projection matrices or use this as an Euler-angle adapter.
    inline glm::mat4 convert_world_transform(const glm::mat4& value,
                                            WorldCoordinateConvention source,
                                            WorldCoordinateConvention destination) {
        if (source == destination) return value;
        glm::mat4 reflection(1.0f);
        reflection[2][2] = -1.0f;
        return reflection * value * reflection;
    }

} // namespace Salix
