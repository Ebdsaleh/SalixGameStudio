// Salix/assets/AssetManager.h
#pragma once

#include <Salix/core/Core.h>
#include <string>
#include <memory>
#include <map>

namespace Salix {

    // Forward declarations
    class IRenderer;
    class ITexture;

    class SALIX_API AssetManager {
        public:
            AssetManager();
            // Opt-in isolated cache rooted at an existing absolute project directory.
            // Only existing regular files canonically below its Assets directory
            // are accepted. Default construction retains legacy global-root behavior.
            explicit AssetManager(const std::filesystem::path& absolute_project_root);
            ~AssetManager();

            // The asset manager needs a renderer to create textures with.
            void initialize(IRenderer* renderer_ptr);
            void shutdown();

            // The main function to load a texture, this will call the IRenderer load_texture method.
            ITexture* get_texture(const std::string& file_path);

        private:
            struct Pimpl;
            std::unique_ptr<Pimpl> pimpl;
            
    };
} // namespace Salix