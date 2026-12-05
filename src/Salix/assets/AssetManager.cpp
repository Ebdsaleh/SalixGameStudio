// Salix/assets/AssetManager.cpp

#include <Salix/assets/AssetManager.h>
#include <Salix/rendering/IRenderer.h>
#include <Salix/rendering/ITexture.h>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <system_error>

namespace Salix {
    extern std::filesystem::path g_project_root_path;

    // Define the implementation struct here, inside the .cpp file.
    struct AssetManager::Pimpl {
        IRenderer* renderer;
        std::filesystem::path isolated_root;
        std::map<std::string, std::unique_ptr<ITexture>> texture_cache;
    };

    AssetManager::AssetManager() : pimpl(std::make_unique<Pimpl>()) {
        pimpl->renderer = nullptr;
    }

    AssetManager::AssetManager(const std::filesystem::path& absolute_project_root)
        : AssetManager() {
        if (!absolute_project_root.is_absolute())
            throw std::invalid_argument("absolute project root required");
        auto root = std::filesystem::canonical(absolute_project_root);
        if (!std::filesystem::is_directory(root))
            throw std::invalid_argument("project root must be a directory");
        pimpl->isolated_root = std::move(root);
    }

    AssetManager::~AssetManager() = default;

    void AssetManager::initialize(IRenderer* renderer_ptr) {
        pimpl->renderer = renderer_ptr;
    }

    void AssetManager::shutdown() {
        pimpl->texture_cache.clear();
    }

    ITexture* AssetManager::get_texture(const std::string& file_path) {
        std::string relative_path = file_path;
        // 1. Combine the project root with the relative path to get the true absolute path.
        std::filesystem::path absolute_path;
        if (pimpl->isolated_root.empty()) {
            absolute_path = Salix::g_project_root_path / relative_path;
        } else {
            // Re-resolve on every request, including cache hits. This mode
            // does not change the legacy root and is not a filesystem sandbox.
            std::error_code ec;
            absolute_path = std::filesystem::canonical(pimpl->isolated_root / relative_path, ec);
            if (ec || !std::filesystem::is_regular_file(absolute_path, ec) || ec)
                return nullptr;
            auto actual = absolute_path.begin();
            for (auto expected = pimpl->isolated_root.begin();
                expected != pimpl->isolated_root.end(); ++expected, ++actual)
                if (actual == absolute_path.end() || *actual != *expected)
                    return nullptr;
            if (actual == absolute_path.end() || *actual != "Assets")
                return nullptr;
        }
        std::string absolute_path_str = absolute_path.lexically_normal().string();

        // 2. Use the FULL, ABSOLUTE path as the key for your cache. This is more robust.
        auto cache_iterator = pimpl->texture_cache.find(absolute_path_str);
        if (cache_iterator != pimpl->texture_cache.end()) {
            return cache_iterator->second.get();
        }

        if (!pimpl->renderer) {
            return nullptr;
        }

        // 3. Ask the renderer to load from the ABSOLUTE path.
        ITexture* new_texture = pimpl->renderer->load_texture(absolute_path_str.c_str());

        if (new_texture) {
            // 4. Cache the new texture using its absolute path.
            pimpl->texture_cache[absolute_path_str] = std::unique_ptr<ITexture>(new_texture);
            return new_texture;
        }
        return nullptr;
    }
} // namespace Salix