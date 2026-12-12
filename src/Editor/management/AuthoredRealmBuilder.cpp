// Editor/management/AuthoredRealmBuilder.cpp
#include <Editor/management/AuthoredRealmBuilder.h>
#include <Salix/management/RealmFormat.h>
#include <Salix/serialization/YamlConverters.h>
#include <Salix/ecs/Entity.h>
#include <Salix/ecs/Transform.h>
#include <Salix/ecs/BoxCollider.h>
#include <Salix/ecs/Sprite2D.h>
#include <Salix/ecs/Camera.h>
#include <Salix/math/PlanarCameraView.h>
#include <Salix/rendering/PlanarSpriteResolver.h>
#include <Salix/assets/AssetManager.h>
#include <filesystem>
#include <unordered_map>
#include <unordered_set>
#include <fstream>
#include <stdexcept>
#include <cmath>
#include <utility>
#include <atomic>
#include <chrono>
#include <system_error>
#include <algorithm>
#include <Salix/core/InitContext.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

namespace Salix {
    namespace {
        void apply_metadata(Element& live, const ElementArchetype& authored) {
            live.set_id(authored.id);
            live.set_name(authored.name);
            live.set_visibility(authored.is_visible);
        }

        void apply_builtin(Entity& owner, const ElementArchetype& authored) {
            const auto& data = authored.data;
            Element* live = nullptr;
            if (authored.type_name == "Transform") {
                auto* transform = owner.get_transform();
                if (!transform) throw std::runtime_error("missing mandatory Transform");
                if (const auto node = data["position"]) transform->set_position(node.as<Vector3>());
                if (const auto node = data["rotation"]) transform->set_rotation(node.as<Vector3>());
                if (const auto node = data["scale"]) transform->set_scale(node.as<Vector3>());
                live = transform;
            } else if (authored.type_name == "BoxCollider") {
                auto* box = owner.get_element<BoxCollider>();
                if (!box) throw std::runtime_error("missing mandatory BoxCollider");
                if (const auto node = data["size"]) box->set_size(node.as<Vector3>());
                live = box;
            } else if (authored.type_name == "Camera") {
                auto* camera = owner.add_element<Camera>();
                if (const auto node = data["projection_mode"])
                    camera->set_projection_mode(node.as<std::string>() == "Orthographic"
                        ? ProjectionMode::Orthographic : ProjectionMode::Perspective);
                if (const auto node = data["field_of_view"]) camera->set_field_of_view(node.as<float>());
                if (const auto node = data["orthographic_size"]) camera->set_orthographic_size(node.as<float>());
                if (const auto node = data["near_clip"]) camera->set_near_clip(node.as<float>());
                if (const auto node = data["far_clip"]) camera->set_far_clip(node.as<float>());
                // Selection is applied once, through the Realm, after all
                // entities and their local properties have been installed.
                live = camera;
            } else if (authored.type_name == "Sprite2D") {
                auto* sprite = owner.add_element<Sprite2D>();
                sprite->set_texture_path(data["texture_path"].as<std::string>());
                if (const auto node = data["color"]) sprite->set_color(node.as<Color>());
                if (const auto node = data["offset"]) sprite->set_offset(node.as<Vector2>());
                if (const auto node = data["pivot"]) sprite->set_pivot(node.as<Vector2>());
                if (const auto node = data["flip_h"]) sprite->set_flip_h(node.as<bool>());
                if (const auto node = data["flip_v"]) sprite->set_flip_v(node.as<bool>());
                if (const auto node = data["use_entity_rotation"]) sprite->set_use_entity_rotation(node.as<bool>());
                if (const auto node = data["local_rotation"]) sprite->set_local_rotation(node.as<float>());
                if (const auto node = data["sorting_layer"]) sprite->set_sorting_layer(node.as<int>());
                live = sprite;
            } else {
                throw std::runtime_error("unsupported built-in");
            }
            apply_metadata(*live, authored);
        }
    }

    AuthoredRealmBuildResult build_planar_realm_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings) {
        if (!settings.is_valid() || settings.intent != ProjectRenderingIntent::Planar2D)
            return {std::nullopt, nullptr, "explicit valid Planar2D settings required"};
        auto input = read_planar_realm_for_conversion(filepath, absolute_project_root);
        if (!input.document) return {std::nullopt, nullptr, std::move(input.error)};
        std::string where = "Realm construction";
        try {
            const auto& document = *input.document;
            // Bound the recursive Transform model evaluation before linking.
            // Structural preflight already established acyclic parent IDs.
            std::unordered_map<SimpleGuid, const EntityArchetype*> records;
            for (const auto& authored : document.entities) records.emplace(authored.id, &authored);
            for (const auto& authored : document.entities) {
                auto parent = authored.parent_id;
                unsigned depth = 0;
                while (parent.is_valid()) {
                    if (++depth > 256) throw std::runtime_error("hierarchy depth exceeds 256");
                    parent = records.at(parent)->parent_id;
                }
            }

            auto realm = std::make_unique<Realm>(document.name);
            std::unordered_map<SimpleGuid, Entity*> entities;
            // Preserve the authored entity sequence, including forward parent
            // references and equal-layer sprite submission order.
            for (const auto& authored : document.entities) {
                auto* entity = realm->create_entity(authored.id, authored.name);
                entity->set_visible(authored.is_visible);
                entities.emplace(authored.id, entity);
            }
            // Entity::set_parent preserves WORLD pose. Attach identity
            // transforms first so its decomposition cannot alter authored TRS.
            for (const auto& authored : document.entities) {
                if (!authored.parent_id.is_valid()) continue;
                auto* child = entities.at(authored.id);
                auto* parent = entities.at(authored.parent_id);
                child->set_parent(parent);
                if (child->get_parent() != parent ||
                    child->get_transform()->get_parent() != parent->get_transform())
                    throw std::runtime_error("parent link failed");
            }
            for (const auto& authored : document.entities) {
                where = "Entity " + std::to_string(authored.id.get_value());
                auto* entity = entities.at(authored.id);
                for (const auto& element : authored.elements) {
                    apply_builtin(*entity, element);
                    const auto* live = entity->get_element_by_id(element.id);
                    if (!live || element.type_name != live->get_class_name())
                        throw std::runtime_error("component identity mismatch");
                }
                if (entity->get_all_elements().size() != authored.elements.size())
                    throw std::runtime_error("component count mismatch");
            }
            // Finite local values alone do not guarantee a finite composed
            // model matrix (e.g. overflowing inherited scale/translation).
            for (const auto& authored : document.entities) {
                where = "Entity " + std::to_string(authored.id.get_value());
                const auto model = entities.at(authored.id)->get_transform()->get_model_matrix();
                for (int col=0; col<4; ++col)
                    for (int row=0; row<4; ++row)
                        if (!std::isfinite(model[col][row]))
                            throw std::runtime_error("nonfinite world transform");
            }
            where = "Selected Camera";
            auto* camera = entities.at(document.main_camera_entity_id)->get_element<Camera>();
            if (!camera || !resolve_planar_camera_view(*camera, settings.logical_width, settings.logical_height))
                throw std::runtime_error("invalid planar Camera view");
            realm->set_active_camera_entity(document.main_camera_entity_id);
            if (realm->get_active_camera() != camera || !camera->get_is_active())
                throw std::runtime_error("Camera activation failed");
            return {std::move(input.document), std::move(realm), {}};
        } catch (const std::exception& error) {
            return {std::nullopt, nullptr, where + ": " + error.what()};
        }
    }

    namespace {
    // Both gates use the exact same detached candidate and verification logic.
    // The caller must keep the cache alive until after candidate destruction.
    std::string verify_candidate_assets(AuthoredRealmBuildResult& candidate,
        const std::string& absolute_project_root, const ProjectRenderingSettings& settings,
        IRenderer& renderer, AssetManager& assets) {
        std::string where = "Asset validation";
        try {
            assets.initialize(&renderer);
            const auto root = std::filesystem::canonical(absolute_project_root);
            auto* camera = candidate.realm->get_entity_by_id(
                candidate.document->main_camera_entity_id)->get_element<Camera>();
            const auto view = resolve_planar_camera_view(*camera, settings.logical_width, settings.logical_height);
            if (!view || !planar_detail::representable(view->logical_offset.x) ||
                !planar_detail::representable(view->logical_offset.y))
                throw std::runtime_error("invalid planar Camera submission view");
            for (const auto& authored : candidate.document->entities) {
                auto* entity = candidate.realm->get_entity_by_id(authored.id);
                for (const auto& element : authored.elements) {
                    if (element.type_name != "Sprite2D") continue;
                    where = "Entity " + std::to_string(authored.id.get_value()) +
                        ".Sprite2D " + std::to_string(element.id.get_value());
                    auto* sprite = entity->get_element<Sprite2D>();
                    if (!sprite) throw std::runtime_error("missing live Sprite2D");
                    const auto relative = sprite->get_texture_path();
                    // The strict reader already checked canonical containment.
                    // Recheck immediately before the load; this is not a
                    // race-proof filesystem sandbox.
                    const auto absolute = std::filesystem::canonical(root / relative);
                    auto actual = absolute.begin();
                    for (auto expected = root.begin(); expected != root.end(); ++expected, ++actual)
                        if (actual == absolute.end() || *actual != *expected)
                            throw std::runtime_error("texture resolves outside project");
                    if (actual == absolute.end() || *actual != "Assets" ||
                        !std::filesystem::is_regular_file(absolute))
                        throw std::runtime_error("texture is not a regular file below Assets");
                    // AssetManager accepts absolute paths (path join replaces
                    // its global root). Restore the portable authored path;
                    // the setter does not modify the borrowed texture.
                    sprite->load_texture(&assets, absolute.string());
                    sprite->set_texture_path(relative);
                    if (!sprite->get_texture() || sprite->get_texture_width() <= 0 ||
                        sprite->get_texture_height() <= 0)
                        throw std::runtime_error("texture load failed: " + relative);
                    const auto& data = element.data;
                    if (const auto w = data["width"]; w && w.as<int>() != sprite->get_texture_width())
                        throw std::runtime_error("texture width hint mismatch: " + relative);
                    if (const auto h = data["height"]; h && h.as<int>() != sprite->get_texture_height())
                        throw std::runtime_error("texture height hint mismatch: " + relative);
                    // Even hidden sprites must be valid for subsequent
                    // visibility changes. Use exactly the shared resolver
                    // and submission preparation, not a draw call.
                    const auto resolved = resolve_planar_sprite(*sprite, *entity->get_transform(),
                        settings.pixels_per_unit);
                    if (!resolved || !planar_detail::prepare(*resolved, *view))
                        throw std::runtime_error("invalid planar sprite geometry");
                }
            }
            return {};
        } catch (const std::exception& error) {
            return where + ": " + error.what();
        }
    }

    // Compare live values, not a second serialization of the same archive.
    // Persisted scalar values must round-trip exactly. Derived matrices and
    // corners use a small finite mixed relative/absolute tolerance.
    bool equivalent_number(double a, double b) {
        return std::isfinite(a) && std::isfinite(b) &&
            std::abs(a-b) <= 1.0e-6 * (std::max)({1.0,std::abs(a),std::abs(b)});
    }

    template<class Matrix>
    bool equivalent_matrix(const Matrix& a, const Matrix& b) {
        for (int col=0; col<a.length(); ++col)
            for (int row=0; row<a[col].length(); ++row)
                if (!equivalent_number(a[col][row],b[col][row])) return false;
        return true;
    }

    bool equivalent_point(const glm::dvec2& a, const glm::dvec2& b) {
        return equivalent_number(a.x,b.x) && equivalent_number(a.y,b.y);
    }

    void require_equivalent(bool condition, const std::string& where,
        const char* field) {
        if (!condition)
            throw std::runtime_error("runtime reload mismatch: " + where + "." + field);
    }

    void verify_reloaded_realm(Realm& before, Realm& after,
        const ProjectRenderingSettings& settings) {
        require_equivalent(before.get_name()==after.get_name(), "Realm", "name");
        require_equivalent(before.get_path()==after.get_path(), "Realm", "path");
        require_equivalent(before.get_main_camera_entity_id()==after.get_main_camera_entity_id(),
            "Realm", "main_camera_entity_id");
        const auto originals=before.get_entities(), reloaded=after.get_entities();
        require_equivalent(originals.size()==reloaded.size(),"Realm","entity count");
        for (size_t i=0;i<originals.size();++i) {
            auto* a=originals[i]; auto* b=reloaded[i];
            require_equivalent(a && b,"Realm","null entity");
            const auto where="Entity "+std::to_string(a->get_id().get_value());
            require_equivalent(a->get_id()==b->get_id() && after.get_entity_by_id(a->get_id())==b,
                where,"identity/order");
            require_equivalent(a->get_name()==b->get_name(),where,"name");
            require_equivalent(a->is_visible()==b->is_visible(),where,"visibility");
            require_equivalent(a->is_purged()==b->is_purged(),where,"purged");
            auto* expected_parent=a->get_parent()
                ? after.get_entity_by_id(a->get_parent()->get_id()) : nullptr;
            require_equivalent(b->get_parent()==expected_parent &&
                (!a->get_parent() || expected_parent),where,"parent");
            const auto& children=a->get_children();
            const auto& actual_children=b->get_children();
            require_equivalent(children.size()==actual_children.size(),where,"child count");
            for (size_t k=0;k<children.size();++k)
                require_equivalent(children[k] && actual_children[k] &&
                    actual_children[k]==after.get_entity_by_id(children[k]->get_id()),
                    where,"child order");

            auto* at=a->get_transform(); auto* bt=b->get_transform();
            require_equivalent(at && bt && bt==b->get_element<Transform>(),
                where,"Transform cache");
            require_equivalent(bt->get_parent()==(expected_parent?expected_parent->get_transform():nullptr),
                where,"Transform parent");
            const auto& transform_children=bt->get_children();
            require_equivalent(transform_children.size()==actual_children.size(),
                where,"Transform child count");
            for (size_t k=0;k<actual_children.size();++k)
                require_equivalent(transform_children[k]==actual_children[k]->get_transform(),
                    where,"Transform child order");

            const auto ae=a->get_all_elements(), be=b->get_all_elements();
            require_equivalent(ae.size()==be.size(),where,"element count");
            for (size_t k=0;k<ae.size();++k) {
                auto* x=ae[k]; auto* y=be[k];
                require_equivalent(x && y,where,"null element");
                const auto element_where=where+".Element "+std::to_string(x->get_id().get_value());
                require_equivalent(x->get_id()==y->get_id() && b->get_element_by_id(x->get_id())==y,
                    element_where,"identity/order");
                require_equivalent(x->get_owner()==a && y->get_owner()==b,element_where,"owner");
                require_equivalent(std::string(x->get_class_name())==y->get_class_name(),element_where,"type");
                require_equivalent(x->get_name()==y->get_name(),element_where,"name");
                require_equivalent(x->is_visible()==y->is_visible(),element_where,"visibility");
                if (auto* transform=dynamic_cast<Transform*>(x)) {
                    auto* other=dynamic_cast<Transform*>(y);
                    require_equivalent(other && transform==at && other==bt,element_where,"Transform type/cache");
                    require_equivalent(transform->get_position()==other->get_position(),element_where,"position");
                    require_equivalent(transform->get_rotation()==other->get_rotation(),element_where,"rotation");
                    require_equivalent(transform->get_scale()==other->get_scale(),element_where,"signed scale");
                    require_equivalent(equivalent_matrix(transform->get_model_matrix(),other->get_model_matrix()),
                        element_where,"world matrix");
                } else if (auto* box=dynamic_cast<BoxCollider*>(x)) {
                    auto* other=dynamic_cast<BoxCollider*>(y);
                    require_equivalent(other && box->get_size()==other->get_size(),element_where,"BoxCollider size");
                } else if (auto* camera=dynamic_cast<Camera*>(x)) {
                    auto* other=dynamic_cast<Camera*>(y);
                    require_equivalent(other,element_where,"Camera type");
                    require_equivalent(camera->get_projection_mode()==other->get_projection_mode() &&
                        camera->get_field_of_view()==other->get_field_of_view() &&
                        camera->get_orthographic_size()==other->get_orthographic_size() &&
                        camera->get_near_clip()==other->get_near_clip() &&
                        camera->get_far_clip()==other->get_far_clip() &&
                        camera->get_is_active()==other->get_is_active(),element_where,"Camera properties");
                } else if (auto* sprite=dynamic_cast<Sprite2D*>(x)) {
                    auto* other=dynamic_cast<Sprite2D*>(y);
                    require_equivalent(other,element_where,"Sprite2D type");
                    require_equivalent(sprite->get_texture_path()==other->get_texture_path(),element_where,"texture path");
                    require_equivalent(other->get_texture()!=nullptr,element_where,"texture load");
                    require_equivalent(sprite->get_texture_width()==other->get_texture_width() &&
                        sprite->get_texture_height()==other->get_texture_height(),element_where,"decoded dimensions");
                    require_equivalent(sprite->get_color()==other->get_color() &&
                        sprite->get_offset()==other->get_offset() &&
                        sprite->get_pivot()==other->get_pivot() &&
                        sprite->get_flip_h()==other->get_flip_h() &&
                        sprite->get_flip_v()==other->get_flip_v() &&
                        sprite->get_use_entity_rotation()==other->get_use_entity_rotation() &&
                        sprite->get_local_rotation()==other->get_local_rotation() &&
                        sprite->get_sorting_layer()==other->get_sorting_layer(),element_where,"Sprite2D properties");
                } else {
                    throw std::runtime_error("runtime reload unsupported element: "+element_where);
                }
            }
        }

        auto* camera=dynamic_cast<Camera*>(before.get_active_camera());
        auto* other=dynamic_cast<Camera*>(after.get_active_camera());
        auto* selected=after.get_entity_by_id(after.get_main_camera_entity_id());
        require_equivalent(camera && other && selected &&
            other==selected->get_element<Camera>() && other->get_is_active(),
            "Realm","active camera");
        const auto a_view=resolve_planar_camera_view(*camera,settings.logical_width,settings.logical_height);
        const auto b_view=resolve_planar_camera_view(*other,settings.logical_width,settings.logical_height);
        require_equivalent(a_view && b_view,"Realm","planar camera view");
        require_equivalent(equivalent_matrix(a_view->world_to_logical_linear,b_view->world_to_logical_linear) &&
            equivalent_point(a_view->logical_offset,b_view->logical_offset) &&
            equivalent_point(a_view->logical_extent,b_view->logical_extent),"Realm","planar camera geometry");
        // Entity and element order plus layer equality preserve stable tie order.
        // Also compare logical quad geometry for every sprite, including hidden.
        for (size_t i=0;i<originals.size();++i) {
            auto* a=originals[i]->get_element<Sprite2D>();
            if (!a) continue;
            auto* b=reloaded[i]->get_element<Sprite2D>();
            const auto where="Entity "+std::to_string(originals[i]->get_id().get_value());
            require_equivalent(b,where,"Sprite2D lookup");
            const auto av=resolve_planar_sprite(*a,*originals[i]->get_transform(),settings.pixels_per_unit);
            const auto bv=resolve_planar_sprite(*b,*reloaded[i]->get_transform(),settings.pixels_per_unit);
            require_equivalent(av && bv,where,"resolved sprite");
            require_equivalent(equivalent_matrix(av->unit_to_world,bv->unit_to_world) &&
                equivalent_point(av->world_center,bv->world_center),where,"world sprite geometry");
            const auto aq=planar_detail::prepare(*av,*a_view), bq=planar_detail::prepare(*bv,*b_view);
            require_equivalent(aq && bq,where,"logical quad");
            require_equivalent(aq->tint==bq->tint && aq->flip_x==bq->flip_x && aq->flip_y==bq->flip_y,
                where,"quad tint/flip");
            for (size_t k=0;k<aq->corners.size();++k)
                require_equivalent(equivalent_point(aq->corners[k],bq->corners[k]),where,"logical corners");
        }
    }

    // Conservative portable filename subset; no ADS, device names, trailing
    // dot/space or special Win32 namespace syntax in the leaf. Extension is
    // deliberately not prescribed (the payload is runtime JSON).
    bool ordinary_output_filename(const std::filesystem::path& filename) {
        const auto name = filename.wstring();
        if (name.empty() || name.back()==L'.' || name.back()==L' ') return false;
        const auto alnum=[](wchar_t ch) {
            return (ch>=L'A' && ch<=L'Z') || (ch>=L'a' && ch<=L'z') ||
                (ch>=L'0' && ch<=L'9');
        };
        if (!alnum(name.front())) return false;
        for (const auto ch:name)
            if (!alnum(ch) && ch!=L'_' && ch!=L'-' && ch!=L'.' && ch!=L' ')
                return false;
        auto stem=name.substr(0,name.find(L'.'));
        while (!stem.empty() && stem.back()==L' ') stem.pop_back();
        for (auto& ch:stem) if (ch>=L'a' && ch<=L'z') ch-=L'a'-L'A';
        if (stem==L"CON" || stem==L"PRN" || stem==L"AUX" || stem==L"NUL")
            return false;
        if (stem.size()==4 && (stem.substr(0,3)==L"COM" || stem.substr(0,3)==L"LPT") &&
            stem[3]>=L'0' && stem[3]<=L'9') return false;
        return true;
    }

    std::filesystem::path checked_publication_destination(
        const std::string& absolute_project_root, const std::string& absolute_destination,
        bool replace_existing=false) {
        namespace fs=std::filesystem;
        const fs::path requested(absolute_destination), requested_root(absolute_project_root);
        if (!requested.is_absolute() || !requested_root.is_absolute())
            throw std::runtime_error("absolute project root and destination required");
        if (!ordinary_output_filename(requested.filename()))
            throw std::runtime_error("invalid runtime artifact filename");
        for (const auto& part:requested.relative_path())
            if (part==L"." || part==L"..")
                throw std::runtime_error("destination dot segments are not supported");
        const auto root=fs::canonical(requested_root);
        const auto parent=fs::canonical(requested.parent_path());
        if (!fs::is_directory(root) || !fs::is_directory(parent))
            throw std::runtime_error("project root and destination parent must be existing directories");
        const auto required=root/"Assets"/"Realms";
        auto actual=parent.begin();
        for (auto expected=required.begin(); expected!=required.end(); ++expected,++actual)
            if (actual==parent.end() || *actual!=*expected)
                throw std::runtime_error("destination must be below project Assets/Realms");
        const auto destination=parent/requested.filename();
        std::error_code ec;
        const auto status=fs::symlink_status(destination,ec);
        // Fail closed on access errors and on any occupied name, including
        // directories and dangling links. The move repeats the no-replace
        // guarantee at commit time; this early check is not the guard.
        if (replace_existing) {
            // Replacing an alias or a hard-linked file could split identity.
            // Reject reparse points, including Windows junction-like aliases.
            const auto attributes=GetFileAttributesW(destination.c_str());
            if (ec || status.type()!=fs::file_type::regular ||
                attributes==INVALID_FILE_ATTRIBUTES ||
                (attributes & (FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_READONLY)) ||
                fs::hard_link_count(destination)!=1)
                throw std::runtime_error("saved source missing, read-only or not an ordinary single-link file");
        } else if ((ec && ec!=std::errc::no_such_file_or_directory) ||
            status.type()!=fs::file_type::not_found)
            throw std::runtime_error("destination already exists or cannot be inspected");
        return destination;
    }

    // No recursive deletion and no reuse of an existing directory. This is
    // ordinary cooperative filesystem staging, not an adversarial sandbox.
    class PrivateRealmStage {
        std::filesystem::path directory;
        std::filesystem::path archive;
        bool owned = false;
    public:
        PrivateRealmStage() = default;
        PrivateRealmStage(const PrivateRealmStage&) = delete;
        PrivateRealmStage& operator=(const PrivateRealmStage&) = delete;
        ~PrivateRealmStage() noexcept {
            try { (void)cleanup(); } catch (...) {}
        }

        void create(const std::filesystem::path& parent,const char* candidate_name="candidate.json") {
            static std::atomic<unsigned long long> serial{0};
            const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
            for (int attempt = 0; attempt < 100; ++attempt) {
                directory = parent / ("salix-realm-stage-" + std::to_string(tick) +
                    "-" + std::to_string(serial.fetch_add(1)));
                archive = directory / candidate_name;
                std::error_code ec;
                if (std::filesystem::create_directory(directory, ec)) {
                    owned = true;
                    return;
                }
                if (ec && ec != std::errc::file_exists)
                    throw std::filesystem::filesystem_error("cannot create staging directory", directory, ec);
            }
            throw std::runtime_error("cannot reserve unique staging directory");
        }

        const std::filesystem::path& file() const { return archive; }

        bool cleanup() {
            if (!owned) return true;
            std::error_code file_error, directory_error;
            std::filesystem::remove(archive, file_error);
            std::filesystem::remove(directory, directory_error);
            if (file_error || directory_error) return false;
            owned = false;
            return true;
        }
    };
    } // namespace

    std::string validate_planar_realm_assets_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer) {
        AssetManager assets;
        auto candidate = build_planar_realm_for_conversion(filepath, absolute_project_root, settings);
        if (!candidate.realm) return candidate.error;
        return verify_candidate_assets(candidate, absolute_project_root, settings, renderer, assets);
    }

    namespace {
    AuthoredRealmPublicationResult run_stage(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer,
        const std::string& absolute_staging_parent, bool verify_reload,
        const std::filesystem::path& destination = {}) {
        PrivateRealmStage stage;
        AuthoredRealmPublicationResult result;
        try {
            const std::filesystem::path requested(absolute_staging_parent);
            if (!requested.is_absolute())
                throw std::runtime_error("absolute staging parent required");
            const auto parent = std::filesystem::canonical(requested);
            if (!std::filesystem::is_directory(parent))
                throw std::runtime_error("staging parent must be an existing directory");

            AssetManager assets;
            auto candidate = build_planar_realm_for_conversion(filepath, absolute_project_root, settings);
            if (!candidate.realm) return {false,0,std::move(candidate.error),{}};
            auto error = verify_candidate_assets(candidate, absolute_project_root, settings, renderer, assets);
            if (!error.empty()) return {false,0,std::move(error),{}};

            // Never pass the authored source, descriptor, or final output to
            // the destructive Realm writer. Only our newly reserved child.
            stage.create(parent);
            if (!candidate.realm->save_to_file(stage.file().string()))
                throw std::runtime_error("runtime Realm serialization failed");
            result.bytes_written = std::filesystem::file_size(stage.file());
            if (result.bytes_written == 0)
                throw std::runtime_error("empty staged runtime Realm");
            if (verify_reload) {
                // Separate ownership and real runtime on_load for the four
                // known built-ins only. The file was generated above, not
                // supplied by a caller. Never activate a project or script.
                AssetManager reload_assets{std::filesystem::path(absolute_project_root)};
                reload_assets.initialize(&renderer);
                InitContext context{};
                context.renderer = &renderer;
                context.asset_manager = &reload_assets;
                auto reloaded=Realm::load_from_file(stage.file().string(),context);
                if (!reloaded) throw std::runtime_error("runtime reload failed");
                verify_reloaded_realm(*candidate.realm,*reloaded,settings);
            }
            if (!destination.empty()) {
                // The archive reader and its isolated cache have finished.
                // Publish exactly those bytes, not a second serialization.
                // Same-parent staging, no MOVEFILE_REPLACE_EXISTING and no
                // MOVEFILE_COPY_ALLOWED: fail rather than overwrite or copy.
                // This is the sole publication/commit point on Windows.
                if (!verify_reload)
                    throw std::logic_error("publication requires semantic reload");
                if (!MoveFileExW(stage.file().c_str(),destination.c_str(),0)) {
                    const auto code=GetLastError();
                    throw std::system_error(static_cast<int>(code),std::system_category(),
                        "runtime artifact publication failed");
                }
                result.published=true;
            }
        } catch (const std::exception& error) {
            result = {false,0,std::string("Realm staging: ") + error.what(),{}};
        }
        if (!stage.cleanup()) {
            const std::string diagnostic="Realm staging: temporary archive cleanup failed";
            if (result.published) {
                result.cleanup_warning=diagnostic;
            } else {
                result.bytes_written=0;
                if (!result.error.empty()) result.error += "; ";
                result.error += diagnostic;
            }
        }
        return result;
    }

    AuthoredRealmStageResult validation_result(AuthoredRealmPublicationResult result) {
        return {result.bytes_written,std::move(result.error)};
    }
    } // namespace

    AuthoredRealmStageResult validate_planar_realm_staging_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer,
        const std::string& absolute_staging_parent) {
        return validation_result(run_stage(filepath,absolute_project_root,settings,renderer,absolute_staging_parent,false));
    }

    AuthoredRealmStageResult validate_planar_realm_roundtrip_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer,
        const std::string& absolute_staging_parent) {
        return validation_result(run_stage(filepath,absolute_project_root,settings,renderer,absolute_staging_parent,true));
    }

    namespace {
        // Bound traversal before cloning/emitting raw property nodes, including
        // recursive aliases. Require unambiguous scalar mapping keys.
        void validate_draft_data(const YAML::Node& node,unsigned depth,std::size_t& budget) {
            if (depth>64 || budget==0)
                throw std::runtime_error("draft property tree too deep or large");
            --budget;
            if (node.IsMap()) {
                std::unordered_set<std::string> keys;
                for (const auto& entry:node) {
                    if(!entry.first.IsScalar() || entry.first.Scalar().empty() ||
                        !keys.insert(entry.first.Scalar()).second)
                        throw std::runtime_error("ambiguous draft property key");
                    validate_draft_data(entry.second,depth+1,budget);
                }
            } else if(node.IsSequence()) {
                for(const auto& item:node) validate_draft_data(item,depth+1,budget);
            } else if(!node.IsScalar() && !node.IsNull()) {
                throw std::runtime_error("undefined draft property");
            }
        }

        YAML::Node draft_element_data(const ElementArchetype& element) {
            YAML::Node data(YAML::NodeType::Map);
            if(element.data.IsMap()) data=YAML::Clone(element.data);
            else if(element.data.IsDefined() && !element.data.IsNull())
                throw std::runtime_error("draft component properties must be a mapping");
            // Typed authoring metadata is authoritative; raw data can hold
            // historical copies. Never mutate the source YAML node.
            data.remove("id");
            data.remove("allows_duplication");
            data.remove("display_order");
            data["name"]=element.name;
            data["visible"]=element.is_visible;
            return data;
        }

        YAML::Node make_draft(const std::vector<EntityArchetype>& entities,const std::string& name,
                              bool allow_empty_name=false) {
            if(name.empty() && !allow_empty_name) throw std::runtime_error("draft Realm name is empty");
            YAML::Node root(YAML::NodeType::Map);
            root["RealmFileVersion"]=1.0;
            root["Settings"]["name"]=name;
            YAML::Node records(YAML::NodeType::Sequence);
            std::size_t budget=1000000;
            for(const auto& entity:entities) {
                YAML::Node record(YAML::NodeType::Map);
                record["id"]=entity.id.get_value();
                record["name"]=entity.name;
                if(entity.parent_id.is_valid()) record["parent"]=entity.parent_id.get_value();
                record["visible"]=entity.is_visible;
                record["display_order"]=entity.display_order;
                YAML::Node components(YAML::NodeType::Map);
                std::unordered_set<std::string> types;
                for(const auto& element:entity.elements) {
                    if(element.owner_id!=entity.id)
                        throw std::runtime_error("draft component owner mismatch");
                    if(element.type_name.empty() || !types.insert(element.type_name).second)
                        throw std::runtime_error("draft v1 cannot represent duplicate or empty component types");
                    if(element.data.IsDefined() && !element.data.IsNull())
                        validate_draft_data(element.data,0,budget);
                    auto data=draft_element_data(element);
                    data["id"]=element.id.get_value();
                    data["allows_duplication"]=element.allows_duplication;
                    data["display_order"]=element.display_order;
                    components[element.type_name]=data;
                }
                record["elements"]=components;
                records.push_back(record);
            }
            root["Entities"]=records;
            return root;
        }

        std::string explicit_yaml_tag(const YAML::Node& node) {
            const auto tag=node.Tag();
            return tag=="?" || tag=="!" ? std::string{} : tag;
        }

        bool verify_explicit_tags(const YAML::Node& a,const YAML::Node& b) {
            if (explicit_yaml_tag(a)!=explicit_yaml_tag(b)) return false;
            if (a.IsSequence()) {
                for (std::size_t i=0;i<a.size();++i)
                    if (!verify_explicit_tags(a[i],b[i])) return false;
            } else if (a.IsMap()) {
                for (const auto& entry:a) {
                    bool found=false;
                    for (const auto& actual:b) {
                        if (entry.first.Scalar()!=actual.first.Scalar()) continue;
                        if (!verify_explicit_tags(entry.first,actual.first) ||
                            !verify_explicit_tags(entry.second,actual.second)) return false;
                        found=true;
                        break;
                    }
                    if (!found) return false;
                }
            }
            return true;
        }

        void verify_draft(const std::vector<EntityArchetype>& expected,const std::string& name,
                          const AuthoredRealmDocument& actual,bool preserve_explicit_tags=false) {
            const auto require=[](bool ok,const char* message) {
                if(!ok) throw std::runtime_error(message);
            };
            require(actual.file_version && *actual.file_version==1.0 &&
                actual.name==name && actual.entities.size()==expected.size(),"draft document mismatch");
            for(std::size_t i=0;i<expected.size();++i) {
                const auto& a=expected[i];const auto& b=actual.entities[i];
                require(a.id==b.id && a.name==b.name && a.parent_id==b.parent_id &&
                    a.is_visible==b.is_visible && a.display_order==b.display_order &&
                    a.elements.size()==b.elements.size(),"draft entity metadata mismatch");
                // Inverse children are derived by the reader from parent
                // links and entity traversal. Require identical membership;
                // v1 uses traversal order, not the live inverse cache order.
                std::unordered_set<SimpleGuid> children(a.child_ids.begin(),a.child_ids.end());
                require(children.size()==a.child_ids.size() &&
                    children.size()==b.child_ids.size(),"draft inverse hierarchy mismatch");
                for(const auto& child:b.child_ids)
                    require(children.count(child)!=0,"draft inverse hierarchy mismatch");
                for(std::size_t j=0;j<a.elements.size();++j) {
                    const auto& x=a.elements[j];const auto& y=b.elements[j];
                    require(!x.base_properties_are_different(y),"draft component metadata mismatch");
                    const auto expected_data=draft_element_data(x);
                    require(YAML::deep_compare_yaml(expected_data,y.data),"draft property mismatch");
                    if (preserve_explicit_tags)
                        require(verify_explicit_tags(expected_data,y.data),"save explicit property tag mismatch");
                }
            }
        }
    }

    AuthoredRealmPublicationResult publish_authored_realm_draft(
        const std::vector<EntityArchetype>& entities,const std::string& realm_name,
        const std::string& absolute_project_root,const std::string& absolute_destination) {
        PrivateRealmStage stage;
        AuthoredRealmPublicationResult result;
        try {
            const auto destination=checked_publication_destination(absolute_project_root,absolute_destination);
            if (is_native_realm_suffix(destination)) {
                if (realm_name.empty()) throw std::runtime_error("draft Realm name is empty");
                std::string bytes;
                return publish_workspace_realm_save(entities,realm_name,absolute_project_root,
                    absolute_destination,std::nullopt,bytes);
            }
            if (realm_file_kind(destination)!=RealmFileKind::InterchangeYaml)
                throw std::runtime_error("draft filename must end in .yaml/.yml or native .realmy/.rlmy/.realm/.rlm");
            const auto root=make_draft(entities,realm_name);
            YAML::Emitter emitter;
            emitter<<root;
            if(!emitter.good()) throw std::runtime_error("draft YAML emission failed");
            stage.create(destination.parent_path(),"candidate.yaml");
            std::ofstream out(stage.file(),std::ios::binary);
            out<<emitter.c_str()<<'\n';
            out.close();
            if(!out.good()) throw std::runtime_error("draft write failed");
            auto checked=read_authored_realm_for_conversion(stage.file().string());
            if(!checked.document) throw std::runtime_error(checked.error);
            verify_draft(entities,realm_name,*checked.document);
            result.bytes_written=std::filesystem::file_size(stage.file());
            if(result.bytes_written==0) throw std::runtime_error("empty staged draft");
            if(!MoveFileExW(stage.file().c_str(),destination.c_str(),0))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),
                    "draft publication failed");
            result.published=true;
        } catch(const std::exception& e) {
            result={false,0,std::string("Authored draft: ")+e.what(),{}};
        }
        if(!stage.cleanup()) {
            const std::string message="Authored draft staging cleanup failed";
            if(result.published) result.cleanup_warning=message;
            else result.error+="; "+message;
        }
        return result;
    }

    namespace {
        std::string read_save_bytes(const std::filesystem::path& path) {
            if (is_native_realm_file(path)) {
                std::string error;
                auto bytes=read_native_realm_bytes(path,error);
                if (!bytes) throw std::runtime_error(error);
                return std::move(*bytes);
            }
            std::ifstream in(path,std::ios::binary);
            if (!in) throw std::runtime_error("cannot read saved Realm bytes");
            std::string bytes;
            char chunk[8192];
            while (in.read(chunk,sizeof chunk)) bytes.append(chunk,sizeof chunk);
            bytes.append(chunk,static_cast<std::size_t>(in.gcount()));
            if (in.bad() || !in.eof()) throw std::runtime_error("saved Realm read failed");
            return bytes;
        }
    }

    AuthoredRealmPublicationResult publish_workspace_realm_save(
        const std::vector<EntityArchetype>& entities,const std::string& realm_name,
        const std::string& absolute_project_root,const std::string& absolute_destination,
        const std::optional<std::string>& expected_source,std::string& verified_bytes) {
        return publish_workspace_realm_save(entities,realm_name,absolute_project_root,
            absolute_destination,expected_source,verified_bytes,{});
    }

    AuthoredRealmPublicationResult publish_workspace_realm_save(
        const std::vector<EntityArchetype>& entities,const std::string& realm_name,
        const std::string& absolute_project_root,const std::string& absolute_destination,
        const std::optional<std::string>& expected_source,std::string& verified_bytes,
        const std::string& document_guid) {
        PrivateRealmStage stage;
        AuthoredRealmPublicationResult result;
        verified_bytes.clear();
        try {
            const auto destination=checked_publication_destination(
                absolute_project_root,absolute_destination,expected_source.has_value());
            const auto kind=realm_file_kind(destination);
            const bool binary=kind==RealmFileKind::NativeBinary &&
                (!expected_source || has_native_realm_binary_magic(*expected_source));
            const bool native=kind==RealmFileKind::NativeYaml || binary;
            if (!native && kind!=RealmFileKind::InterchangeYaml &&
                !(expected_source && destination.extension()==".realm"))
                throw std::runtime_error("save requires .yaml/.yml or native .realmy/.rlmy/.realm/.rlm (existing authored .realm also supported)");
            if (expected_source && read_save_bytes(destination)!=*expected_source)
                throw std::runtime_error("saved source changed outside the document");
            std::string candidate;
            auto guid=document_guid;
            const auto payload=make_draft(entities,realm_name,true);
            if (native) {
                std::string diagnostic;
                if (expected_source) {
                    const auto original=binary?decode_native_realm_binary(*expected_source,diagnostic):
                        decode_native_realm_yaml(*expected_source,diagnostic);
                    if (!original) throw std::runtime_error(diagnostic);
                    if (!guid.empty() && guid!=original->document_guid)
                        throw std::runtime_error("native Realm document identity changed");
                    guid=original->document_guid;
                } else if (guid.empty()) {
                    auto generated=create_realm_document_guid(diagnostic);
                    if (!generated) throw std::runtime_error(diagnostic);
                    guid=std::move(*generated);
                }
                auto encoded=binary?encode_native_realm_binary(payload,guid,diagnostic):
                    encode_native_realm_yaml(payload,guid,diagnostic);
                if (!encoded) throw std::runtime_error(diagnostic);
                candidate=std::move(*encoded);
            } else {
                if (!guid.empty()) throw std::runtime_error("plain YAML cannot carry a native document GUID");
                YAML::Emitter emitter;
                emitter<<payload;
                if (!emitter.good()) throw std::runtime_error("save YAML emission failed");
                candidate=std::string(emitter.c_str())+'\n';
            }
            stage.create(destination.parent_path(),binary?"candidate.realm":native?"candidate.realmy":"candidate.yaml");
            std::ofstream out(stage.file(),std::ios::binary);
            out.write(candidate.data(),static_cast<std::streamsize>(candidate.size()));
            out.close();
            if (!out.good()) throw std::runtime_error("save stage write failed");
            if (read_save_bytes(stage.file())!=candidate)
                throw std::runtime_error("save stage byte mismatch");
            std::string checked_guid;
            auto checked=read_authored_realm_source(candidate,destination,&checked_guid);
            if (!checked.document) throw std::runtime_error(checked.error);
            if (checked_guid!=guid) throw std::runtime_error("saved Realm identity verification failed");
            verify_draft(entities,realm_name,*checked.document,true);
            // All output allocations precede the move. Recheck immediately
            // before it, not just when the document was opened.
            result.bytes_written=candidate.size();
            verified_bytes.swap(candidate);
            if (checked_publication_destination(absolute_project_root,absolute_destination,
                expected_source.has_value())!=destination)
                throw std::runtime_error("save destination changed");
            if (expected_source && read_save_bytes(destination)!=*expected_source)
                throw std::runtime_error("saved source changed outside the document");
            const DWORD flags=expected_source ? MOVEFILE_REPLACE_EXISTING : 0;
            if (!MoveFileExW(stage.file().c_str(),destination.c_str(),flags))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),
                    "authored save publication failed");
            result.published=true;
        } catch(const std::exception& e) {
            verified_bytes.clear();
            result={false,0,std::string("Authored save: ")+e.what(),{}};
        }
        if (!stage.cleanup()) {
            if (result.published) result.cleanup_warning="Authored save staging cleanup failed";
            else result.error+="; authored save staging cleanup failed";
        }
        return result;
    }

    AuthoredRealmPublicationResult publish_planar_realm_for_conversion(
        const std::string& filepath, const std::string& absolute_project_root,
        const ProjectRenderingSettings& settings, IRenderer& renderer,
        const std::string& absolute_destination) {
        try {
            const auto destination=checked_publication_destination(absolute_project_root,absolute_destination);
            if (is_native_realm_suffix(destination))
                throw std::runtime_error("native authored Realm suffix is reserved; choose a runtime JSON filename");
            return run_stage(filepath,absolute_project_root,settings,renderer,
                destination.parent_path().string(),true,destination);
        } catch (const std::exception& error) {
            return {false,0,std::string("Realm publication: ")+error.what(),{}};
        }
    }
}
