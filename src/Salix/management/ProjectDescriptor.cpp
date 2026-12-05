#include <Salix/management/ProjectDescriptor.h>
#include <yaml-cpp/yaml.h>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace Salix {
    namespace {
        namespace fs=std::filesystem;
        namespace rj=CEREAL_RAPIDJSON_NAMESPACE;

        void require(bool condition,const char* message) {
            if (!condition) throw std::runtime_error(message);
        }

        void check_map(const YAML::Node& node) {
            require(node.IsMap(),"Expected a YAML mapping");
            std::unordered_set<std::string> names;
            for (const auto& entry:node) {
                require(entry.first.IsScalar(),"Expected scalar YAML key");
                require(names.insert(entry.first.Scalar()).second,"Duplicate YAML key");
            }
        }

        YAML::Node aliased(const YAML::Node& node,const char* current,const char* legacy) {
            const auto a=node[current], b=node[legacy];
            require(!(a.IsDefined() && b.IsDefined()),"Conflicting realm/scene keys");
            return a.IsDefined()?a:b;
        }

        template<class T>
        T scalar(const YAML::Node& node) {
            require(node.IsScalar(),"Expected scalar YAML field");
            return node.as<T>();
        }

        ProjectConfig read_yaml(const std::string& content) {
            const auto documents=YAML::LoadAll(content);
            require(documents.size()==1,"Expected one YAML document");
            const auto& root=documents.front();
            check_map(root);
            if (root["format_version"].IsDefined())
                require(scalar<int>(root["format_version"])==1,"Unsupported descriptor version");
            const auto data=root["project_data"], build=root["build_settings"];
            check_map(data);
            check_map(build);
            ProjectConfig result;
            result.project_data.project_name=scalar<std::string>(data["project_name"]);
            // Old saved location is deliberately ignored.
            const auto realms=aliased(data,"realms","scenes");
            require(realms.IsSequence(),"Expected realm sequence");
            for (const auto& realm:realms) {
                check_map(realm);
                result.project_data.realms.emplace_back(scalar<std::string>(realm["name"]),
                                                        scalar<std::string>(realm["path"]));
            }
            result.project_data.starting_realm=scalar<std::string>(aliased(data,"starting_realm","starting_scene"));
            result.build_settings.engine_version=scalar<std::string>(build["engine_version"]);
            result.build_settings.game_dll_name=scalar<std::string>(build["game_dll_name"]);
            const auto render=root["rendering_settings"];
            if (render.IsDefined()) {
                check_map(render);
                auto& s=result.rendering_settings;
                s.version=scalar<int>(render["version"]);
                const auto mode=scalar<std::string>(render["intent"]);
                if (mode=="Legacy") s.intent=ProjectRenderingIntent::Legacy;
                else if (mode=="Planar2D") s.intent=ProjectRenderingIntent::Planar2D;
                else if (mode=="Spatial") s.intent=ProjectRenderingIntent::Spatial;
                else throw std::runtime_error("Unknown project rendering intent");
                s.logical_width=scalar<int>(render["logical_width"]);
                s.logical_height=scalar<int>(render["logical_height"]);
                s.pixels_per_unit=scalar<float>(render["pixels_per_unit"]);
                s.presentation=scalar<std::string>(render["presentation"]);
            }
            return result;
        }

        void check_map(const rj::Value& node) {
            require(node.IsObject(),"Expected a JSON object");
            std::unordered_set<std::string> names;
            for (auto it=node.MemberBegin();it!=node.MemberEnd();++it)
                require(names.emplace(it->name.GetString(),it->name.GetStringLength()).second,
                        "Duplicate JSON key");
        }

        void normalize_alias(rj::Value& node,const char* current,const char* legacy,
                             rj::Document::AllocatorType& allocator) {
            require(!(node.HasMember(current) && node.HasMember(legacy)),"Conflicting realm/scene keys");
            const auto it=node.FindMember(legacy);
            if (it!=node.MemberEnd()) it->name.SetString(current,allocator);
        }

        ProjectConfig read_json(const std::string& content) {
            // Use strict JSON syntax, no fallback to YAML on malformed JSON.
            rj::Document doc;
            doc.Parse<rj::kParseFullPrecisionFlag|rj::kParseValidateEncodingFlag>(content.c_str());
            require(!doc.HasParseError(),"Malformed JSON project descriptor");
            check_map(doc);
            const bool wrapped=doc.HasMember("value0");
            if (wrapped) require(doc.MemberCount()==1,"Ambiguous JSON descriptor wrapper");
            auto& root=wrapped?doc["value0"]:static_cast<rj::Value&>(doc);
            check_map(root);
            if (root.HasMember("format_version")) {
                const auto& version=root["format_version"];
                require(version.IsInt() && version.GetInt()==1,"Unsupported descriptor version");
            }
            require(root.HasMember("project_data") && root.HasMember("build_settings"),
                    "Missing project_data or build_settings");
            auto& data=root["project_data"];
            check_map(data);
            check_map(root["build_settings"]);
            auto& alloc=doc.GetAllocator();
            normalize_alias(data,"realms","scenes",alloc);
            normalize_alias(data,"starting_realm","starting_scene",alloc);
            // Cereal requires both historical location keys. Substitute
            // placeholders; read_project_descriptor sets authoritative paths.
            if (data.HasMember("project_path")) data["project_path"].SetString("");
            else data.AddMember("project_path",rj::Value("").Move(),alloc);
            if (data.HasMember("project_file")) data["project_file"].SetString("");
            else data.AddMember("project_file",rj::Value("").Move(),alloc);
            require(data.HasMember("realms") && data["realms"].IsArray(),"Expected realm array");
            for (const auto& realm:data["realms"].GetArray()) check_map(realm);
            if (root.HasMember("rendering_settings")) check_map(root["rendering_settings"]);
            // Retain the existing Cereal typed JSON contract after
            // normalizing the explicitly supported historical aliases.
            std::ostringstream normalized;
            rj::OStreamWrapper stream(normalized);
            rj::PrettyWriter<rj::OStreamWrapper> writer(stream);
            require(doc.Accept(writer),"Could not normalize JSON project descriptor");
            std::istringstream in(normalized.str());
            cereal::JSONInputArchive archive(in);
            ProjectConfig result;
            if (wrapped) archive(result);
            else {
                archive(cereal::make_nvp("project_data",result.project_data),
                        cereal::make_nvp("build_settings",result.build_settings));
                read_optional_project_rendering_settings(archive,result.rendering_settings);
            }
            return result;
        }

        void validate(const ProjectConfig& config) {
            const auto& data=config.project_data;
            require(!data.project_name.empty(),"Empty project name");
            require(!config.build_settings.engine_version.empty(),"Empty engine version");
            require(config.rendering_settings.is_valid(),"Invalid rendering settings");
            std::unordered_set<std::string> names;
            for (const auto& realm:data.realms) {
                require(!realm.name.empty() && !realm.path.empty(),"Empty realm name or path");
                require(names.insert(realm.name).second,"Duplicate realm name");
                // Lexical validation only, not a symlink/junction trust gate.
                const fs::path path(realm.path);
                require(!path.has_root_path(),"Realm path must be project-relative");
                for (const auto& part:path)
                    require(part!="..","Realm path may not traverse above project");
            }
            if (!data.starting_realm.empty())
                require(names.count(data.starting_realm)!=0,"Unknown starting realm");
            else require(data.realms.empty(),"Missing starting realm");
        }
    }

    bool read_project_descriptor(const fs::path& file,ProjectConfig& output,std::string& error) {
        try {
            require(!file.empty(),"Empty project descriptor path");
            const auto selected=fs::absolute(file).lexically_normal();
            require(fs::is_regular_file(selected),"Project descriptor is not a regular file");
            constexpr std::size_t max_bytes=1024*1024;
            std::ifstream in(selected,std::ios::binary);
            require(in.is_open(),"Could not open project descriptor");
            std::string content(max_bytes+1,'\0');
            in.read(content.data(),static_cast<std::streamsize>(content.size()));
            require(!in.bad(),"Could not read project descriptor");
            content.resize(static_cast<std::size_t>(in.gcount()));
            require(content.size()<=max_bytes,"Project descriptor exceeds 1 MiB");
            require(content.find('\0')==std::string::npos,"Unsupported binary project descriptor");
            if (content.compare(0,3,"\xef\xbb\xbf")==0) content.erase(0,3);
            const auto first=content.find_first_not_of(" \t\r\n");
            require(first!=std::string::npos,"Empty project descriptor");
            // Block-style YAML is the canonical editable format. A
            // leading JSON object selects strict JSON; no format guessing
            // after a parse failure. Binary deployment is not implemented.
            auto next=content[first]=='{'?read_json(content):read_yaml(content);
            validate(next);
            next.project_data.project_path=selected.parent_path().string();
            next.project_data.project_file_name=selected.filename().string();
            output=std::move(next);
            error.clear();
            return true;
        } catch (const std::exception& e) {
            error=e.what();
            return false;
        }
    }

    bool read_editor_project_selection(const fs::path& file,ProjectConfig& output,
                                       fs::path& realm_file,std::string& error) {
        ProjectConfig next;
        if (!read_project_descriptor(file,next,error)) return false;
        try {
            const auto& data=next.project_data;
            require(!data.starting_realm.empty(),"Editor requires a declared starting Realm");
            fs::path candidate;
            for (const auto& realm:data.realms) {
                if (realm.name==data.starting_realm) {
                    candidate=(fs::path(data.project_path)/realm.path).lexically_normal();
                    break;
                }
            }
            require(!candidate.empty() && fs::is_regular_file(candidate),
                    "Declared starting Realm is missing or is not a regular file");
            const auto authored=YAML::LoadFile(candidate.string());
            check_map(authored);
            const auto entities=authored["Entities"];
            require(entities.IsDefined() && entities.IsSequence(),
                    "Editor requires an authored Realm with an Entities sequence; runtime Realm conversion is not supported");
            output=std::move(next);
            realm_file=std::move(candidate);
            error.clear();
            return true;
        } catch (const std::exception& e) {
            error=e.what();
            return false;
        }
    }
}
