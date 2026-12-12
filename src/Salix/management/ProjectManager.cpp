// =================================================================================
// Filename:    Salix/management/ProjectManager.cpp
// Author:      SalixGameStudio
// Description: Implements the ProjectManager, which creates, loads, and manages
//              game projects.
// =================================================================================

#include <Salix/core/Core.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/RealmFormat.h>
#include <Salix/management/UserStoragePaths.h>
#include <Salix/management/ProjectNavigationPreferences.h>
#include <Salix/management/Project.h>
#include <Salix/management/FileManager.h>
#include <Salix/management/ProjectConfig.h>
#include <Salix/management/ProjectDescriptor.h>
#include <Salix/management/RealmData.h>
#include <Salix/core/InitContext.h>
#include <filesystem>  
#include <fstream>     
#include <iostream>
#include <string>
#include <iomanip>
#include <stdexcept>     
// For std::setw if you want formatted JSON output
// Cereal headers required for ProjectConfig and RealmData manifest
#include <cereal/cereal.hpp>
// Cereal archives
#include <cereal/archives/json.hpp>
// For JSON archives (ProjectConfig & RealmData manifest)
// Cereal types (needed for std::string, std::vector inside ProjectConfig/RealmData)
#include <cereal/types/string.hpp>         
#include <cereal/types/vector.hpp>         
#include <cereal/types/array.hpp>

namespace Salix {

    #ifdef SALIX_TESTS_ENABLED
    static bool G_FORCE_PROJECT_SERIALIZATION_FAILURE_FOR_TESTING = false;
    #endif
    SALIX_API std::filesystem::path g_project_root_path;
    // --- Pimpl struct definition ---
    struct ProjectManager::Pimpl {
        std::unique_ptr<Project> active_project;
        InitContext context;
        std::string project_to_load;
        std::string runtime_export_filename;
        std::string editor_realm_target;
        std::string loaded_project_directory;
        std::filesystem::path last_editor_project_directory;
        project_navigation::Preferences navigation_preferences;
        project_navigation::WorkspacePreferences workspace_preferences;
        UserStoragePaths user_storage_paths;
    };

    // --- Constructor and Destructor ---
    ProjectManager::ProjectManager() : pimpl(std::make_unique<Pimpl>()) {}
    ProjectManager::ProjectManager(const UserStoragePaths& storage_paths) : ProjectManager() {
        pimpl->user_storage_paths = storage_paths;
        pimpl->last_editor_project_directory = pimpl->navigation_preferences.load(storage_paths.preferences_directory);
        pimpl->workspace_preferences.load(storage_paths.preferences_directory);
    }
    ProjectManager::~ProjectManager() = default;

    const UserStoragePaths& ProjectManager::user_storage_paths() const {
        return pimpl->user_storage_paths;
    }


    // --- Lifecycle Methods ---
    void ProjectManager::initialize(const InitContext& new_context) {
        pimpl->context = new_context;
        std::cout << "ProjectManager Initialized." << std::endl;
       
    }

    const std::string ProjectManager::get_project_to_load() const {
        return pimpl->project_to_load;
    }

    void ProjectManager::set_project_to_load(const std::string full_project_file_path) {
        pimpl->project_to_load = full_project_file_path;
        pimpl->runtime_export_filename.clear();
        pimpl->editor_realm_target.clear();
    }

    const std::string ProjectManager::get_loaded_project_directory() const {
        return pimpl->loaded_project_directory;
    }

    void ProjectManager::set_loaded_project_directory(const std::string loaded_project_directory) {
        pimpl->loaded_project_directory = loaded_project_directory;
    }

    void ProjectManager::remember_editor_project_directory(const std::string& directory) {
        try {
            const std::filesystem::path path(directory);
            if (project_navigation::picker_directory(path)==".") return;
            pimpl->last_editor_project_directory=path;
            // Failure must not undo validated project selection or the session hint.
            pimpl->navigation_preferences.remember(path);
        } catch (const std::exception& e) {
            std::cerr << "[Project Navigation] Session hint unavailable: " << e.what() << '\n';
        }
    }

    std::string ProjectManager::editor_project_browse_directory() const {
        return project_navigation::picker_directory(pimpl->last_editor_project_directory);
    }

    std::string ProjectManager::prepare_default_project_browse_directory() const {
        return project_navigation::prepare_projects_directory(pimpl->user_storage_paths.projects_directory);
    }

    bool ProjectManager::project_navigation_persistence_enabled() const {
        return pimpl->navigation_preferences.is_enabled();
    }
    bool ProjectManager::project_navigation_persistence_available() const {
        return pimpl->navigation_preferences.is_available();
    }
    std::string ProjectManager::project_navigation_diagnostic() const {
        if (pimpl->user_storage_paths.preferences_directory.empty())
            return "Preferences storage is unavailable or disabled for this host.";
        return pimpl->navigation_preferences.diagnostic();
    }
    bool ProjectManager::set_project_navigation_persistence(bool enabled) {
        return pimpl->navigation_preferences.set_enabled(enabled,pimpl->last_editor_project_directory);
    }
    bool ProjectManager::workspace_persistence_enabled() const {
        return pimpl->workspace_preferences.is_enabled();
    }
    bool ProjectManager::workspace_persistence_available() const {
        return pimpl->workspace_preferences.is_available();
    }
    std::string ProjectManager::workspace_persistence_diagnostic() const {
        if (pimpl->user_storage_paths.preferences_directory.empty())
            return "Preferences storage is unavailable or disabled for this host.";
        return pimpl->workspace_preferences.diagnostic();
    }
    bool ProjectManager::set_workspace_persistence(bool enabled) {
        return pimpl->workspace_preferences.set_enabled(enabled);
    }
    bool ProjectManager::prepare_preferences_folder(std::string& error) const {
        return project_navigation::prepare_preferences_directory(pimpl->user_storage_paths.preferences_directory,error);
    }
    bool ProjectManager::open_preferences_folder(std::string& error) const {
        return project_navigation::open_preferences_directory(pimpl->user_storage_paths.preferences_directory,error);
    }

    void ProjectManager::shutdown() {
        if (pimpl->active_project) {
            pimpl->active_project->shutdown();
            pimpl->active_project.reset();
        }
        std::cout << "ProjectManager Shutdown." << std::endl;
    }

    void ProjectManager::update(float delta_time) {
        if(pimpl->active_project){
            pimpl->active_project->update(delta_time);
        }
    }

    void ProjectManager::render(IRenderer* renderer) {
        if (pimpl->active_project) {
            pimpl->active_project->render(renderer);
        }
    }

    // --- CREATE NEW PROJECT (The simpler text-based one - Keeping for reference if needed) ---
    // This method is not using Cereal. It creates a simple text file.
    bool ProjectManager::create_new_project(const std::string& project_path, const std::string& project_name) {
        std::filesystem::path root_path(project_path);
        
        std::filesystem::path project_root = root_path / project_name;
        

        std::cout << "ProjectManager: Creating new project at '" << project_root.string() << "'" << std::endl;

        if (!FileManager::create_directories((project_root / "Assets" / "Realms").string())) return false;
        if (!FileManager::create_directories((project_root / "Assets" / "Scripts").string())) return false;
        if (!FileManager::create_directories((project_root / "Assets" / "Images").string())) return false;
        if (!FileManager::create_directories((project_root / "Assets" / "Audio").string())) return false;
        if (!FileManager::create_directories((project_root / "Assets" / "Models").string())) return false;

        std::filesystem::path project_file_path = project_root / (project_name + ".salixproj");

        if (FileManager::path_exists(project_file_path.string())){
             std::cout << "ProjectManager: Project file already exists." << std::endl;
        }
        else {
            std::ofstream project_file(project_file_path);
            if (!project_file.is_open()) {
                std::cerr << "ProjectManager Error: Could not create project file at '" << project_file_path.string() << "'" << std::endl;
                return false;
            }
            project_file << "// Salix Game Studio Project File\n";
            project_file << "ProjectName: " << project_name << "\n";
            project_file << "StartingRealm: MainLevel\n";
            project_file.close();
        }

        std::cout << "ProjectManager: Successfully created new project '" << project_name << "'." << std::endl;
        return true;
    }

    // --- DEVELOPMENT-ONLY METHODS ---

    #ifdef SALIX_TESTS_ENABLED
    void ProjectManager::set_force_serialization_failure_for_testing(bool enabled) {
        G_FORCE_PROJECT_SERIALIZATION_FAILURE_FOR_TESTING = enabled;
    }
    #endif

    bool ProjectManager::create_new_external_project(const std::string& project_path, const std::string& project_name) {
        return create_new_external_project_impl(project_path,project_name,nullptr);
    }

    bool ProjectManager::create_new_external_project(const std::string& project_path,const std::string& project_name,
        const ProjectRenderingSettings& settings) {
        if (!settings.is_valid()) return false;
        return create_new_external_project_impl(project_path,project_name,&settings);
    }

    bool ProjectManager::create_new_external_project_impl(const std::string& project_path,const std::string& project_name,
        const ProjectRenderingSettings* settings) {
        // --- 1. Construct all paths ---
        std::filesystem::path root_path(project_path);
        std::filesystem::path project_root = root_path / project_name;
        std::filesystem::path dest_assets_dir = project_root / "Assets";
        std::filesystem::path dest_scripts_dir = dest_assets_dir / "Scripts";
        std::filesystem::path dest_realms_dir = dest_assets_dir / "Realms";
        std::filesystem::path dest_images_dir = dest_assets_dir / "Images";
        std::filesystem::path dest_audio_dir = dest_assets_dir / "Audio";
        std::filesystem::path dest_models_dir = dest_assets_dir / "Models";
        g_project_root_path = project_root;

        if ( FileManager::path_exists( project_root.string() ) ) {
            std::cout << "ProjectManager: Project '" << project_name << "' already exists. No action taken." << std::endl;
            return true;
        }

        std::cout << "ProjectManager: Creating new project '" << project_name << "' at '" << project_path << "'" << std::endl;

        // --- 2. Create Destination Directory Structure ---
        if (!FileManager::create_directories(dest_realms_dir.string())) return false;
        if (!FileManager::create_directories((dest_scripts_dir).string())) return false;
        if (!FileManager::create_directories(dest_images_dir.string())) return false;
        if (!FileManager::create_directories(dest_audio_dir.string())) return false;
        if (!FileManager::create_directories(dest_models_dir.string())) return false;

        // --- 3. Generate the Project File (.salixproj) from Template using Cereal ---
        std::cout << "ProjectManager: Generating project file using Cereal..." << std::endl;

        std::filesystem::path project_config_template_src = "src/Salix/resources/templates/default/project.json";

        Salix::ProjectConfig project_config;

        // --- START DEBUG & PARSING CODE ---
        // This block now contains all logic for reading the template file and parsing it.

        // Print the absolute path the program is trying to open
        std::cout << "DEBUG: Attempting to open project template from absolute path: "
                  << std::filesystem::absolute(project_config_template_src).string() << std::endl;
        // Print the current working directory - this is key to find out where all our file operations are starting from.
        std::cout << "DEBUG: Current Working Directory is: '" << std::filesystem::current_path() 
                  << "'." << std::endl;

        // Check file size (debug)
        if (FileManager::is_regular_file_and_exists(project_config_template_src.string())) {
            std::cout << "DEBUG: File size: " << FileManager::get_file_size(project_config_template_src.string()) << " bytes" << std::endl;
        } else {
            std::cout << "DEBUG: File does not exist or is not a regular file." << std::endl;
        }

        // Read the entire file content into a string buffer using FileManager utility
        std::string file_content_buffer = FileManager::read_file_content(project_config_template_src.string());

        // DEBUG: Hex dump of the content read (useful for invisible characters)
        std::cout << FileManager::generate_hex_dump(project_config_template_src.string());

        
        // Create a stringstream from the buffer.
        std::stringstream ss(file_content_buffer);

        // --- Cereal Deserialization: Parse from the stringstream ---
        bool template_deserialized = false;
        try {
            cereal::JSONInputArchive archive(ss); // Archive parses from stringstream 'ss'
            std::cout << "DEBUG: Buffer content:\n" << file_content_buffer << std::endl;
            archive (
                cereal::make_nvp("project_data", project_config.project_data),
                cereal::make_nvp("build_settings", project_config.build_settings)
            );
            read_optional_project_rendering_settings(archive,project_config.rendering_settings);
            if (settings) project_config.rendering_settings=*settings;
            template_deserialized = true;

        } catch (const cereal::Exception& e) {
            std::cerr << "ProjectManager: Error: Failed to deserialize project configuration template: " <<
            e.what() << std::endl;
        }

        if (!template_deserialized) {
            return false;
        }
        // --- END DEBUG & PARSING CODE ---
        
        // --- Modify the ProjectConfig object in C++ memory (rest of your original code) ---
        std::string project_file_name = project_name + ".salixproj";
        project_config.project_data.project_path = std::filesystem::absolute(project_root).string();
        project_config.project_data.project_file_name = project_file_name;
        project_config.project_data.project_name = project_name;

        // This line is redundant and can be removed
        // project_config.build_settings.engine_version = project_config.build_settings.engine_version; 
        project_config.build_settings.game_dll_name = project_name + ".dll";

        bool default_realm_exists_in_config = false;
        for (const auto& realm_info: project_config.project_data.realms) {
            if (realm_info.name == "Default") {
                default_realm_exists_in_config = true;
                break;
            }
        }
        if (!default_realm_exists_in_config) {
            project_config.project_data.realms.emplace_back("Default", "Assets/Realms/Default.realm");
        }
        project_config.project_data.starting_realm = "Default";

        std::filesystem::path project_file_dest = project_root / project_file_name;
        std::ofstream new_project_file_os(project_file_dest);
        if ( !new_project_file_os.is_open() ) {
            std::cerr << "ProjectManager Error: Could not create new project file at '" << project_file_dest.string() << "'" << std::endl;
            return false;
        }
      
        bool project_serialized = false;
        try {
            #ifdef SALIX_TESTS_ENABLED
            if (G_FORCE_PROJECT_SERIALIZATION_FAILURE_FOR_TESTING) {
                throw cereal::Exception("Batch9178 forced project serialization failure");
            }
            #endif
            cereal::JSONOutputArchive archive(new_project_file_os);
            archive(project_config);
            project_serialized = true;
        } catch (const cereal::Exception& e) {
            std::cerr << "ProjectManager: Error: Failed to serialize project config: " << e.what() << std::endl;
            new_project_file_os.close();
        }

        if (!project_serialized) {
            return false;
        }
        new_project_file_os.close();

        // --- 4. Copying default asset templates (unchanged) ---
        std::cout << "ProjectManager: Copying default asset templates..." << std::endl;

        std::filesystem::path realm_template_src = "src/Salix/resources/templates/default/Assets/Realms/Default.realm";
        //std::filesystem::path realm_manifest_template_src = "src/Salix/resources/templates/default/Assets/Realms/Default.realm.manifest";
        std::filesystem::path sprite_template_src = "src/Salix/resources/templates/default/Assets/Images/sprites/test.png";
        
        std::filesystem::path realm_template_dest = dest_realms_dir / "Default.realm";
        //std::filesystem::path realm_manifest_dest = dest_realms_dir / "Default.realm.manifest";
        std::filesystem::path sprite_template_dest = dest_images_dir / "test.png";

        if ( !FileManager::copy_file(realm_template_src.string(), realm_template_dest.string() ) ){
            std::cerr << "ProjectManager Error: Failed to copy default realm template." << std::endl;
            return false;
        }
        
        // The manifest file might play a part at a later implementation but it's not required for now.
        /* if ( !FileManager::copy_file(realm_manifest_template_src.string(), realm_manifest_dest.string()) ) {
            std::cerr << "ProjectManager Error: Failed to copy default realm manifest template." << std::endl;
            return false;
        }
        */

        if (!FileManager::copy_file(sprite_template_src.string(), sprite_template_dest.string())) {
            std::cerr << "ProjectManager Error: Failed to copy default sprite template." << std::endl;
            return false;
        }
        
        std::cout << "ProjectManager: Successfully created new project '" << project_name << "'." << std::endl;
        return true;
    }


    bool ProjectManager::create_new_internal_project(const std::string& project_name) {
        // This is the wrapper that calls the external version with our fixed sandbox path.
        const std::filesystem::path internal_path = "src/Sandbox";
        return create_new_external_project(internal_path.string(), project_name);
    }
    // --- END OF DEVELOPER-ONLY METHODS ---


    bool ProjectManager::load_project(const std::string& project_file_path) {
        if (!FileManager::path_exists(project_file_path)) {
            std::cerr << "ProjectManager Error: Failed to load '" << project_file_path << "'. Path does not exist." << std::endl;
            return false;
        }

        std::cout << "ProjectManager: Loading project from '" << project_file_path << "'..." << std::endl;

        Salix::ProjectConfig loaded_config; // Object to hold deserialized project data

        // --- Cereal Deserialization of ProjectConfig ---
        std::ifstream project_file_is(project_file_path);
        if (!project_file_is.is_open()) {
            std::cerr << "ProjectManager Error: Could not open project file '" << project_file_path << "' for reading." << std::endl;
            return false;
        }

        bool project_deserialized = false;
        try {
            cereal::JSONInputArchive archive(project_file_is);
            archive(loaded_config); // Load the entire project config
            project_deserialized = true;
        } catch (const cereal::Exception& e) {
            std::cerr << "ProjectManager Error: Failed to deserialize project config from '" << project_file_path << "': " << e.what() << std::endl;
            project_file_is.close();
        }

        if (!project_deserialized) {
            return false;
        }
        project_file_is.close(); // Close the file stream after deserialization

        if (pimpl->active_project) {
            pimpl->active_project->shutdown(); // Shutdown current project if any
        }

        // --- Use the loaded_config to create and initialize the Project ---
        // The Project constructor that takes name and root_path is ideal here.
        pimpl->active_project = std::make_unique<Project>(
            loaded_config.project_data.project_name,
            loaded_config.project_data.project_path
        );

        // Now, populate the Project with loaded realm paths and starting realm info
        // Your Project::add_realm_path method signature is `const std::string& path_to_realm_file`.
        // If you later change it to accept name, you'd modify this line accordingly.
        for (const auto& realm_info : loaded_config.project_data.realms) {
            pimpl->active_project->add_realm_path(realm_info.name, realm_info.path);
        }
        pimpl->active_project->set_starting_realm(loaded_config.project_data.starting_realm);
        pimpl->active_project->set_rendering_settings(loaded_config.rendering_settings);


        // --- KICK OFF THE CHAIN OF COMMAND ---
        if (pimpl->active_project) {
            // The Project will now initialize itself, which includes creating the RealmManager
            // and telling it to load the starting realm.
            pimpl->active_project->initialize(pimpl->context); // Pass the asset manager
        }
        std::cout << "ProjectManager: Successfully loaded project '" << loaded_config.project_data.project_name << "'." << std::endl;
        return true;
    }

    Project* ProjectManager::load_project_from_file(const std::string& project_file_path) {
        if (!FileManager::path_exists(project_file_path)) {
            std::cerr << "ProjectManager Error: Failed to load '" << project_file_path << "'. Path does not exist." << std::endl;
            return nullptr;
        }

        std::cout << "ProjectManager: Loading project from '" << project_file_path << "'..." << std::endl;

        Salix::ProjectConfig loaded_config; // Object to hold deserialized project data

        // --- Cereal Deserialization of ProjectConfig ---
        std::ifstream project_file_is(project_file_path);
        if (!project_file_is.is_open()) {
            std::cerr << "ProjectManager Error: Could not open project file '" << project_file_path << "' for reading." << std::endl;
            return nullptr;
        }

        bool project_deserialized = false;
        try {
            cereal::JSONInputArchive archive(project_file_is);
            archive(loaded_config); // Load the entire project config
            project_deserialized = true;
        } catch (const cereal::Exception& e) {
            std::cerr << "ProjectManager Error: Failed to deserialize project config from '" << project_file_path << "': " << e.what() << std::endl;
            project_file_is.close();
        }

        if (!project_deserialized) {
            return nullptr;
        }
        project_file_is.close(); // Close the file stream after deserialization

        return activate_loaded_config(loaded_config);
    }

    namespace {
    bool prepare_runtime_config(const std::string& project_file_path,
        const std::string& export_filename, ProjectConfig& config, std::string& error) {
        namespace fs=std::filesystem;
        namespace rj=CEREAL_RAPIDJSON_NAMESPACE;
        if (!read_project_descriptor(project_file_path,config,error)) {
            error="Failed to deserialize project config from '"+project_file_path+"': "+error;
            return false;
        }

        auto& data=config.project_data;
        if (!export_filename.empty()) {
            try {
                if (!fs::path(project_file_path).is_absolute() ||
                    config.rendering_settings.intent!=ProjectRenderingIntent::Planar2D)
                    throw std::runtime_error("runtime export requires an absolute descriptor and explicit Planar2D");
                // Match the create-only Editor filename subset, not a path or ADS.
                const auto alnum=[](unsigned char ch) {
                    return (ch>='A' && ch<='Z') || (ch>='a' && ch<='z') || (ch>='0' && ch<='9');
                };
                if (!alnum(export_filename.front()) || export_filename.back()=='.' ||
                    export_filename.back()==' ')
                    throw std::runtime_error("invalid runtime export filename");
                for (unsigned char ch:export_filename)
                    if (!alnum(ch) && ch!='_' && ch!='-' && ch!='.' && ch!=' ')
                        throw std::runtime_error("invalid runtime export filename");
                auto stem=export_filename.substr(0,export_filename.find('.'));
                while (!stem.empty() && stem.back()==' ') stem.pop_back();
                for (auto& ch:stem) if (ch>='a' && ch<='z') ch-='a'-'A';
                if (stem=="CON" || stem=="PRN" || stem=="AUX" || stem=="NUL" ||
                    (stem.size()==4 && (stem.substr(0,3)=="COM" || stem.substr(0,3)=="LPT") &&
                     stem[3]>='0' && stem[3]<='9'))
                    throw std::runtime_error("invalid runtime export filename");
                const auto root=fs::canonical(fs::path(data.project_path));
                const auto relative=fs::path("Assets")/"Realms"/export_filename;
                const auto expected=root/relative;
                // Reject aliases/reparse redirects outside the exact expected
                // canonical path. Cooperative filesystem, not hostile race defense.
                if (fs::canonical(expected)!=expected || !fs::is_regular_file(expected))
                    throw std::runtime_error("runtime export must be a regular file in project Assets/Realms");
                // This configuration exists only for this runtime session. Do
                // not repurpose the authored Realm identity or save a descriptor.
                data.realms={RealmInfo{"Runtime Export",relative.generic_string()}};
                data.starting_realm="Runtime Export";
            } catch (const std::exception& ex) {
                error=ex.what();return false;
            }
        }
        // Project still derives a DLL basename from its name. Do not
        // widen that legacy policy to descriptor-selected native paths.
        if (data.project_name=="." || data.project_name==".." ||
            data.project_name.find_first_of("/\\:<>|\"?*")!=std::string::npos) {
            error="Invalid runtime project name for legacy DLL basename.";
            return false;
        }
        for (unsigned char ch:data.project_name) {
            if (ch<32 || ch==127) {
                error="Invalid control character in runtime project name.";
            return false;
            }
        }

        fs::path starting_file;
        for (const auto& realm:data.realms) {
            if (realm.name==data.starting_realm) {
                starting_file=(fs::path(data.project_path)/realm.path).lexically_normal();
                break;
            }
        }

        // Preflight the existing runtime document format before Project
        // initialization can load native code. Do not deserialize Entities
        // twice or perform their lifecycle here. Actual Cereal loading and
        // on_load remain in GameState; this is not a native trust boundary.
        std::error_code ec;
        if (starting_file.empty() || !fs::is_regular_file(starting_file,ec)) {
            error="Could not load starting realm: missing regular file.";
            return false;
        }
        if (is_native_realm_file(starting_file)) {
            error="Native authored Realm is not a runtime archive; export to runtime JSON first.";
            return false;
        }
        std::ifstream realm(starting_file,std::ios::binary);
        if (!realm.is_open()) {
            error="Could not load starting realm: cannot open file.";
            return false;
        }
        rj::IStreamWrapper stream(realm);
        rj::Document doc;
        doc.ParseStream<rj::kParseFullPrecisionFlag|rj::kParseValidateEncodingFlag>(stream);
        if (realm.bad()) {
            error="Could not load starting realm: read error at '"+starting_file.generic_string()+"'.";
            return false;
        }
        if (doc.HasParseError()) {
            // Diagnose failed parses only. This prefix is a hint, not a
            // second format parser or permission to load binary archives.
            realm.clear();
            realm.seekg(0);
            std::string prefix(256,'\0');
            realm.read(prefix.data(),static_cast<std::streamsize>(prefix.size()));
            prefix.resize(static_cast<std::size_t>(realm.gcount()));
            bool binary_hint=false;
            for (unsigned char ch:prefix)
                if (ch<32 && ch!='\t' && ch!='\r' && ch!='\n') {
                    binary_hint=true;
                    break;
                }
            if (prefix.compare(0,3,"\xef\xbb\xbf")==0) prefix.erase(0,3);
            const auto first=prefix.find_first_not_of(" \t\r\n");
            const bool json_hint=first!=std::string::npos &&
                (prefix[first]=='{' || prefix[first]=='[');
            error="Could not load starting realm '"+starting_file.generic_string()+"': ";
            if (binary_hint)
                error+="Binary-like data; binary runtime Realm loading is not supported.";
            else if (json_hint)
                error+="Malformed or incomplete runtime JSON (parse offset "+
                    std::to_string(doc.GetErrorOffset())+"). Restore a valid runtime Realm or export from authored source.";
            else
                error+="Expected Cereal JSON runtime Realm; export authored YAML before running. Binary archives are not supported.";
            return false;
        }
        if (!doc.IsObject() || !doc.HasMember("value0") || !doc["value0"].IsObject()) {
            error="Could not load starting realm '"+starting_file.generic_string()+"': invalid runtime Realm document shape (expected Cereal JSON value0 object).";
            return false;
        }
        const auto& body=doc["value0"];
        if (!body.HasMember("name") || !body["name"].IsString() ||
            !body.HasMember("path") || !body["path"].IsString() ||
            !body.HasMember("entities") || !body["entities"].IsArray()) {
            error="Could not load starting realm '"+starting_file.generic_string()+"': invalid runtime Realm document shape (expected name, path and entities).";
            return false;
        }
        realm.close();
        error.clear();
        return true;
    }
    } // namespace

    bool ProjectManager::select_runtime_export(const std::string& absolute_descriptor,
        const std::string& filename, std::string& error) {
        if (filename.empty()) {error="runtime export filename required";return false;}
        ProjectConfig config;
        if (!prepare_runtime_config(absolute_descriptor,filename,config,error)) return false;
        auto descriptor=(std::filesystem::path(config.project_data.project_path)/
            config.project_data.project_file_name).generic_string();
        auto directory=config.project_data.project_path;
        auto pending=filename;
        pimpl->project_to_load.swap(descriptor);
        pimpl->loaded_project_directory.swap(directory);
        pimpl->runtime_export_filename.swap(pending);
        pimpl->editor_realm_target.clear();
        return true;
    }

    bool ProjectManager::select_runtime_project(const std::string& absolute_descriptor,
        std::string& error) {
        if (!std::filesystem::path(absolute_descriptor).is_absolute()) {
            error="runtime selection requires an absolute project descriptor";
            return false;
        }
        ProjectConfig config;
        if (!prepare_runtime_config(absolute_descriptor,{},config,error)) return false;
        auto descriptor=(std::filesystem::path(config.project_data.project_path)/
            config.project_data.project_file_name).generic_string();
        auto directory=std::filesystem::path(config.project_data.project_path).generic_string();
        pimpl->project_to_load.swap(descriptor);
        pimpl->loaded_project_directory.swap(directory);
        pimpl->runtime_export_filename.clear();
        pimpl->editor_realm_target.clear();
        return true;
    }

    bool ProjectManager::select_runtime_target(const std::string& absolute_target,
        const std::string& export_filename, std::string& error) {
        namespace fs=std::filesystem;
        try {
            const fs::path requested(absolute_target);
            if (!requested.is_absolute() || !requested.has_filename())
                throw std::runtime_error("Enter an absolute project or runtime Realm file path.");
            const auto selected=requested.lexically_normal();
            ProjectConfig config;
            std::string descriptor_error;
            // Content, not the suffix, determines whether this is an existing
            // supported JSON/YAML descriptor. Invalid descriptors must not
            // become arbitrary runtime paths.
            if (read_project_descriptor(selected,config,descriptor_error)) {
                return export_filename.empty()
                    ? select_runtime_project(selected.generic_string(),error)
                    : select_runtime_export(selected.generic_string(),export_filename,error);
            }
            const auto realms=selected.parent_path();
            const auto assets=realms.parent_path();
            if (realms.filename()!="Realms" || assets.filename()!="Assets")
                throw std::runtime_error("Expected a project descriptor or runtime Realm in project Assets/Realms: "+descriptor_error);

            const auto root=fs::canonical(assets.parent_path());
            const auto expected=root/"Assets"/"Realms"/selected.filename();
            if (fs::canonical(selected)!=expected || !fs::is_regular_file(expected))
                throw std::runtime_error("Runtime Realm must be a regular file at its canonical project Assets/Realms path.");
            const auto filename=selected.filename().string();
            if (!export_filename.empty() && export_filename!=filename)
                throw std::runtime_error("Selected Realm conflicts with the optional export filename. Clear it or select the descriptor.");

            // Only the immediate, structurally implied project root is
            // inspected. Do not choose between descriptors or follow aliases.
            fs::path descriptor;
            for (const auto& entry:fs::directory_iterator(root)) {
                auto extension=entry.path().extension().string();
                for (auto& ch:extension)
                    if (ch>='A' && ch<='Z') ch=static_cast<char>(ch-'A'+'a');
                if (extension!=".salixproj") continue;
                if (!descriptor.empty())
                    throw std::runtime_error("Multiple project descriptors. Select the intended descriptor and enter the export filename.");
                descriptor=entry.path();
            }
            if (descriptor.empty())
                throw std::runtime_error("No project descriptor in the runtime Realm's project root. Select a descriptor and enter the export filename.");
            if (fs::canonical(descriptor)!=descriptor || !fs::is_regular_file(descriptor))
                throw std::runtime_error("Project descriptor must be a regular file in the project root.");
            // Reuse explicit export validation (including canonical path,
            // Planar2D, safe filename and runtime envelope) and one-shot
            // selection. No implicit authored conversion or native loading.
            return select_runtime_export(descriptor.generic_string(),filename,error);
        } catch (const std::exception& ex) {
            error=ex.what();
            return false;
        }
    }

    bool ProjectManager::select_editor_realm_target(const std::string& absolute_target,
        std::string& error) {
        try {
            std::filesystem::path descriptor,realm;
            if(!resolve_editor_realm_target(absolute_target,descriptor,realm,error)) return false;
            auto selected=descriptor.string();
            auto directory=descriptor.parent_path().string();
            auto pending=realm.string();
            pimpl->project_to_load.swap(selected);
            pimpl->loaded_project_directory.swap(directory);
            pimpl->editor_realm_target.swap(pending);
            pimpl->runtime_export_filename.clear();
            error.clear();
            return true;
        } catch(const std::exception& e) {
            error=e.what();return false;
        }
    }

    std::string ProjectManager::consume_editor_realm_target() {
        std::string target;
        target.swap(pimpl->editor_realm_target);
        return target;
    }

    std::string ProjectManager::consume_runtime_export_filename() {
        std::string filename;
        filename.swap(pimpl->runtime_export_filename);
        return filename;
    }

    Project* ProjectManager::load_runtime_project_from_file(const std::string& project_file_path) {
        return load_runtime_project_from_file(project_file_path,{});
    }

    Project* ProjectManager::load_runtime_project_from_file(const std::string& project_file_path,
        const std::string& export_filename) {
        ProjectConfig config;
        std::string error;
        if (!prepare_runtime_config(project_file_path,export_filename,config,error)) {
            std::cerr<<"ProjectManager Error: "<<error<<'\n';
            return nullptr;
        }
        return activate_loaded_config(config);
    }

    Project* ProjectManager::activate_loaded_config(const ProjectConfig& loaded_config) {
        if (pimpl->active_project) {
            pimpl->active_project->shutdown(); // Shutdown current project if any
        }

        // --- Use the loaded_config to create and initialize the Project ---
        // The Project constructor that takes name and root_path is ideal here.
        pimpl->active_project = std::make_unique<Project>(
            loaded_config.project_data.project_name,
            loaded_config.project_data.project_path
        );

        // Now, populate the Project with loaded realm paths and starting realm info
        // Your Project::add_realm_path method signature is `const std::string& path_to_realm_file`.
        // If you later change it to accept name, you'd modify this line accordingly.
        for (const auto& realm_info : loaded_config.project_data.realms) {
            pimpl->active_project->add_realm_path(realm_info.name, realm_info.path);
        }
        pimpl->active_project->set_starting_realm(loaded_config.project_data.starting_realm);
        pimpl->active_project->set_rendering_settings(loaded_config.rendering_settings);


        // --- KICK OFF THE CHAIN OF COMMAND ---
        if (pimpl->active_project) {
            // The Project will now initialize itself, which includes creating the RealmManager
            // and telling it to load the starting realm.
            std::cout << "ProjectManager::load_project_from_file - active_project set to '" <<
                pimpl->active_project->get_name() << "'..." << std::endl;
            pimpl->active_project->initialize(pimpl->context); // Pass the asset manager
        }
        std::cout << "ProjectManager: Successfully loaded project '" << loaded_config.project_data.project_name << "'." << std::endl;
        return get_active_project();
    }


    Project* ProjectManager::get_active_project(){
        if (pimpl->active_project) {
            return pimpl->active_project.get();
        }
        return nullptr;
    }

    void ProjectManager::set_active_project(const std::string& /*project_name*/) {
        // This method still needs to be fully implemented if you use it.
        // It would likely involve loading a project similarly to load_project.
        pimpl->active_project = std::make_unique<Project>(); // placeholder for now.
    }
} // namespace Salix