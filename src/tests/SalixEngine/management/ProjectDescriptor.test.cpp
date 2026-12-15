// QA-006 educational contract: ProjectDescriptor validates typed YAML/JSON descriptors and canonical Realm ownership without activating a Project.
// DescriptorRoot creates an isolated temporary directory; successful reads must not touch cwd/g_project_root_path, and writes use observed-original-byte conflict protection.
// Native Realm preflight is distinct from runtime export or legacy interchange. Invalid envelopes, suffixes, aliases, ambiguous owners and paths must fail without rewriting inputs.
#include <Salix/management/RealmFormat.h>
#include <doctest.h>
#include <Salix/management/ProjectDescriptor.h>
#include <Salix/management/ProjectManager.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <atomic>

namespace {
    using namespace Salix;
    namespace fs=std::filesystem;
    struct DescriptorRoot {
        fs::path root;
        DescriptorRoot() {
            static std::atomic<unsigned> seq{0};
            do { root=fs::temp_directory_path()/("Salix_CRI077p1_"+std::to_string(++seq)); }
            while (!fs::create_directory(root));
        }
        ~DescriptorRoot() { std::error_code ec; fs::remove_all(root,ec); }
        fs::path write(const std::string& name,const std::string& content) {
            const auto path=root/name;
            std::ofstream out(path,std::ios::binary);
            out<<content;
            out.close();
            REQUIRE(out.good());
            return path;
        }
    };
    const std::string yaml=R"(format_version: 1
project_data:
  project_name: Ghost Adventure
  realms:
    - name: Start
      path: Assets/Realms/start.yaml
  starting_realm: Start
build_settings:
  engine_version: "0.1.0"
  game_dll_name: Ghost.dll
rendering_settings:
  version: 1
  intent: Planar2D
  logical_width: 640
  logical_height: 480
  pixels_per_unit: 80
  presentation: Fit
)";
    std::string replace(std::string s,const std::string& old,const std::string& next) {
        const auto i=s.find(old);
        REQUIRE(i!=std::string::npos);
        s.replace(i,old.size(),next);
        return s;
    }
    fs::path repo_root() {
        auto path=fs::current_path();
        while (!path.empty()) {
            if (fs::is_regular_file(path/"src/Sandbox/TestProject/TestProjectYaml.salixproj")) return path;
            auto parent=path.parent_path();
            if (parent==path) break;
            path=parent;
        }
        return {};
    }
}

TEST_SUITE("CRI077p1") {
    using namespace Salix;
    // QA-006 teaching: YAML descriptor must load typed project, build and rendering settings while leaving cwd, global root and original file bytes unchanged.
    TEST_CASE("YAML descriptor loads typed settings without activating project") {
        DescriptorRoot temp;
        const auto cwd=fs::current_path(), global=g_project_root_path;
        const auto file=temp.write("Ghost.salixproj",yaml);
        ProjectConfig result;
        std::string error="old";
        REQUIRE(read_project_descriptor(file,result,error));
        CHECK(error.empty());
        CHECK(result.project_data.project_name=="Ghost Adventure");
        CHECK(fs::path(result.project_data.project_path).lexically_normal()==temp.root.lexically_normal());
        CHECK(result.project_data.project_file_name=="Ghost.salixproj");
        REQUIRE(result.project_data.realms.size()==1);
        CHECK(result.project_data.realms[0].path=="Assets/Realms/start.yaml");
        CHECK(result.project_data.starting_realm=="Start");
        CHECK(result.build_settings.game_dll_name=="Ghost.dll");
        CHECK(result.rendering_settings.intent==ProjectRenderingIntent::Planar2D);
        CHECK(result.rendering_settings.logical_width==640);
        CHECK(result.rendering_settings.logical_height==480);
        CHECK(result.rendering_settings.pixels_per_unit==80);
        CHECK(fs::current_path()==cwd);
        CHECK(g_project_root_path==global);
        std::ifstream in(file,std::ios::binary);
        std::ostringstream bytes; bytes<<in.rdbuf();
        CHECK(bytes.str()==yaml);
        CHECK_FALSE(fs::exists(temp.root/"Assets"));
    }

    // QA-006 teaching: Cereal JSON and YAML encodings can normalize to equivalent typed ProjectConfig after file-relative path derivation.
    TEST_CASE("Cereal JSON and YAML normalize to the same typed configuration") {
        DescriptorRoot temp;
        ProjectConfig from_yaml,from_json;
        std::string error;
        REQUIRE(read_project_descriptor(temp.write("Yaml.salixproj",yaml),from_yaml,error));
        from_yaml.project_data.project_path="Stale absolute location";
        from_yaml.project_data.project_file_name="Old.salixproj";
        std::ostringstream out;
        { cereal::JSONOutputArchive archive(out); archive(from_yaml); }
        REQUIRE(read_project_descriptor(temp.write("Moved.salixproj",out.str()),from_json,error));
        CHECK(fs::path(from_json.project_data.project_path).lexically_normal()==temp.root.lexically_normal());
        CHECK(from_json.project_data.project_file_name=="Moved.salixproj");
        CHECK(from_json.project_data.project_name==from_yaml.project_data.project_name);
        CHECK(from_json.project_data.realms[0].name==from_yaml.project_data.realms[0].name);
        CHECK(from_json.project_data.realms[0].path==from_yaml.project_data.realms[0].path);
        CHECK(from_json.project_data.starting_realm==from_yaml.project_data.starting_realm);
        CHECK(from_json.build_settings.engine_version==from_yaml.build_settings.engine_version);
        CHECK(from_json.build_settings.game_dll_name==from_yaml.build_settings.game_dll_name);
        CHECK(from_json.rendering_settings.intent==from_yaml.rendering_settings.intent);
        CHECK(from_json.rendering_settings.logical_width==640);
        CHECK(from_json.rendering_settings.logical_height==480);
        CHECK(from_json.rendering_settings.pixels_per_unit==80);
    }

    // QA-006 teaching: Read the actual historical Sandbox YAML and JSON fixtures without mutating checked-in descriptor or runtime Realm bytes.
    TEST_CASE("actual historical Sandbox YAML and JSON descriptors remain untouched") {
        const auto root=repo_root();
        REQUIRE_FALSE(root.empty());
        const auto dir=root/"src/Sandbox/TestProject";
        for (const auto* name:{"TestProjectYaml.salixproj","TestProject.salixproj"}) {
            ProjectConfig config;
            std::string error;
            REQUIRE(read_project_descriptor(dir/name,config,error));
            CHECK(config.project_data.project_name=="TestProject");
            // Compare path components, not native versus mixed separator spelling.
            CHECK(fs::path(config.project_data.project_path).lexically_normal()==dir.lexically_normal());
            CHECK(config.project_data.project_file_name==name);
            CHECK(config.project_data.starting_realm=="Default");
            CHECK(config.rendering_settings.is_legacy_default());
            CHECK(config.build_settings.game_dll_name=="TestProject.dll");
            REQUIRE_FALSE(config.project_data.realms.empty());
            CHECK(fs::is_regular_file(dir/config.project_data.realms.back().path));
        }
    }

    // QA-006 teaching: Unwrapped legacy JSON is accepted with derived current descriptor path/name while preserving absent legacy rendering defaults.
    TEST_CASE("unwrapped JSON is accepted with derived paths and legacy settings") {
        DescriptorRoot temp;
        auto file=temp.write("Direct.salixproj",R"({"project_data":{"project_name":"Direct","realms":[],"starting_realm":""},"build_settings":{"engine_version":"0.1.0","game_dll_name":""}})");
        ProjectConfig config;
        std::string error;
        REQUIRE(read_project_descriptor(file,config,error));
        CHECK(config.project_data.project_name=="Direct");
        CHECK(config.project_data.realms.empty());
        CHECK(config.project_data.project_file_name=="Direct.salixproj");
        CHECK(config.rendering_settings.is_legacy_default());
    }

    // QA-006 teaching: Malformed YAML, invalid version, conflicting aliases and missing declared realm must reject without modifying caller output.
    TEST_CASE("malformed YAML and ambiguous aliases reject without changing output") {
        DescriptorRoot temp;
        ProjectConfig config;
        config.project_data.project_name="Retain";
        config.rendering_settings.intent=ProjectRenderingIntent::Spatial;
        std::string error;
        for (const auto& bad:std::vector<std::string>{
            replace(yaml,"format_version: 1","format_version: 2"),
            replace(yaml,"  starting_realm: Start","  starting_realm: Start\n  starting_scene: Start"),
            replace(yaml,"  starting_realm: Start","  starting_realm: Missing"),
            replace(yaml,"  project_name: Ghost Adventure","  project_name: A\n  project_name: B"),
            replace(yaml,"  logical_width: 640","  logical_width: 0"),
            replace(yaml,"  pixels_per_unit: 80","  pixels_per_unit: .inf"),
            replace(yaml,"  presentation: Fit","  presentation: Stretch"),
            replace(yaml,"  presentation: Fit",""),
            replace(yaml,"Assets/Realms/start.yaml","../outside.yaml"),
            replace(yaml,"Assets/Realms/start.yaml","C:/outside.yaml"),
            yaml+"\n---\nother: value\n"}) {
            CHECK_FALSE(read_project_descriptor(temp.write("Bad.salixproj",bad),config,error));
            CHECK_FALSE(error.empty());
            CHECK(config.project_data.project_name=="Retain");
            CHECK(config.rendering_settings.intent==ProjectRenderingIntent::Spatial);
        }
    }

    // QA-006 teaching: JSON parsing is strict: malformed JSON cannot fall back to YAML, and duplicate or wrong-typed fields must fail.
    TEST_CASE("strict JSON never falls back to YAML and rejects duplicates and invalid types") {
        DescriptorRoot temp;
        ProjectConfig source,output;
        std::string error;
        REQUIRE(read_project_descriptor(temp.write("Source.salixproj",yaml),source,error));
        std::ostringstream out;
        { cereal::JSONOutputArchive archive(out); archive(source); }
        const auto valid=out.str();
        for (const auto& bad:std::vector<std::string>{
            "{project_data: {}, build_settings: {}}",
            valid+"garbage",
            replace(valid,"\"logical_width\": 640","\"logical_width\": \"640\""),
            replace(valid,"\"intent\": \"Planar2D\"","\"intent\": \"Unknown\""),
            replace(valid,"\"logical_width\": 640","\"logical_width\": 640, \"logical_width\": 800"),
            replace(valid,"\"starting_realm\": \"Start\"","\"starting_realm\": \"Start\", \"starting_scene\": \"Start\"")}) {
            CHECK_FALSE(read_project_descriptor(temp.write("Bad.salixproj",bad),output,error));
            CHECK_FALSE(error.empty());
        }
    }

    // QA-006 teaching: Missing input, directory instead of file, oversized file, binary NUL bytes and empty descriptor all reject with no side effects.
    TEST_CASE("missing directory oversized and binary descriptors fail without side effects") {
        DescriptorRoot temp;
        ProjectConfig output;
        output.project_data.project_name="Keep";
        std::string error;
        for (const auto& file:{temp.root/"missing.salixproj",temp.root,
             temp.write("Large.salixproj",std::string(1024*1024+1,'x')),
             temp.write("Binary.salixproj",std::string("ab\0cd",5)),
             temp.write("Empty.salixproj","")}) {
            CHECK_FALSE(read_project_descriptor(file,output,error));
            CHECK_FALSE(error.empty());
            CHECK(output.project_data.project_name=="Keep");
        }
    }
}


TEST_SUITE("CRI077g3_Formats") {
    using namespace Salix;
    // QA-006 teaching: Historical checked-in JSON descriptor is valid metadata while the original runtime Realm may still be incomplete; report that boundary honestly.
    TEST_CASE("Historical Sandbox descriptor is JSON but its original runtime Realm is incomplete") {
        const auto root=repo_root();
        REQUIRE_FALSE(root.empty());
        const auto dir=root/"src/Sandbox/TestProject";
        const auto historical=dir/"TestProject.salixproj";
        const auto authored=dir/"TestProjectYaml.salixproj";
        const auto runtime=dir/"Assets/Scenes/Default.scene";
        const auto bytes=[](const fs::path& path) {
            std::ifstream in(path,std::ios::binary);
            REQUIRE(in.is_open());
            std::ostringstream out;out<<in.rdbuf();return out.str();
        };
        const auto old_descriptor=bytes(historical);
        const auto old_runtime=bytes(runtime);
        const auto old_authored=bytes(authored);
        ProjectConfig config;
        std::string error;
        REQUIRE(read_project_descriptor(historical,config,error));
        CHECK(config.project_data.project_name=="TestProject");
        CHECK(config.project_data.starting_realm=="Default");
        fs::path realm;
        REQUIRE(read_editor_project_selection(authored,config,realm,error));
        CHECK(realm==dir/"Assets/Scenes/default_realm.yaml");
        ProjectManager projects;
        projects.set_project_to_load("Previous.salixproj");
        projects.set_loaded_project_directory("Previous");
        const auto previous_root=g_project_root_path;
        CHECK_FALSE(projects.select_runtime_project(historical.string(),error));
        CHECK(error.find("Malformed or incomplete runtime JSON")!=std::string::npos);
        CHECK(error.find("Default.scene")!=std::string::npos);
        CHECK_FALSE(projects.select_runtime_project(authored.string(),error));
        CHECK(error.find("export authored YAML before running")!=std::string::npos);
        CHECK(projects.get_project_to_load()=="Previous.salixproj");
        CHECK(projects.get_loaded_project_directory()=="Previous");
        CHECK(projects.get_active_project()==nullptr);
        CHECK(projects.consume_runtime_export_filename().empty());
        CHECK(g_project_root_path==previous_root);
        CHECK(bytes(historical)==old_descriptor);
        CHECK(bytes(runtime)==old_runtime);
        CHECK(bytes(authored)==old_authored);
    }

    // QA-006 teaching: Runtime preflight distinguishes invalid JSON, binary-like bytes and wrong envelope, then succeeds after a valid file replaces errors.
    TEST_CASE("Runtime preflight distinguishes malformed JSON binary-like data and wrong envelope then recovers") {
        DescriptorRoot temp;
        fs::create_directories(temp.root/"Assets/Realms");
        const auto descriptor=temp.write("Ghost.salixproj",yaml);
        const auto relative="Assets/Realms/start.yaml";
        ProjectManager projects;
        projects.set_project_to_load("Previous.salixproj");
        projects.set_loaded_project_directory("Previous");
        const auto previous_root=g_project_root_path;
        std::string error;
        const std::vector<std::pair<std::string,std::string>> invalid{
            {"Entities: []","export authored YAML before running"},
            {"{\"value0\": {","Malformed or incomplete runtime JSON"},
            {std::string("ab\0cd",5),"Binary-like data"},
            {"{}","invalid runtime Realm document shape"},
            {"{\"value0\":{\"name\":\"Ghost\"}}","invalid runtime Realm document shape"}
        };
        for (const auto& example:invalid) {
            temp.write(relative,example.first);
            CHECK_FALSE(projects.select_runtime_project(descriptor.string(),error));
            INFO(error);
            CHECK(error.find(example.second)!=std::string::npos);
            CHECK(error.find("start.yaml")!=std::string::npos);
            CHECK(projects.get_project_to_load()=="Previous.salixproj");
            CHECK(projects.get_loaded_project_directory()=="Previous");
            CHECK(projects.get_active_project()==nullptr);
            CHECK(projects.consume_runtime_export_filename().empty());
            CHECK(g_project_root_path==previous_root);
        }
        temp.write(relative,R"({"value0":{"name":"Ghost","path":"Undefined","entities":[]}})");
        REQUIRE(projects.select_runtime_project(descriptor.string(),error));
        CHECK(error.empty());
        CHECK(fs::path(projects.get_project_to_load())==descriptor);
        CHECK(projects.get_active_project()==nullptr);
        CHECK(g_project_root_path==previous_root);
        CHECK(projects.consume_runtime_export_filename().empty());
    }
}


TEST_SUITE("CRI077j_Project") {
    using namespace Salix;
    // QA-006 teaching: Creating a new authored project publishes a valid relocated descriptor and starter asset tree without modifying process globals.
    TEST_CASE("New authored project creates readable relocated descriptor and starter asset tree without changing globals") {
        DescriptorRoot temp;
        const auto parent=temp.root/"New Project";
        REQUIRE(fs::create_directory(parent));
        const auto descriptor=parent/"New Project.salixproj";
        const auto cwd=fs::current_path(),global=g_project_root_path;
        std::string error;
        REQUIRE(create_authored_project(descriptor,error));
        CHECK(error.empty());
        ProjectConfig config;fs::path realm;
        REQUIRE(read_editor_project_selection(descriptor,config,realm,error));
        CHECK(config.project_data.project_name=="New Project");
        CHECK(config.project_data.starting_realm=="Main");
        CHECK(config.rendering_settings.intent==ProjectRenderingIntent::Planar2D);
        CHECK(config.rendering_settings.logical_width==1280);
        CHECK(config.rendering_settings.logical_height==720);
        CHECK(config.rendering_settings.pixels_per_unit==100);
        CHECK(realm==parent/"Assets/Realms/Main.yaml");
        for(const auto* dir:{"Realms","Images","Audio","Models","Scripts"})
            CHECK(fs::is_directory(parent/"Assets"/dir));
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==2);
        CHECK_FALSE(fs::exists(parent/"New Project.salixproj.editor-layout"));
        CHECK(fs::current_path()==cwd);CHECK(g_project_root_path==global);
        const auto moved=temp.root/"Moved";
        fs::rename(parent,moved);
        REQUIRE(read_editor_project_selection(moved/descriptor.filename(),config,realm,error));
        CHECK(realm==moved/"Assets/Realms/Main.yaml");
        CHECK(fs::path(config.project_data.project_path)==moved);
    }

    // QA-006 teaching: Invalid project filenames and nonempty destination folders must be rejected before any overwrite or partial tree creation.
    TEST_CASE("New authored project rejects invalid filenames and nonempty folders without overwriting") {
        DescriptorRoot temp;
        const auto parent=temp.root/"Empty";
        REQUIRE(fs::create_directory(parent));
        std::string error;
        for(const auto& path:{fs::path{},fs::path("Relative.salixproj"),parent/"Wrong.json",
                parent/"NUL.salixproj",parent/"Bad.name.salixproj",parent/"Bad name .salixproj",
                temp.root/"Missing"/"New.salixproj"}) {
            CHECK_FALSE(create_authored_project(path,error));CHECK_FALSE(error.empty());
            CHECK(fs::is_empty(parent));
        }
        const auto descriptor=parent/"New.salixproj";
        REQUIRE(create_authored_project(descriptor,error));
        auto bytes=[](const fs::path& p){std::ifstream in(p,std::ios::binary);std::ostringstream out;out<<in.rdbuf();return out.str();};
        const auto before=bytes(descriptor);
        const auto realm=parent/"Assets/Realms/Main.yaml";
        const auto source=bytes(realm);
        CHECK_FALSE(create_authored_project(descriptor,error));
        CHECK_FALSE(create_authored_project(parent/"Different.salixproj",error));
        CHECK(bytes(descriptor)==before);CHECK(bytes(realm)==source);
        CHECK_FALSE(fs::exists(parent/"Different.salixproj"));
        CHECK(std::distance(fs::directory_iterator(parent),fs::directory_iterator{})==2);
    }
}

TEST_SUITE("CRI078a1_ProjectDescriptorSave") {
    using namespace Salix;
    namespace fs=std::filesystem;
    static std::string descriptor_bytes(const fs::path& p) {
        std::ifstream in(p,std::ios::binary);std::ostringstream out;out<<in.rdbuf();return out.str();
    }

    // QA-006 teaching: Verified descriptor publication must not rewrite existing Realms, workspace preferences or editor layout files.
    TEST_CASE("Verified project configuration publication does not write Realms or workspace preferences") {
        DescriptorRoot temp;
        const auto file=temp.write("Ghost.salixproj",yaml);
        REQUIRE(fs::create_directories(temp.root/"Assets/Realms"));
        const auto realm=temp.write("Assets/Realms/start.yaml","Entities: []\n");
        const auto workspace=temp.write("Ghost.salixproj.editor-workspace","retained workspace");
        const auto layout=temp.write("Ghost.salixproj.editor-layout","retained layout");
        ProjectConfig config;fs::path selected;
        std::string bytes,error,warning;
        REQUIRE(read_editor_project_selection_snapshot(file,config,selected,bytes,error));
        CHECK(bytes==yaml);CHECK(fs::equivalent(selected,realm));
        const auto old_time=fs::last_write_time(file);
        REQUIRE(save_project_descriptor(file,config,bytes,error,warning));
        CHECK(bytes==yaml);CHECK(fs::last_write_time(file)==old_time);
        config.project_data.project_name="Changed project";
        config.project_data.realms.emplace_back("Next","Assets/Realms/next.yaml");
        config.build_settings.game_dll_name="NewGame.dll";
        config.rendering_settings.logical_width=1920;
        config.rendering_settings.pixels_per_unit=81.125f;
        INFO(error);REQUIRE(save_project_descriptor(file,config,bytes,error,warning));
        CHECK(error.empty());CHECK(bytes==descriptor_bytes(file));CHECK(bytes!=yaml);
        ProjectConfig loaded;REQUIRE(read_project_descriptor(file,loaded,error));
        CHECK(loaded.project_data.project_name=="Changed project");
        CHECK(loaded.project_data.starting_realm=="Start");
        REQUIRE(loaded.project_data.realms.size()==2);
        CHECK(loaded.project_data.realms[1].path=="Assets/Realms/next.yaml");
        CHECK(loaded.build_settings.game_dll_name=="NewGame.dll");
        CHECK(loaded.rendering_settings.logical_width==1920);
        CHECK(loaded.rendering_settings.pixels_per_unit==81.125f);
        CHECK(descriptor_bytes(realm)=="Entities: []\n");
        CHECK(descriptor_bytes(workspace)=="retained workspace");
        CHECK(descriptor_bytes(layout)=="retained layout");
        CHECK_FALSE(fs::exists(temp.root/"Assets/Realms/next.yaml"));
        CHECK(std::distance(fs::directory_iterator(temp.root),fs::directory_iterator{})==4);
    }

    // QA-006 teaching: Stale original bytes, invalid typed settings and identity mismatch block save while retaining descriptor contents exactly.
    TEST_CASE("Conflict invalid configuration and identity mismatch retain exact descriptor baseline") {
        DescriptorRoot temp;const auto file=temp.write("Ghost.salixproj",yaml);
        ProjectConfig config;std::string bytes,error,warning;
        REQUIRE(read_project_descriptor_snapshot(file,config,bytes,error));
        config.project_data.starting_realm="Missing";
        CHECK_FALSE(save_project_descriptor(file,config,bytes,error,warning));
        CHECK(bytes==yaml);CHECK(descriptor_bytes(file)==yaml);
        config.project_data.starting_realm="Start";
        config.project_data.project_name="Edited";
        const auto other=temp.write("Other.salixproj",yaml);
        CHECK_FALSE(save_project_descriptor(other,config,bytes,error,warning));
        CHECK(descriptor_bytes(other)==yaml);
        const auto changed=yaml+"# External edit\n";
        temp.write("Ghost.salixproj",changed);
        CHECK_FALSE(save_project_descriptor(file,config,bytes,error,warning));
        CHECK(error.find("changed outside")!=std::string::npos);
        CHECK(bytes==yaml);CHECK(descriptor_bytes(file)==changed);
        fs::remove(file);
        CHECK_FALSE(save_project_descriptor(file,config,bytes,error,warning));
        CHECK_FALSE(fs::exists(file));CHECK(bytes==yaml);
    }

    // QA-006 teaching: Unknown metadata and legacy JSON can be preserved unchanged; edited formats that cannot roundtrip safely must fail closed.
    TEST_CASE("Unknown metadata and legacy JSON are preserved unchanged; edited unsupported formats fail closed") {
        DescriptorRoot temp;
        const auto extended=yaml+"editor: {workspace: [A, B]}\n";
        const auto file=temp.write("Extended.salixproj",extended);
        ProjectConfig config;std::string bytes,error,warning;
        REQUIRE(read_project_descriptor_snapshot(file,config,bytes,error));
        REQUIRE(save_project_descriptor(file,config,bytes,error,warning));
        CHECK(bytes==extended);CHECK(descriptor_bytes(file)==extended);
        config.project_data.project_name="Edited";
        CHECK_FALSE(save_project_descriptor(file,config,bytes,error,warning));
        CHECK(error.find("unmodeled")!=std::string::npos);
        CHECK(bytes==extended);CHECK(descriptor_bytes(file)==extended);
        const auto json=R"({"project_data":{"project_name":"Direct","realms":[],"starting_realm":""},"build_settings":{"engine_version":"0.1.0","game_dll_name":""}})";
        const auto j=temp.write("Legacy.salixproj",json);
        REQUIRE(read_project_descriptor_snapshot(j,config,bytes,error));
        REQUIRE(save_project_descriptor(j,config,bytes,error,warning));
        CHECK(descriptor_bytes(j)==json);
        config.project_data.project_name="Edited JSON";
        CHECK_FALSE(save_project_descriptor(j,config,bytes,error,warning));
        CHECK(error.find("migration")!=std::string::npos);
        CHECK(bytes==json);CHECK(descriptor_bytes(j)==json);
        const auto broken=temp.write("Broken.salixproj","invalid");
        CHECK_FALSE(read_project_descriptor_snapshot(broken,config,bytes,error));
        CHECK(bytes==json);CHECK(config.project_data.project_name=="Edited JSON");
    }
}

TEST_SUITE("CRI078c2_ProjectDescriptor") {
    using namespace Salix;
    // QA-006 teaching: Native YAML starting Realm preflight checks envelope and suffix separately, keeping the project descriptor unmodified.
    TEST_CASE("Native starting Realm preflight distinguishes envelope and suffix without changing the descriptor") {
        DescriptorRoot temp;
        fs::create_directories(temp.root/"Assets/Realms");
        const auto native=temp.root/"Assets/Realms/start.realmy";
        const auto descriptor_bytes=replace(yaml,"Assets/Realms/start.yaml","Assets/Realms/start.realmy");
        const auto descriptor=temp.write("Native.salixproj",descriptor_bytes);
        const std::string plain="RealmFileVersion: 1.0\nSettings: {name: Main}\nEntities: []\n";
        std::string error,saved="old";
        const auto encoded=encode_native_realm_yaml(YAML::Load(plain),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(encoded.has_value());
        temp.write("Assets/Realms/start.realmy",*encoded);
        ProjectConfig config;fs::path source;
        REQUIRE(read_editor_project_selection_snapshot(descriptor,config,source,saved,error));
        CHECK(fs::equivalent(source,native));
        CHECK(saved==descriptor_bytes);
        CHECK(config.project_data.starting_realm=="Start");
        temp.write("Assets/Realms/start.realmy",plain);
        CHECK_FALSE(read_editor_project_selection_snapshot(descriptor,config,source,saved,error));
        CHECK(saved==descriptor_bytes);
        CHECK(fs::equivalent(source,native));
        temp.write("Assets/Realms/start.realmy",*encoded);
        temp.write("Assets/Realms/start.yaml",*encoded);
        const auto wrong=temp.write("Wrong.salixproj",yaml);
        CHECK_FALSE(read_editor_project_selection_snapshot(wrong,config,source,saved,error));
        CHECK(saved==descriptor_bytes);
        CHECK(fs::equivalent(source,native));
        temp.write("Assets/Realms/start.yaml",plain);
        REQUIRE(read_editor_project_selection_snapshot(wrong,config,source,saved,error));
        CHECK(source.filename()=="start.yaml");
    }
}

TEST_SUITE("CRI078c3_ProjectDescriptor") {
    using namespace Salix;
    // QA-006 teaching: Binary native starting Realm similarly requires strict envelope and expected suffix; no implicit conversion from YAML text.
    TEST_CASE("Binary starting Realm preflight distinguishes envelope and suffix without changing the descriptor") {
        DescriptorRoot temp;
        fs::create_directories(temp.root/"Assets/Realms");
        const auto native=temp.root/"Assets/Realms/start.realm";
        const auto descriptor_bytes=replace(yaml,"Assets/Realms/start.yaml","Assets/Realms/start.realm");
        const auto descriptor=temp.write("Native.salixproj",descriptor_bytes);
        const std::string plain="RealmFileVersion: 1.0\nSettings: {name: Main}\nEntities: []\n";
        std::string error,saved="old";
        const auto encoded=encode_native_realm_binary(YAML::Load(plain),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(encoded.has_value());
        temp.write("Assets/Realms/start.realm",*encoded);
        ProjectConfig config;fs::path source;
        REQUIRE(read_editor_project_selection_snapshot(descriptor,config,source,saved,error));
        CHECK(fs::equivalent(source,native));
        CHECK(saved==descriptor_bytes);
        CHECK(config.project_data.starting_realm=="Start");
        temp.write("Assets/Realms/start.realm",*encoded+"x");
        CHECK_FALSE(read_editor_project_selection_snapshot(descriptor,config,source,saved,error));
        CHECK(saved==descriptor_bytes);
        CHECK(fs::equivalent(source,native));
        temp.write("Assets/Realms/start.realm",*encoded);
        temp.write("Assets/Realms/start.yaml",*encoded);
        const auto wrong=temp.write("Wrong.salixproj",yaml);
        CHECK_FALSE(read_editor_project_selection_snapshot(wrong,config,source,saved,error));
        CHECK(saved==descriptor_bytes);
        CHECK(fs::equivalent(source,native));
        temp.write("Assets/Realms/start.yaml",plain);
        REQUIRE(read_editor_project_selection_snapshot(wrong,config,source,saved,error));
        CHECK(source.filename()=="start.yaml");
    }
}

TEST_SUITE("CRI078c4_ProjectDescriptor") {
    using namespace Salix;
    // QA-006 teaching: External Realm resolver must locate a unique canonical owning project even for nested supported files, without editing its descriptor.
    TEST_CASE("External Realm resolves unique canonical owner including nested files, without descriptor mutation") {
        DescriptorRoot temp;
        const auto descriptor=temp.write("Owner.salixproj",yaml);
        fs::create_directories(temp.root/"Assets/Realms/Nested");
        temp.write("Assets/Realms/start.yaml","Entities: []");
        std::string error;
        const auto binary=encode_native_realm_binary(YAML::Load("RealmFileVersion: 1.0\nSettings: {name: Other}\nEntities: []"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(binary.has_value());
        const auto target=fs::canonical(temp.write("Assets/Realms/Nested/Other.realm",*binary));
        fs::path owner,realm;
        REQUIRE(resolve_editor_realm_target(target,owner,realm,error));
        CHECK(fs::equivalent(owner,descriptor));CHECK(realm==target);
        std::ifstream in(descriptor,std::ios::binary);
        std::ostringstream contents;contents<<in.rdbuf();
        CHECK(contents.str()==yaml);
        const auto duplicate=temp.write("Second.SALIXPROJ",yaml);
        CHECK_FALSE(resolve_editor_realm_target(target,owner,realm,error));
        CHECK(error.find("Multiple")!=std::string::npos);
        CHECK(fs::equivalent(owner,descriptor));CHECK(realm==target);
        REQUIRE(fs::remove(duplicate));
        REQUIRE(resolve_editor_realm_target(target,owner,realm,error));
    }
    // QA-006 teaching: External selection rejects runtime archives, wrong suffixes, missing owners and paths outside the project boundary.
    TEST_CASE("External Realm rejects runtime archives, wrong suffix, missing owner and outside paths") {
        DescriptorRoot temp;
        fs::create_directories(temp.root/"Assets/Realms");
        temp.write("Owner.salixproj",yaml);
        temp.write("Assets/Realms/start.yaml","Entities: []");
        std::string error;
        fs::path owner="prior",realm="prior-realm";
        const auto runtime=temp.write("Assets/Realms/runtime.realm",R"({"value0":{"entities":[]}})");
        const auto outside=temp.write("Outside.yaml","Entities: []");
        for(const auto& bad:{fs::canonical(runtime),fs::canonical(outside),fs::path("relative.realm")}) {
            CHECK_FALSE(resolve_editor_realm_target(bad,owner,realm,error));
            CHECK(owner=="prior");CHECK(realm=="prior-realm");
        }
        const auto good=fs::canonical(temp.write("Assets/Realms/Other.yaml","Entities: []"));
        REQUIRE(resolve_editor_realm_target(good,owner,realm,error));
        REQUIRE(fs::remove(temp.root/"Owner.salixproj"));
        CHECK_FALSE(resolve_editor_realm_target(good,owner,realm,error));
        CHECK(realm==good);
    }
    // QA-006 teaching: Malformed native contents or mismatched suffix prevent external owner preflight and leave output parameters unchanged.
    TEST_CASE("External owner preflight rejects malformed native and suffix mismatches while retaining outputs") {
        DescriptorRoot temp;
        fs::create_directories(temp.root/"Assets/Realms");
        const auto descriptor=temp.write("Owner.salixproj",yaml);
        temp.write("Assets/Realms/start.yaml","Entities: []");
        const auto malformed=temp.write("Assets/Realms/Bad.realmy",
            "SalixRealm:\n  format_version: 1\n  document_guid: bad\nRealm:\n  Entities: []\n");
        std::string error;
        const auto binary=encode_native_realm_binary(YAML::Load(
            "RealmFileVersion: 1\nSettings: {name: Binary}\nEntities: []"),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(binary.has_value());
        const auto mislabeled=temp.write("Assets/Realms/Wrong.realmy",*binary);
        const auto runtime=temp.write("Assets/Realms/Runtime.rlm",
            R"({"value0":{"name":"Runtime","entities":[]}})");
        const auto legacy=temp.write("Assets/Realms/Legacy.realm",
            "RealmFileVersion: 1\nSettings: {name: Legacy}\nEntities: []\n");
        fs::path owner="prior-owner",realm="prior-realm";
        for(const auto& bad:{fs::canonical(malformed),fs::canonical(mislabeled),fs::canonical(runtime)}) {
            CHECK_FALSE(resolve_editor_realm_target(bad,owner,realm,error));
            CHECK_FALSE(error.empty());
            CHECK(owner=="prior-owner");
            CHECK(realm=="prior-realm");
        }
        REQUIRE(resolve_editor_realm_target(fs::canonical(legacy),owner,realm,error));
        CHECK(fs::equivalent(owner,descriptor));
        CHECK(realm==fs::canonical(legacy));
        std::ifstream in(legacy,std::ios::binary);
        std::string bytes(std::istreambuf_iterator<char>{in},std::istreambuf_iterator<char>{});
        CHECK(bytes=="RealmFileVersion: 1\nSettings: {name: Legacy}\nEntities: []\n");
        std::ifstream desc(descriptor,std::ios::binary);
        std::string descriptor_bytes(std::istreambuf_iterator<char>{desc},std::istreambuf_iterator<char>{});
        CHECK(descriptor_bytes==yaml);
    }

    // QA-006 teaching: Ambiguous nested project roots and noncanonical dot segments must not choose a potentially wrong owner.
    TEST_CASE("External owner rejects ambiguous nested roots and noncanonical dot segments") {
        DescriptorRoot temp;
        fs::create_directories(temp.root/"Assets/Realms/Assets/Realms");
        temp.write("Owner.salixproj",yaml);
        temp.write("Assets/Realms/start.yaml","Entities: []");
        const auto normal=fs::canonical(temp.write("Assets/Realms/Other.yaml","Entities: []\n"));
        const auto nested=fs::canonical(temp.write("Assets/Realms/Assets/Realms/Other.yaml","Entities: []\n"));
        fs::path owner="retained-owner",realm="retained-realm";
        std::string error;
        CHECK_FALSE(resolve_editor_realm_target(nested,owner,realm,error));
        CHECK(error.find("Ambiguous nested project Realm roots")!=std::string::npos);
        CHECK(owner=="retained-owner");CHECK(realm=="retained-realm");
        for(const auto& alias:{normal.parent_path()/"."/"Other.yaml",
                              normal.parent_path()/".."/"Realms"/"Other.yaml"}) {
            CHECK_FALSE(resolve_editor_realm_target(alias,owner,realm,error));
            CHECK_FALSE(error.empty());
            CHECK(owner=="retained-owner");CHECK(realm=="retained-realm");
        }
        REQUIRE(resolve_editor_realm_target(normal,owner,realm,error));
        CHECK(realm==normal);
    }

    // QA-006 teaching: An invalid configured starting Realm in the candidate owner blocks external selection without changing prior selected values.
    TEST_CASE("External owner with invalid declared startup rejects without changing selected bytes") {
        DescriptorRoot temp;
        fs::create_directories(temp.root/"Assets/Realms");
        const auto bad_descriptor=replace(yaml,"starting_realm: Start","starting_realm: Missing");
        const auto descriptor=temp.write("Owner.salixproj",bad_descriptor);
        temp.write("Assets/Realms/start.yaml","Entities: []");
        const auto target=fs::canonical(temp.write("Assets/Realms/Other.yaml","Entities: []\n"));
        fs::path owner="previous",realm="previous";
        std::string error;
        CHECK_FALSE(resolve_editor_realm_target(target,owner,realm,error));
        CHECK(error.find("Owning project startup rejected")!=std::string::npos);
        CHECK(owner=="previous");CHECK(realm=="previous");
        std::ifstream desc(descriptor,std::ios::binary);
        std::string content(std::istreambuf_iterator<char>{desc},std::istreambuf_iterator<char>{});
        CHECK(content==bad_descriptor);
        std::ifstream source(target,std::ios::binary);
        std::string source_bytes(std::istreambuf_iterator<char>{source},std::istreambuf_iterator<char>{});
        CHECK(source_bytes=="Entities: []\n");
    }

    // QA-006 teaching: Host argument parser accepts a single absolute Realm path or explicit --open-realm switch and preserves prior target on invalid input.
    TEST_CASE("Host argument parsing accepts one absolute Realm path or explicit switch only") {
        const auto file=(fs::temp_directory_path()/"Space Folder"/"A.realm").string();
        std::string target="old",error;
        REQUIRE(parse_external_realm_arguments({"--open-realm",file},target,error));
        CHECK(target==file);
        REQUIRE(parse_external_realm_arguments({file},target,error));
        CHECK(target==file);
        CHECK_FALSE(parse_external_realm_arguments({"--open-realm"},target,error));
        CHECK(target==file);
        CHECK_FALSE(parse_external_realm_arguments({"--open-realm","relative.realm"},target,error));
        CHECK(target==file);
        CHECK_FALSE(parse_external_realm_arguments({"--open-realm",file,"extra"},target,error));
        CHECK(target==file);
        const auto runtime=(fs::temp_directory_path()/"Space Folder"/"Runtime.json").string();
        CHECK_FALSE(parse_external_realm_arguments({runtime},target,error));
        CHECK(error.find("Unsupported external Realm suffix")!=std::string::npos);
        CHECK(target==file);
        CHECK_FALSE(parse_external_realm_arguments({"--open-realm",runtime},target,error));
        CHECK(target==file);
        REQUIRE(parse_external_realm_arguments({},target,error));
        CHECK(target.empty());CHECK(error.empty());
    }
}
