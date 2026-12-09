#include <Salix/management/UserStoragePaths.h>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <objbase.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <memory>
#include <sstream>

namespace Salix {
    namespace {
        namespace fs = std::filesystem;

        bool usable_root(const fs::path& root) {
            return root.is_absolute() &&
                root.native().find(fs::path::value_type(0)) == fs::path::string_type::npos;
        }

        struct ComApartment {
            const HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
            ~ComApartment() {
                // S_OK and S_FALSE both require balancing; a pre-existing MTA
                // (RPC_E_CHANGED_MODE) remains owned by its original caller.
                if (SUCCEEDED(result)) CoUninitialize();
            }
            bool ready() const {
                return SUCCEEDED(result) || result == RPC_E_CHANGED_MODE;
            }
        };

        struct TaskMemoryDeleter {
            void operator()(wchar_t* value) const noexcept { CoTaskMemFree(value); }
        };

        std::string failure(const char* operation, HRESULT result) {
            std::ostringstream out;
            out << operation << " failed (HRESULT 0x" << std::hex
                << static_cast<unsigned long>(result) << ')';
            return out.str();
        }

        fs::path current_folder(REFKNOWNFOLDERID id, std::string& error) {
            PWSTR raw = nullptr;
            const HRESULT result = SHGetKnownFolderPath(id, KF_FLAG_DEFAULT, nullptr, &raw);
            const std::unique_ptr<wchar_t, TaskMemoryDeleter> owned(raw);
            if (FAILED(result)) {
                error = failure("SHGetKnownFolderPath", result);
                return {};
            }
            if (!owned || !usable_root(fs::path(owned.get()))) {
                error = "Windows returned an empty or non-absolute Known Folder path";
                return {};
            }
            return fs::path(owned.get());
        }
    }

    UserStoragePaths derive_user_storage_paths(const std::filesystem::path& documents,
                                               const std::filesystem::path& local_app_data) {
        UserStoragePaths paths;
        if (usable_root(documents)) {
            const auto root = documents / L"Salix Game Studio";
            paths.preferences_directory = root / L"Preferences";
            paths.projects_directory = root / L"Projects";
        }
        if (usable_root(local_app_data))
            paths.cache_directory = local_app_data / L"SalixGameStudio" / L"Cache";
        return paths;
    }

    UserStoragePathResolution resolve_user_storage_paths() {
        UserStoragePathResolution resolved;
        const ComApartment apartment;
        if (!apartment.ready()) {
            resolved.documents_error = failure("CoInitializeEx", apartment.result);
            resolved.local_app_data_error = resolved.documents_error;
            return resolved;
        }
        const auto documents = current_folder(FOLDERID_Documents, resolved.documents_error);
        const auto local_app_data = current_folder(FOLDERID_LocalAppData, resolved.local_app_data_error);
        resolved.paths = derive_user_storage_paths(documents, local_app_data);
        return resolved;
    }
}
