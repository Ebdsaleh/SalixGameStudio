// Salix/management/ProjectRenderingSettings.h
#pragma once
#include <cmath>
#include <string>
#include <cereal/cereal.hpp>
#include <cereal/types/string.hpp>
#include <cereal/archives/json.hpp>

namespace Salix {
    enum class ProjectRenderingIntent { Legacy, Planar2D, Spatial };

    // Version-one descriptor settings; not a pass activation.
    struct ProjectRenderingSettings {
        int version=1;
        ProjectRenderingIntent intent=ProjectRenderingIntent::Legacy;
        int logical_width=1280;
        int logical_height=720;
        float pixels_per_unit=100.0f;
        std::string presentation="Fit";

        bool is_valid() const {
            return version==1 &&
                (intent==ProjectRenderingIntent::Legacy ||
                 intent==ProjectRenderingIntent::Planar2D ||
                 intent==ProjectRenderingIntent::Spatial) &&
                logical_width>0 && logical_height>0 &&
                std::isfinite(pixels_per_unit) && pixels_per_unit>0 &&
                presentation=="Fit";
        }
        bool is_legacy_default() const {
            return is_valid() && intent==ProjectRenderingIntent::Legacy &&
                logical_width==1280 && logical_height==720 && pixels_per_unit==100;
        }
        template<class Archive>
        void save(Archive& archive) const {
            if (!is_valid()) throw cereal::Exception("Invalid project rendering settings");
            const std::string mode=intent==ProjectRenderingIntent::Planar2D?"Planar2D":
                intent==ProjectRenderingIntent::Spatial?"Spatial":"Legacy";
            archive(cereal::make_nvp("version",version),
                    cereal::make_nvp("intent",mode),
                    cereal::make_nvp("logical_width",logical_width),
                    cereal::make_nvp("logical_height",logical_height),
                    cereal::make_nvp("pixels_per_unit",pixels_per_unit),
                    cereal::make_nvp("presentation",presentation));
        }
        template<class Archive>
        void load(Archive& archive) {
            ProjectRenderingSettings next;
            std::string mode;
            archive(cereal::make_nvp("version",next.version),
                    cereal::make_nvp("intent",mode),
                    cereal::make_nvp("logical_width",next.logical_width),
                    cereal::make_nvp("logical_height",next.logical_height),
                    cereal::make_nvp("pixels_per_unit",next.pixels_per_unit),
                    cereal::make_nvp("presentation",next.presentation));
            if (mode=="Legacy") next.intent=ProjectRenderingIntent::Legacy;
            else if (mode=="Planar2D") next.intent=ProjectRenderingIntent::Planar2D;
            else if (mode=="Spatial") next.intent=ProjectRenderingIntent::Spatial;
            else throw cereal::Exception("Unknown project rendering intent");
            if (!next.is_valid()) throw cereal::Exception("Invalid project rendering settings");
            *this=next;
        }
    };

    // Only the exact missing NVP from the vendored Cereal startNode
    // is a legacy descriptor. Failures inside a present block propagate.
    // Reject array/empty nodes before searching their named members.
    inline void read_optional_project_rendering_settings(
        cereal::JSONInputArchive& archive,ProjectRenderingSettings& settings) {
        archive.setNextName("rendering_settings");
        try {
            archive.startNode();
        } catch (const cereal::Exception& e) {
            if (std::string(e.what())!=
                "JSON Parsing failed - provided NVP (rendering_settings) not found") throw;
            settings=ProjectRenderingSettings{};
            return;
        }
        if (!archive.getNodeName())
            throw cereal::Exception("Project rendering_settings must be a nonempty object");
        ProjectRenderingSettings next;
        next.load(archive);
        archive.finishNode();
        settings=next;
    }
}
