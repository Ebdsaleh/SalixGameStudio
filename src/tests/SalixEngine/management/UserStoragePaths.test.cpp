// QA-006: Derivation of UserStoragePaths is pure value composition, separate from Windows Known Folder resolution and filesystem writes.
// Cri078b1aTempRoot owns only an empty temporary root; its destructor removes only that directory and never follows or wipes a user's redirected Documents or LocalAppData.
// The host must inject resolved roots explicitly. An absent/invalid path disables only its own policy channel, never silently falls back to CWD.
#include <doctest.h>
#include <Salix/management/UserStoragePaths.h>
#include <Salix/management/ProjectManager.h>
#include <chrono>
#include <filesystem>

namespace {
    namespace fs = std::filesystem;
    struct Cri078b1aTempRoot {
        fs::path root;
        Cri078b1aTempRoot() {
            const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
            const auto temp = fs::temp_directory_path();
            for (unsigned i = 0; i < 32; ++i) {
                auto candidate = temp / ("Salix CRI078b1a " + std::to_string(nonce) + "-" + std::to_string(i));
                if (fs::create_directory(candidate)) {
                    root = candidate;
                    break;
                }
            }
            REQUIRE_FALSE(root.empty());
        }
        ~Cri078b1aTempRoot() {
            if (!root.empty()) {
                std::error_code ec;
                fs::remove(root, ec); // only the empty directory this fixture owns
            }
        }
    };
}

TEST_SUITE("CRI078b1a_StoragePaths") {
    // QA-006 teaching: Compose redirected Documents into Preferences/Projects and LocalAppData into Cache independently, without creating either directory or changing CWD.
    TEST_CASE("Redirected Documents and LocalAppData derive separate roots without writing") {
        Cri078b1aTempRoot fixture;
        const auto cwd = fs::current_path();
        const auto docs = fixture.root / L"OneDrive - Studio" / L"Documents";
        const auto local = fixture.root / L"Local AppData";
        const auto paths = Salix::derive_user_storage_paths(docs, local);
        CHECK(paths.preferences_directory == docs / L"Salix Game Studio" / L"Preferences");
        CHECK(paths.projects_directory == docs / L"Salix Game Studio" / L"Projects");
        CHECK(paths.cache_directory == local / L"SalixGameStudio" / L"Cache");
        CHECK(fs::is_empty(fixture.root));
        CHECK(fs::current_path() == cwd);
    }

    // QA-006 teaching: Two empty host roots deliberately disable all three outputs rather than selecting process-relative defaults.
    TEST_CASE("No roots disables every path without implicit fallback") {
        const auto paths = Salix::derive_user_storage_paths({}, {});
        CHECK(paths.preferences_directory.empty());
        CHECK(paths.projects_directory.empty());
        CHECK(paths.cache_directory.empty());
    }

    // QA-006 teaching: An invalid relative Documents path must not disable the separately valid absolute LocalAppData cache path.
    TEST_CASE("Unavailable Documents does not disable independently resolved cache") {
        const fs::path local = LR"(C:\Redirected Local)";
        const auto paths = Salix::derive_user_storage_paths(L"relative", local);
        CHECK(paths.preferences_directory.empty());
        CHECK(paths.projects_directory.empty());
        CHECK(paths.cache_directory == local / L"SalixGameStudio" / L"Cache");
    }

    // QA-006 teaching: A malformed drive-relative LocalAppData root must not disable valid absolute Documents project/preference locations.
    TEST_CASE("Unavailable LocalAppData does not disable independently resolved Documents") {
        const fs::path docs = LR"(D:\Redirected Documents)";
        const auto paths = Salix::derive_user_storage_paths(docs, LR"(C:relative)");
        CHECK(paths.preferences_directory == docs / L"Salix Game Studio" / L"Preferences");
        CHECK(paths.projects_directory == docs / L"Salix Game Studio" / L"Projects");
        CHECK(paths.cache_directory.empty());
    }

    // QA-006 teaching: UNC and Unicode directory names are preserved as native Windows paths; this composition does not contact shares or create folders.
    TEST_CASE("UNC and Unicode roots are composed as native paths without touching them") {
        const fs::path docs = L"\\\\server\\share\\Documents \u6587\u6863";
        const fs::path local = L"D:\\Local \u00e9";
        const auto paths = Salix::derive_user_storage_paths(docs, local);
        REQUIRE(docs.is_absolute());
        CHECK(paths.preferences_directory == docs / L"Salix Game Studio" / L"Preferences");
        CHECK(paths.projects_directory == docs / L"Salix Game Studio" / L"Projects");
        CHECK(paths.cache_directory == local / L"SalixGameStudio" / L"Cache");
    }

    // QA-006 teaching: Reject an embedded NUL root in its entirety rather than accepting the prefix as a possibly dangerous filesystem destination.
    TEST_CASE("Embedded null root is rejected rather than truncated") {
        std::wstring malformed = L"C:\\Documents";
        malformed.push_back(L'\0');
        malformed += L"suffix";
        const auto paths = Salix::derive_user_storage_paths(fs::path(malformed), {});
        CHECK(paths.preferences_directory.empty());
        CHECK(paths.projects_directory.empty());
        CHECK(paths.cache_directory.empty());
    }

    // QA-006 teaching: ProjectManager copies its injected UserStoragePaths policy independent of project selection; later caller mutation and a second default manager cannot alias it.
    TEST_CASE("ProjectManager explicitly owns injected policy independently of project selection") {
        Cri078b1aTempRoot fixture;
        const auto docs = fixture.root / L"Documents";
        auto paths = Salix::derive_user_storage_paths(docs, fixture.root / L"Local");
        const auto expected = paths.preferences_directory;
        Salix::ProjectManager projects(paths);
        Salix::ProjectManager independent;
        paths.preferences_directory.clear();
        CHECK(projects.user_storage_paths().preferences_directory == expected);
        projects.set_project_to_load("Previous.salixproj");
        projects.set_loaded_project_directory("Previous");
        projects.set_project_to_load("");
        projects.set_loaded_project_directory("");
        CHECK(projects.user_storage_paths().preferences_directory == expected);
        CHECK(projects.editor_project_browse_directory() == ".");
        CHECK(independent.user_storage_paths().preferences_directory.empty());
        CHECK(independent.user_storage_paths().projects_directory.empty());
        CHECK(independent.user_storage_paths().cache_directory.empty());
        CHECK(fs::is_empty(fixture.root));
    }
}
