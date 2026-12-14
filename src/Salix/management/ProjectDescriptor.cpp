#include <Salix/management/ProjectDescriptor.h>
#include <Salix/management/RealmFormat.h>
#include <yaml-cpp/yaml.h>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <array>
#include <initializer_list>
#include <atomic>
#include <chrono>
#include <iostream>
#include <system_error>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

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

    namespace {
        constexpr std::size_t descriptor_max_bytes=1024*1024;
        std::string read_descriptor_bytes(const fs::path& file) {
            require(fs::is_regular_file(file),"Project descriptor is not a regular file");
            std::ifstream in(file,std::ios::binary);
            require(in.is_open(),"Could not open project descriptor");
            std::string bytes(descriptor_max_bytes+1,'\0');
            in.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
            require(!in.bad(),"Could not read project descriptor");
            bytes.resize(static_cast<std::size_t>(in.gcount()));
            require(bytes.size()<=descriptor_max_bytes,"Project descriptor exceeds 1 MiB");
            return bytes;
        }
        std::string descriptor_text(std::string bytes) {
            require(bytes.find('\0')==std::string::npos,"Unsupported binary project descriptor");
            if (bytes.compare(0,3,"\xef\xbb\xbf")==0) bytes.erase(0,3);
            require(bytes.find_first_not_of(" \t\r\n")!=std::string::npos,"Empty project descriptor");
            return bytes;
        }
        ProjectConfig parse_descriptor(const std::string& bytes) {
            const auto content=descriptor_text(bytes);
            const auto first=content.find_first_not_of(" \t\r\n");
            auto next=content[first]=='{'?read_json(content):read_yaml(content);
            validate(next);
            return next;
        }
        bool same_config(const ProjectConfig& a,const ProjectConfig& b) {
            const auto& x=a.project_data;const auto& y=b.project_data;
            if(x.project_name!=y.project_name || x.starting_realm!=y.starting_realm ||
                x.realms.size()!=y.realms.size()) return false;
            for(std::size_t i=0;i<x.realms.size();++i)
                if(x.realms[i].name!=y.realms[i].name || x.realms[i].path!=y.realms[i].path) return false;
            const auto& r=a.rendering_settings;const auto& s=b.rendering_settings;
            return a.build_settings.engine_version==b.build_settings.engine_version &&
                a.build_settings.game_dll_name==b.build_settings.game_dll_name &&
                r.version==s.version && r.intent==s.intent && r.logical_width==s.logical_width &&
                r.logical_height==s.logical_height && r.pixels_per_unit==s.pixels_per_unit &&
                r.presentation==s.presentation;
        }
        void known_fields(const YAML::Node& node,std::initializer_list<const char*> allowed) {
            check_map(node);
            for(const auto& field:node) {
                bool known=false;
                for(const auto* key:allowed) if(field.first.Scalar()==key) {known=true;break;}
                require(known,"Descriptor contains unmodeled fields; explicit migration required");
                require(field.first.Tag()=="?" || field.first.Tag()=="!" || field.first.Tag().empty(),
                        "Explicit descriptor YAML tags require migration");
            }
        }
        // Only ordinary V1 YAML is writable at this gate. In particular do
        // not silently strip extension fields, legacy aliases or explicit tags.
        void require_writable_yaml(const std::string& bytes) {
            const auto content=descriptor_text(bytes);
            require(content[content.find_first_not_of(" \t\r\n")]!='{',
                    "Modified JSON descriptor requires explicit migration to editable YAML");
            const auto root=YAML::Load(content);
            known_fields(root,{"format_version","project_data","build_settings","rendering_settings"});
            const auto data=root["project_data"];
            known_fields(data,{"project_name","realms","starting_realm","project_path","project_file"});
            for(const auto& realm:data["realms"]) known_fields(realm,{"name","path"});
            known_fields(root["build_settings"],{"engine_version","game_dll_name"});
            if(root["rendering_settings"].IsDefined())
                known_fields(root["rendering_settings"],{"version","intent","logical_width",
                    "logical_height","pixels_per_unit","presentation"});
            // A bounded tree walk refuses explicit tags anywhere, including
            // scalar values. No recursive alias graph traversal without a cap.
            std::size_t budget=100000;
            const auto inspect=[&](const auto& self,const YAML::Node& node,unsigned depth)->void {
                require(depth<=32 && budget>0,"Descriptor property tree too complex");
                --budget;
                const auto tag=node.Tag();
                require(tag=="?" || tag=="!" || tag.empty(),"Explicit descriptor YAML tags require migration");
                if(node.IsMap()) for(const auto& entry:node) {self(self,entry.first,depth+1);self(self,entry.second,depth+1);}
                else if(node.IsSequence()) for(const auto& item:node) self(self,item,depth+1);
            };
            inspect(inspect,root,0);
        }
        std::string emit_descriptor(const ProjectConfig& config) {
            YAML::Node root(YAML::NodeType::Map);
            root["format_version"]=1;
            auto data=root["project_data"];
            data["project_name"]=config.project_data.project_name;
            YAML::Node realms(YAML::NodeType::Sequence);
            for(const auto& realm:config.project_data.realms) {
                YAML::Node item(YAML::NodeType::Map);
                item["name"]=realm.name;item["path"]=realm.path;realms.push_back(item);
            }
            data["realms"]=realms;data["starting_realm"]=config.project_data.starting_realm;
            auto build=root["build_settings"];
            build["engine_version"]=config.build_settings.engine_version;
            build["game_dll_name"]=config.build_settings.game_dll_name;
            auto render=root["rendering_settings"];
            const auto& r=config.rendering_settings;
            render["version"]=r.version;
            render["intent"]=r.intent==ProjectRenderingIntent::Planar2D?"Planar2D":
                r.intent==ProjectRenderingIntent::Spatial?"Spatial":"Legacy";
            render["logical_width"]=r.logical_width;render["logical_height"]=r.logical_height;
            render["pixels_per_unit"]=r.pixels_per_unit;render["presentation"]=r.presentation;
            YAML::Emitter emitter;
            emitter<<root;
            require(emitter.good(),"Project descriptor emission failed");
            return std::string(emitter.c_str())+'\n';
        }
        void check_descriptor_destination(const fs::path& file) {
            require(file.is_absolute() && fs::is_directory(file.parent_path()),"Absolute descriptor path required");
            auto extension=file.extension().string();
            for(auto& ch:extension) if(ch>='A'&&ch<='Z') ch=static_cast<char>(ch-'A'+'a');
            require(extension==".salixproj","Expected .salixproj destination");
            const auto attributes=GetFileAttributesW(file.c_str());
            require(fs::symlink_status(file).type()==fs::file_type::regular &&
                attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_REPARSE_POINT) &&
                fs::hard_link_count(file)==1,"Descriptor must be an ordinary single-link file");
        }
    }

    bool read_project_descriptor_snapshot(const fs::path& file,ProjectConfig& output,
                                          std::string& saved_bytes,std::string& error) {
        try {
            require(!file.empty(),"Empty project descriptor path");
            const auto selected=fs::absolute(file).lexically_normal();
            auto bytes=read_descriptor_bytes(selected);
            auto next=parse_descriptor(bytes);
            next.project_data.project_path=selected.parent_path().string();
            next.project_data.project_file_name=selected.filename().string();
            output=std::move(next);
            saved_bytes.swap(bytes);
            error.clear();
            return true;
        } catch(const std::exception& e) {error=e.what();return false;}
    }

    bool read_project_descriptor(const fs::path& file,ProjectConfig& output,std::string& error) {
        std::string bytes;
        return read_project_descriptor_snapshot(file,output,bytes,error);
    }

    bool project_configuration_matches_snapshot(const ProjectConfig& config,
        const std::string& saved_bytes) {
        try { return same_config(parse_descriptor(saved_bytes),config); }
        catch (const std::exception&) { return false; }
    }

    bool save_project_descriptor(const fs::path& file,const ProjectConfig& config,
                                 std::string& saved_bytes,std::string& error,std::string& warning) {
        fs::path stage;
        bool published=false;
        error.clear();warning.clear();
        try {
            check_descriptor_destination(file);
            const auto selected=fs::absolute(file).lexically_normal();
            require(fs::path(config.project_data.project_path).is_absolute() &&
                fs::equivalent(fs::path(config.project_data.project_path),selected.parent_path()) &&
                fs::path(config.project_data.project_file_name)==selected.filename(),
                "Project configuration identity does not match descriptor");
            require(read_descriptor_bytes(selected)==saved_bytes,
                    "Project descriptor changed outside the Editor");
            const auto baseline=parse_descriptor(saved_bytes);
            validate(config);
            if(same_config(baseline,config)) return true;
            require_writable_yaml(saved_bytes);
            const auto attributes=GetFileAttributesW(selected.c_str());
            require(attributes!=INVALID_FILE_ATTRIBUTES && !(attributes&FILE_ATTRIBUTE_READONLY),
                    "Project descriptor is read-only");
            auto candidate=emit_descriptor(config);
            require(candidate.size()<=descriptor_max_bytes,"Project descriptor exceeds 1 MiB");
            require(same_config(parse_descriptor(candidate),config),"Descriptor roundtrip mismatch");
            static std::atomic<unsigned long long> serial{0};
            for(int i=0;i<32;++i) {
                auto path=selected.parent_path()/("salix-project-save-stage-"+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if(fs::create_directory(path)) {stage=std::move(path);break;}
            }
            require(!stage.empty(),"Could not reserve descriptor stage");
            const auto staged=stage/"descriptor";
            std::ofstream out(staged,std::ios::binary);
            out.write(candidate.data(),static_cast<std::streamsize>(candidate.size()));
            out.close();require(out.good(),"Could not write descriptor stage");
            require(read_descriptor_bytes(staged)==candidate,"Descriptor stage readback mismatch");
            check_descriptor_destination(selected);
            require(read_descriptor_bytes(selected)==saved_bytes,
                    "Project descriptor changed outside the Editor");
            if(!MoveFileExW(staged.c_str(),selected.c_str(),MOVEFILE_REPLACE_EXISTING))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),
                    "Project descriptor publication failed");
            saved_bytes.swap(candidate);
            published=true;
        } catch(const std::exception& e) {error=e.what();}
        if(!stage.empty()) {
            std::error_code ec,dir_ec;
            fs::remove(stage/"descriptor",ec);fs::remove(stage,dir_ec);
            if(ec||dir_ec) warning="Project descriptor stage cleanup failed";
        }
        return published;
    }

    bool create_authored_project(const fs::path& file,std::string& error) {
        fs::path root,stage,descriptor;
        bool assets_published=false,published=false;
        constexpr std::array<const char*,5> asset_dirs{"Realms","Images","Audio","Models","Scripts"};
        const auto move_without_replacement=[](const fs::path& from,const fs::path& to) {
            if (!MoveFileExW(from.c_str(),to.c_str(),0))
                throw std::system_error(static_cast<int>(GetLastError()),std::system_category(),
                    "Could not publish new project file or directory");
        };
        try {
            require(file.is_absolute() && file.has_filename(),"Choose an absolute new .salixproj path");
            auto extension=file.extension().string();
            for(auto& ch:extension) if(ch>='A' && ch<='Z') ch=static_cast<char>(ch-'A'+'a');
            require(extension==".salixproj","New project filename must end in .salixproj");
            const auto name=file.stem().string();
            const auto alnum=[](unsigned char ch) {
                return (ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9');
            };
            require(!name.empty() && name.size()<=120 && alnum(name.front()) &&
                name.back()!=' ',"Invalid project name");
            for(unsigned char ch:name)
                require(alnum(ch)||ch==' '||ch=='_'||ch=='-',"Invalid project name");
            auto upper=name;
            for(auto& ch:upper) if(ch>='a'&&ch<='z') ch=static_cast<char>(ch-'a'+'A');
            require(upper!="CON" && upper!="PRN" && upper!="AUX" && upper!="NUL" &&
                !(upper.size()==4 && (upper.substr(0,3)=="COM"||upper.substr(0,3)=="LPT") &&
                  upper[3]>='0'&&upper[3]<='9'),"Reserved project name");
            root=fs::canonical(file.parent_path());
            require(fs::is_directory(root),"Choose an existing project directory");
            // A project owns its Assets tree. Never mix a starter with
            // another project's data, even when the chosen name is unused.
            require(fs::is_empty(root),"Choose an empty project directory; existing projects are never overwritten");
            descriptor=root/file.filename();
            static std::atomic<unsigned long long> serial{0};
            for(int attempt=0;attempt<32;++attempt) {
                const auto next=root/("salix-new-project-stage-"+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if(fs::create_directory(next)) {stage=next;break;}
            }
            require(!stage.empty(),"Could not reserve project staging directory");
            require(fs::create_directory(stage/"Assets"),"Could not create starter Assets");
            for(const auto* dir:asset_dirs)
                require(fs::create_directory(stage/"Assets"/dir),"Could not create starter asset directory");
            const auto write=[](const fs::path& path,const std::string& bytes) {
                std::ofstream out(path,std::ios::binary);
                require(out.is_open(),"Could not open staged project file");
                out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
                out.close();
                require(out.good(),"Could not write staged project file");
            };
            // Safe filename subset above permits explicit quoting without
            // introducing YAML escape sequences. Use the existing defaults.
            const ProjectRenderingSettings settings{};
            const std::string source=
                "format_version: 1\nproject_data:\n"
                "  project_name: \""+name+"\"\n"
                "  realms: [{name: Main, path: Assets/Realms/Main.yaml}]\n"
                "  starting_realm: Main\nbuild_settings:\n"
                "  engine_version: \""+BuildSettings{}.engine_version+"\"\n"
                "  game_dll_name: \""+name+".dll\"\n"
                "rendering_settings:\n"
                "  version: 1\n  intent: Planar2D\n"
                "  logical_width: "+std::to_string(settings.logical_width)+"\n"
                "  logical_height: "+std::to_string(settings.logical_height)+"\n"
                "  pixels_per_unit: "+std::to_string(settings.pixels_per_unit)+"\n"
                "  presentation: Fit\n";
            const std::string realm=R"yaml(RealmFileVersion: 1.0
Settings: {name: Main}
Entities:
  - id: 11
    name: Main Camera
    elements:
      Transform: {id: 21, position: {x: 6.4, y: 3.6, z: 10}}
      BoxCollider: {id: 22}
      Camera: {id: 23, active: true, projection_mode: Orthographic, orthographic_size: 7.2}
)yaml";
            write(stage/file.filename(),source);
            write(stage/"Assets/Realms/Main.yaml",realm);
            ProjectConfig checked;
            fs::path checked_realm;
            std::string diagnostic;
            if(!read_editor_project_selection(stage/file.filename(),checked,checked_realm,diagnostic))
                throw std::runtime_error("Starter project verification failed: "+diagnostic);
            require(checked.project_data.project_name==name &&
                checked.rendering_settings.intent==ProjectRenderingIntent::Planar2D &&
                checked_realm==stage/"Assets/Realms/Main.yaml","Unexpected starter project configuration");
            // Move the complete asset tree first. The descriptor is the
            // commit point; no cross-volume copy or replace flags.
            move_without_replacement(stage/"Assets",root/"Assets");
            assets_published=true;
            move_without_replacement(stage/file.filename(),descriptor);
            published=true;
            error.clear();
        } catch(const std::exception& ex) {
            error=ex.what();
            if(assets_published && !published) {
                try {
                    move_without_replacement(root/"Assets",stage/"Assets");
                } catch(const std::exception& rollback) {
                    error+="; starter Assets retained: "+std::string(rollback.what());
                }
            }
        }
        if(!stage.empty()) {
            // Only known owned files and empty directories, no recursive
            // removal and never delete the selected project directory.
            bool clean=true;
            const auto remove_owned=[&](const fs::path& p) {
                std::error_code ec;fs::remove(p,ec);
                if(ec) clean=false;
            };
            remove_owned(stage/file.filename());
            remove_owned(stage/"Assets/Realms/Main.yaml");
            for(const auto* dir:asset_dirs) remove_owned(stage/"Assets"/dir);
            remove_owned(stage/"Assets");
            remove_owned(stage);
            if(!clean) {
                const std::string warning="New project staging cleanup incomplete: "+stage.string();
                if(published) std::cerr<<"[ProjectDescriptor] "<<warning<<'\n';
                else error+="; "+warning;
            }
        }
        return published;
    }

    bool read_editor_project_selection_snapshot(const fs::path& file,ProjectConfig& output,
                                       fs::path& realm_file,std::string& saved_bytes,std::string& error) {
        ProjectConfig next;
        std::string bytes;
        if (!read_project_descriptor_snapshot(file,next,bytes,error)) return false;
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
            YAML::Node authored;
            if (is_native_realm_file(candidate)) {
                // Native authoring files must be usable by the project workspace.
                const auto root=fs::canonical(fs::path(data.project_path));
                const auto realms=fs::canonical(root/"Assets"/"Realms");
                const auto actual=fs::canonical(candidate);
                auto below=[](const fs::path& child,const fs::path& parent) {
                    auto current=child.parent_path();
                    while (!current.empty()) {
                        if (fs::equivalent(current,parent)) return true;
                        const auto next=current.parent_path();
                        if (next==current) break;
                        current=next;
                    }
                    return false;
                };
                require(fs::is_directory(realms) && below(realms,root) && below(actual,realms) &&
                    realm_file_kind(actual)==realm_file_kind(candidate) && is_native_realm_file(actual),
                    "Native authored Realm must be below project Assets/Realms");
                std::string diagnostic;
                const auto realm_bytes=read_native_realm_bytes(actual,diagnostic);
                if (!realm_bytes) throw std::runtime_error(diagnostic);
                const auto decoded=realm_file_kind(actual)==RealmFileKind::NativeBinary?
                    decode_native_realm_binary(*realm_bytes,diagnostic):decode_native_realm_yaml(*realm_bytes,diagnostic);
                if (!decoded) throw std::runtime_error(diagnostic);
                authored=decoded->authored;
                candidate=actual;
            } else {
                authored=YAML::LoadFile(candidate.string());
            }
            check_map(authored);
            const auto entities=authored["Entities"];
            require(entities.IsDefined() && entities.IsSequence(),
                    "Editor requires an authored Realm with an Entities sequence; runtime Realm conversion is not supported");
            output=std::move(next);
            realm_file=std::move(candidate);
            saved_bytes.swap(bytes);
            error.clear();
            return true;
        } catch (const std::exception& e) {
            error=e.what();
            return false;
        }
    }

    bool read_editor_project_selection(const fs::path& file,ProjectConfig& output,
                                       fs::path& realm_file,std::string& error) {
        std::string bytes;
        return read_editor_project_selection_snapshot(file,output,realm_file,bytes,error);
    }
    bool resolve_editor_realm_target(const fs::path& requested,fs::path& descriptor,
        fs::path& realm,std::string& error) {
        try {
            require(requested.is_absolute() && requested.has_filename(),
                "External Realm requires an absolute file path");
            for(const auto& part:requested)
                require(part!="." && part!="..","External Realm path cannot contain dot segments");
            const auto actual=fs::canonical(requested);
            require(actual==requested && fs::is_regular_file(actual),
                "External Realm must be a regular file at its canonical path");
            const auto kind=realm_file_kind(actual);
            require(kind!=RealmFileKind::Unknown,"External Realm suffix is unsupported");
            fs::path root;
            for(auto parent=actual.parent_path();!parent.empty();) {
                const auto assets=parent.parent_path();
                if(parent.filename()=="Realms" && assets.filename()=="Assets") {
                    require(root.empty(),"Ambiguous nested project Realm roots");
                    root=assets.parent_path();
                }
                if(assets==parent) break;
                parent=assets;
            }
            require(!root.empty(),"External Realm must be under project Assets/Realms");
            fs::path found;
            for(const auto& entry:fs::directory_iterator(root)) {
                auto extension=entry.path().extension().u8string();
                for(auto& ch:extension) if(ch>='A' && ch<='Z') ch=static_cast<char>(ch-'A'+'a');
                if(extension!=".salixproj") continue;
                require(found.empty(),"Multiple project descriptors own this Realm directory");
                found=entry.path();
            }
            require(!found.empty() && fs::is_regular_file(found) && fs::canonical(found)==found,
                "A unique regular project descriptor is required in the owning root");
            ProjectConfig config;fs::path startup;
            std::string diagnostic;
            if(!read_editor_project_selection(found,config,startup,diagnostic))
                throw std::runtime_error("Owning project startup rejected: "+diagnostic);
            const auto bytes=read_native_realm_bytes(actual,diagnostic);
            if(!bytes) throw std::runtime_error(diagnostic);
            YAML::Node authored;
            if(has_native_realm_binary_magic(*bytes)) {
                require(kind==RealmFileKind::NativeBinary,"Native binary Realm has an incorrect suffix");
                auto decoded=decode_native_realm_binary(*bytes,diagnostic);
                if(!decoded) throw std::runtime_error(diagnostic);
                authored=decoded->authored;
            } else if(kind==RealmFileKind::NativeYaml) {
                auto decoded=decode_native_realm_yaml(*bytes,diagnostic);
                if(!decoded) throw std::runtime_error(diagnostic);
                authored=decoded->authored;
            } else {
                const auto documents=YAML::LoadAll(*bytes);
                require(documents.size()==1,"Expected one authored Realm document");
                authored=documents.front();
            }
            check_map(authored);
            require(authored["Entities"].IsDefined() && authored["Entities"].IsSequence(),
                "External target is not an authored Realm; runtime archives are separate");
            auto selected=actual;
            descriptor.swap(found);
            realm.swap(selected);
            error.clear();
            return true;
        } catch(const std::exception& e) {
            error=e.what();
            return false;
        }
    }

    bool parse_external_realm_arguments(const std::vector<std::string>& args,
        std::string& target,std::string& error) {
        try {
            std::string next;
            if(!args.empty() && args.front()=="--open-realm") {
                require(args.size()==2 && !args[1].empty(),"Usage: --open-realm <absolute Realm path>");
                require(realm_file_kind(args[1])!=RealmFileKind::Unknown,"Unsupported external Realm suffix");
                next=args[1];
            } else if(args.size()==1 && realm_file_kind(args.front())!=RealmFileKind::Unknown) {
                next=args.front();
            } else if(args.size()==1 && fs::path(args.front()).is_absolute()) {
                require(false,"Unsupported external Realm suffix");
            } else {
                for(const auto& arg:args)
                    require(arg!="--open-realm","Usage: --open-realm <absolute Realm path>");
            }
            if(!next.empty()) require(fs::path(next).is_absolute(),"External Realm requires an absolute path");
            target.swap(next);
            error.clear();
            return true;
        } catch(const std::exception& e) {
            error=e.what();
            return false;
        }
    }

}
