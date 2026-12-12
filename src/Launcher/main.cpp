// =================================================================================
// Filename:    src/Launcher/main.cpp
// Author:      SalixGameStudio
// Description: The main entry point for the Salix Game Engine application.
// =================================================================================

// We only need to include the headers for the components we directly interact with here.
#include <Salix/core/Core.h>
#include <Salix/core/InitEnums.h>
#include <Salix/core/Engine.h>
#include <Salix/window/IWindow.h>     // For WindowConfig
#include <Salix/rendering/IRenderer.h> // For RendererType
#include <Salix/core/ITimer.h>         // For TimerType
#include <Salix/core/InitContext.h>
#include <Salix/states/IAppState.h>
#include <Salix/core/ApplicationConfig.h>
#include <Salix/management/SettingsManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <Salix/management/ProjectDescriptor.h>
#include <iostream>
#include <memory>
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#include <cstdlib>

// Command line argument helper for use later, not now.
std::string get_arg_value(const std::vector<std::string>& args, const std::string& key) {
    for (size_t i = 0; i < args.size(); ++i) {
        if (args[i] == key && (i + 1) < args.size()) {
            return args[i+1];
        }
    }
    return "";
}

// The main entry point for the application.
// We add (void) to argc and argv to tell the compiler we are intentionally not using them,
// which silences the C4100 warning.
int main(int argc, char* argv[]) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::string initial_editor_target,error;
    if(!Salix::parse_external_realm_arguments(args,initial_editor_target,error)) {
        std::cerr<<error<<'\n';return 1;
    }
    std::cout << "SalixGameStudio.exe" << std::endl;
 
    // Enable memory leak checks at shutdown
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    
    
    // 1. Create the configuration for our application.
     // 1. Create the settings manager and config object.
    Salix::SettingsManager settings_manager;
    Salix::ApplicationConfig config;
    /*
    config.window_config.title = "Salix Game Studio v0.1";
    config.window_config.width = 1280; 
    config.window_config.height = 720;
    config.gui_type = Salix::GuiType::ImGui;
    config.initial_state = Salix::AppStateType::Launch;
    config.renderer_type = Salix::RendererType::SDL;
    config.timer_type = Salix::TimerType::SDL;
    config.target_fps = 60;
    */

    // 2. Load settings from the file.
    // The manager will populate the 'config' object.
    if (!settings_manager.load_settings("config.yaml", config)) {
        std::cerr << "Fatal Error: Could not load configuration file. Exiting." << std::endl;
        return 1; // Exit if config can't be loaded
    }

    // 3. Create and initialize the engine with the loaded config.
    Salix::UserStoragePaths storage_paths;
    if (config.initial_state == Salix::AppStateType::Launch ||
        config.initial_state == Salix::AppStateType::Editor) {
        const auto resolved = Salix::resolve_user_storage_paths();
        storage_paths = resolved.paths;
        if (!resolved.documents_error.empty())
            std::cerr << "[User Storage] Documents unavailable: " << resolved.documents_error << '\n';
        else {
            std::cout << "[User Storage] Preferences: " << storage_paths.preferences_directory.u8string() << '\n';
            std::cout << "[User Storage] Projects: " << storage_paths.projects_directory.u8string() << '\n';
        }
        if (!resolved.local_app_data_error.empty())
            std::cerr << "[User Storage] LocalAppData unavailable: " << resolved.local_app_data_error << '\n';
        else
            std::cout << "[User Storage] Cache: " << storage_paths.cache_directory.u8string() << '\n';
    }
    auto engine = std::make_unique<Salix::Engine>(storage_paths); 
    const bool initialized=engine->initialize(config,initial_editor_target);
    if (initialized) {
        engine->run();
    } else {
        std::cerr << "Fatal Error: Engine failed to initialize." << std::endl;
    }

    std::cout << "Engine is shutting down." << std::endl;
    engine->shutdown();
    _CrtDumpMemoryLeaks();
    return initialized?0:1;
}