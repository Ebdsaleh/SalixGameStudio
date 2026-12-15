// QA-006 fixture: NavigationFixture owns isolated real Windows temp directories, a redirected Documents/Local policy and byte-exact ProjectNavigation.yaml snapshots.
// These are real local filesystem and Windows handle tests, not mocks; they never require a production OneDrive share, create a cache or select a live Project.
// Navigation preference writes are optimistic/concurrency-checked. In-session picker hints can change even when writing a locked/stale preference file is refused.
#include <doctest.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iterator>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace {
    namespace fs=std::filesystem;
    struct NavigationFixture {
        fs::path root,first,second;
        Salix::UserStoragePaths paths;
        NavigationFixture() {
            static std::atomic<unsigned> serial{0};
            const auto temp=fs::temp_directory_path();
            for (int i=0;i<32;++i) {
                auto candidate=temp/("Salix Navigation "+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if (fs::create_directory(candidate)) {root=std::move(candidate);break;}
            }
            REQUIRE_FALSE(root.empty());
            paths=Salix::derive_user_storage_paths(root/L"Documents",root/L"Local");
            REQUIRE(fs::create_directory(root/L"Documents"));
            first=root/L"Project A";second=root/L"Project B";
            REQUIRE(fs::create_directory(first));REQUIRE(fs::create_directory(second));
        }
        ~NavigationFixture() {if (!root.empty()) {std::error_code ec;fs::remove_all(root,ec);}}
        fs::path file() const {return paths.preferences_directory/L"ProjectNavigation.yaml";}
        std::string bytes() const {
            std::ifstream in(file(),std::ios::binary);REQUIRE(in.is_open());
            return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
        }
        void write(const std::string& data) const {
            fs::create_directories(paths.preferences_directory);
            std::ofstream out(file(),std::ios::binary);out<<data;out.close();REQUIRE(out.good());
        }
    };
    std::string yaml(const fs::path& directory,bool remember=true) {
        return std::string("format_version: 1\nproject_navigation:\n  remember_last_directory: ")+
            (remember?"true":"false")+"\n  last_project_directory: '"+directory.generic_u8string()+"'\n";
    }
}

TEST_SUITE("CRI078b1b_ProjectNavigation") {
    // QA-006 teaching: Default project browser creates only the opted-in Projects folder when explicitly prepared, not Preferences/Cache or a project selection.
    TEST_CASE("Default project browser lazily creates Projects only, not preference data") {
        NavigationFixture f; const auto cwd=fs::current_path();
        Salix::ProjectManager manager(f.paths);
        CHECK_FALSE(fs::exists(f.paths.projects_directory));
        CHECK_FALSE(fs::exists(f.paths.preferences_directory));
        CHECK(manager.editor_project_browse_directory()==".");
        CHECK(manager.prepare_default_project_browse_directory()==f.paths.projects_directory.string());
        CHECK(fs::is_empty(f.paths.projects_directory));
        CHECK_FALSE(fs::exists(f.paths.preferences_directory));
        CHECK_FALSE(fs::exists(f.paths.cache_directory));
        CHECK(fs::current_path()==cwd);
    }

    // QA-006 teaching: An accepted directory survives ProjectManager reconstruction via personal YAML, without changing CWD, process root, active project or cache.
    TEST_CASE("Valid directory persists across independent manager lifetimes without selection or root changes") {
        NavigationFixture f;const auto previous=Salix::g_project_root_path;const auto cwd=fs::current_path();
        const auto first=f.first.string(),second=f.second.string();
        {Salix::ProjectManager manager(f.paths);manager.remember_editor_project_directory(first);
         REQUIRE(fs::is_regular_file(f.file()));CHECK(manager.editor_project_browse_directory()==first);}
        const auto original=f.bytes();CHECK(original.find("format_version: 1")!=std::string::npos);
        {Salix::ProjectManager manager(f.paths);CHECK(manager.editor_project_browse_directory()==first);
         CHECK(manager.get_project_to_load().empty());CHECK(manager.get_loaded_project_directory().empty());
         CHECK(manager.get_active_project()==nullptr);
         manager.remember_editor_project_directory(second);CHECK(manager.editor_project_browse_directory()==second);}
        CHECK(f.bytes()!=original);
        Salix::ProjectManager restored(f.paths);
        CHECK(restored.editor_project_browse_directory()==second);
        CHECK(Salix::g_project_root_path==previous);CHECK(fs::current_path()==cwd);
        CHECK_FALSE(fs::exists(f.paths.cache_directory));
    }

    // QA-006 teaching: Invalid/absent/redundant directory hints cannot rewrite an existing preference file, including custom comments.
    TEST_CASE("Invalid, missing and repeated directories do not rewrite saved bytes") {
        NavigationFixture f;
        f.write("# keep this comment\n"+yaml(f.first));
        const auto before=f.bytes();
        Salix::ProjectManager manager(f.paths);
        manager.remember_editor_project_directory("relative");
        manager.remember_editor_project_directory((f.root/"Missing").string());
        manager.remember_editor_project_directory(f.first.string());
        CHECK(f.bytes()==before);
        CHECK(manager.editor_project_browse_directory()==f.first.string());
    }

    // QA-006 teaching: A moved previously remembered folder falls back to '.', preserving old bytes until a new verified selection replaces the hint.
    TEST_CASE("Moved directory falls back without resetting preferences; next accepted directory replaces hint") {
        NavigationFixture f;f.write(yaml(f.first));const auto before=f.bytes();
        REQUIRE(fs::remove(f.first));
        Salix::ProjectManager manager(f.paths);
        CHECK(manager.editor_project_browse_directory()==".");
        CHECK(manager.prepare_default_project_browse_directory()==f.paths.projects_directory.string());
        CHECK(f.bytes()==before);
        manager.remember_editor_project_directory(f.second.string());
        Salix::ProjectManager fresh(f.paths);
        CHECK(fresh.editor_project_browse_directory()==f.second.string());
    }

    // QA-006 teaching: Disabled remember policy permits only a session-local picker directory; it must not rewrite or revive persistent selection.
    TEST_CASE("Disabled persistence retains file and permits only in-session memory") {
        NavigationFixture f;f.write(yaml(f.first,false));const auto before=f.bytes();
        Salix::ProjectManager manager(f.paths);
        CHECK(manager.editor_project_browse_directory()==".");
        manager.remember_editor_project_directory(f.second.string());
        CHECK(manager.editor_project_browse_directory()==f.second.string());
        CHECK(f.bytes()==before);
        Salix::ProjectManager fresh(f.paths);CHECK(fresh.editor_project_browse_directory()==".");
    }

    // QA-006 teaching: Malformed, newer, duplicate-key, relative-path, extra-key, multi-document and oversized YAML are preserved exactly, never auto-repaired.
    TEST_CASE("Invalid or newer preferences are preserved rather than silently replaced") {
        NavigationFixture f;
        const std::string inputs[]={"broken: [", "format_version: 2\nproject_navigation: {}\n",
            "format_version: 1\nformat_version: 1\nproject_navigation: {}\n",
            "format_version: 1\nproject_navigation:\n  remember_last_directory: true\n  last_project_directory: relative\n",
            "format_version: 1\nproject_navigation:\n  remember_last_directory: true\n  last_project_directory: ''\n  future_key: true\n",
            yaml(f.first)+"---\n"+yaml(f.second),std::string(32769,'x')};
        for (const auto& input:inputs) {
            f.write(input);Salix::ProjectManager manager(f.paths);
            CHECK(manager.editor_project_browse_directory()==".");
            manager.remember_editor_project_directory(f.second.string());
            CHECK(manager.editor_project_browse_directory()==f.second.string());
            CHECK(f.bytes()==input);
        }
    }

    // QA-006 teaching: A second manager created before the write must detect concurrent creation/modification and cannot clobber the first or an external editor's bytes.
    TEST_CASE("Concurrent manager baseline detects changed and newly created preferences") {
        NavigationFixture f;
        Salix::ProjectManager first(f.paths),second(f.paths);
        first.remember_editor_project_directory(f.first.string());
        const auto before=f.bytes();
        second.remember_editor_project_directory(f.second.string());
        CHECK(second.editor_project_browse_directory()==f.second.string());CHECK(f.bytes()==before);
        Salix::ProjectManager third(f.paths);
        f.write("# externally edited\n"+yaml(f.second));
        const auto external=f.bytes();
        third.remember_editor_project_directory(f.first.string());
        third.remember_editor_project_directory(f.second.string());
        CHECK(f.bytes()==external);
    }

    // QA-006 teaching: External deletion after a manager loads a baseline is a conflict, not permission for stale manager to recreate it.
    TEST_CASE("External deletion is not recreated by a stale manager") {
        NavigationFixture f;f.write(yaml(f.first));
        Salix::ProjectManager manager(f.paths);REQUIRE(fs::remove(f.file()));
        manager.remember_editor_project_directory(f.second.string());
        CHECK_FALSE(fs::exists(f.file()));CHECK(manager.editor_project_browse_directory()==f.second.string());
    }

    // QA-006 teaching: Unavailable Documents or obstructed Projects path must fall back safely, without changing unrelated author files.
    TEST_CASE("Unavailable storage root or blocked child falls back without touching authored files") {
        NavigationFixture f;
        auto unavailable=Salix::derive_user_storage_paths(f.root/L"Unavailable Documents",{});
        Salix::ProjectManager manager(unavailable);
        CHECK(manager.prepare_default_project_browse_directory()==".");
        manager.remember_editor_project_directory(f.first.string());
        CHECK(manager.editor_project_browse_directory()==f.first.string());
        CHECK_FALSE(fs::exists(f.root/L"Unavailable Documents"));
        REQUIRE(fs::create_directory(f.paths.projects_directory.parent_path()));
        {std::ofstream out(f.paths.projects_directory);out<<"keep";out.close();REQUIRE(out.good());}
        Salix::ProjectManager blocked(f.paths);
        CHECK(blocked.prepare_default_project_browse_directory()==".");
        CHECK(fs::is_regular_file(f.paths.projects_directory));
    }

    // QA-006 teaching: An open Windows read-only-sharing handle blocks replacement; retain on-disk bytes while allowing the in-session browsing hint.
    TEST_CASE("Locked existing preference survives failed publication; session hint still works") {
        NavigationFixture f;f.write(yaml(f.first));const auto before=f.bytes();
        Salix::ProjectManager manager(f.paths);
        {
            const HANDLE handle=CreateFileW(f.file().c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            REQUIRE(handle!=INVALID_HANDLE_VALUE);
            struct Close {HANDLE handle;~Close(){CloseHandle(handle);}} close{handle};
            manager.remember_editor_project_directory(f.second.string());
            CHECK(manager.editor_project_browse_directory()==f.second.string());
        }
        CHECK(f.bytes()==before);
        for (const auto& entry:fs::directory_iterator(f.paths.preferences_directory))
            CHECK(entry.path()==f.file());
    }

    // QA-006 teaching: A Unicode redirected Documents root can persist an ordinary selected path without creating LocalAppData cache.
    TEST_CASE("Unicode Documents root persists an ordinary selected project path without touching cache") {
        NavigationFixture f;
        const auto docs=f.root/L"Documents \u6587\u6863";
        REQUIRE(fs::create_directory(docs));
        const auto paths=Salix::derive_user_storage_paths(docs,f.root/"Local");
        {Salix::ProjectManager manager(paths);manager.remember_editor_project_directory(f.first.string());}
        CHECK(fs::is_regular_file(paths.preferences_directory/L"ProjectNavigation.yaml"));
        Salix::ProjectManager fresh(paths);CHECK(fresh.editor_project_browse_directory()==f.first.string());
        CHECK_FALSE(fs::exists(paths.cache_directory));
    }
}

TEST_SUITE("CRI078b1c_Preferences") {
    // QA-006 teaching: Explicit opt-out clears remembered value on disk but keeps session hint; reenable persists the latest verified session value.
    TEST_CASE("Explicit disable clears persisted hint, keeps session, reenable restores current hint") {
        NavigationFixture f;
        Salix::ProjectManager manager(f.paths);
        manager.remember_editor_project_directory(f.first.string());
        REQUIRE(manager.project_navigation_persistence_available());
        CHECK(manager.project_navigation_persistence_enabled());
        REQUIRE(manager.set_project_navigation_persistence(false));
        CHECK_FALSE(manager.project_navigation_persistence_enabled());
        CHECK(manager.editor_project_browse_directory()==f.first.string());
        const auto disabled=f.bytes();
        CHECK(disabled.find("remember_last_directory: false")!=std::string::npos);
        CHECK(disabled.find("Project A")==std::string::npos);
        manager.remember_editor_project_directory(f.second.string());
        CHECK(f.bytes()==disabled);
        {Salix::ProjectManager fresh(f.paths);
         CHECK_FALSE(fresh.project_navigation_persistence_enabled());
         CHECK(fresh.editor_project_browse_directory()==".");}
        REQUIRE(manager.set_project_navigation_persistence(true));
        Salix::ProjectManager fresh(f.paths);
        CHECK(fresh.project_navigation_persistence_enabled());
        CHECK(fresh.editor_project_browse_directory()==f.second.string());
    }
    // QA-006 teaching: Opt-out with no prior selection stores only policy in Preferences and does not create Projects or Cache.
    TEST_CASE("Explicit opt out before any selection writes policy without creating Projects or cache") {
        NavigationFixture f;
        Salix::ProjectManager manager(f.paths);
        REQUIRE(manager.set_project_navigation_persistence(false));
        CHECK(fs::is_regular_file(f.file()));
        CHECK_FALSE(fs::exists(f.paths.projects_directory));
        CHECK_FALSE(fs::exists(f.paths.cache_directory));
        REQUIRE(manager.set_project_navigation_persistence(true));
        Salix::ProjectManager fresh(f.paths);
        CHECK(fresh.project_navigation_persistence_enabled());
        CHECK(fresh.editor_project_browse_directory()==".");
    }
    // QA-006 teaching: External modification prevents an enable/disable toggle, preserves bytes and leaves the last known session policy intact.
    TEST_CASE("External edit blocks toggle and preserves exact bytes and session policy") {
        NavigationFixture f;f.write(yaml(f.first));
        Salix::ProjectManager manager(f.paths);
        f.write("# external\n"+yaml(f.second));
        const auto before=f.bytes();
        CHECK_FALSE(manager.set_project_navigation_persistence(false));
        CHECK(manager.project_navigation_persistence_enabled());
        CHECK_FALSE(manager.project_navigation_persistence_available());
        CHECK_FALSE(manager.project_navigation_diagnostic().empty());
        CHECK(f.bytes()==before);
        CHECK(manager.editor_project_browse_directory()==f.first.string());
    }
    // QA-006 teaching: Malformed preference YAML cannot be overwritten by a settings toggle even if requested deliberately.
    TEST_CASE("Malformed file cannot be overwritten by preference control") {
        NavigationFixture f;f.write("unknown: [");
        Salix::ProjectManager manager(f.paths);
        CHECK_FALSE(manager.project_navigation_persistence_available());
        CHECK_FALSE(manager.project_navigation_diagnostic().empty());
        CHECK_FALSE(manager.set_project_navigation_persistence(false));
        CHECK(f.bytes()=="unknown: [");
    }
    // QA-006 teaching: Explicit prepare Preferences creates only that folder and later preserves a preexisting YAML file and current directory.
    TEST_CASE("Folder preparation creates only Preferences and retains existing YAML") {
        NavigationFixture f;const auto cwd=fs::current_path();
        Salix::ProjectManager manager(f.paths);
        std::string error;
        REQUIRE(manager.prepare_preferences_folder(error));CHECK(error.empty());
        CHECK(fs::is_empty(f.paths.preferences_directory));
        CHECK_FALSE(fs::exists(f.paths.projects_directory));
        CHECK_FALSE(fs::exists(f.paths.cache_directory));
        f.write("# preserve\n"+yaml(f.first));
        const auto before=f.bytes();
        REQUIRE(manager.prepare_preferences_folder(error));
        CHECK(f.bytes()==before);CHECK(fs::current_path()==cwd);
    }
    // QA-006 teaching: Disabled policy or file blocking the Preferences folder must fail opening it before invoking any shell operation.
    TEST_CASE("Unavailable host or obstructed folder fails before shell invocation") {
        NavigationFixture f;std::string error;
        Salix::ProjectManager disabled;
        CHECK_FALSE(disabled.project_navigation_persistence_available());
        CHECK_FALSE(disabled.set_project_navigation_persistence(false));
        CHECK_FALSE(disabled.open_preferences_folder(error));CHECK_FALSE(error.empty());
        REQUIRE(fs::create_directory(f.paths.preferences_directory.parent_path()));
        {std::ofstream out(f.paths.preferences_directory);out<<"preserve";out.close();REQUIRE(out.good());}
        Salix::ProjectManager blocked(f.paths);
        CHECK_FALSE(blocked.open_preferences_folder(error));CHECK_FALSE(error.empty());
        CHECK(fs::is_regular_file(f.paths.preferences_directory));
    }
}

TEST_SUITE("CRI078b6_WorkspacePreferences") {
    // QA-006 teaching: Workspace persistence is a distinct YAML policy file, independent of navigation hints and stable across manager lifetimes.
    TEST_CASE("Workspace policy is independent of navigation and persists across manager lifetimes") {
        NavigationFixture f;
        const auto file=f.paths.preferences_directory/L"WorkspacePreferences.yaml";
        Salix::ProjectManager manager(f.paths);
        CHECK(manager.workspace_persistence_enabled());
        CHECK(manager.workspace_persistence_available());
        CHECK_FALSE(fs::exists(f.paths.preferences_directory));
        manager.remember_editor_project_directory(f.first.string());
        const auto navigation=f.bytes();
        REQUIRE(manager.set_workspace_persistence(false));
        CHECK_FALSE(manager.workspace_persistence_enabled());
        REQUIRE(fs::is_regular_file(file));
        auto read=[&]{std::ifstream in(file,std::ios::binary);REQUIRE(in.is_open());
            return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());};
        CHECK(read()=="format_version: 1\nremember_workspace: false\n");
        CHECK(f.bytes()==navigation);
        Salix::ProjectManager restored(f.paths);
        CHECK_FALSE(restored.workspace_persistence_enabled());
        CHECK(restored.editor_project_browse_directory()==f.first.string());
        REQUIRE(restored.set_workspace_persistence(true));
        CHECK(read()=="format_version: 1\nremember_workspace: true\n");
        CHECK(f.bytes()==navigation);
        Salix::ProjectManager fresh(f.paths);CHECK(fresh.workspace_persistence_enabled());
        CHECK_FALSE(fs::exists(f.paths.cache_directory));
    }

    // QA-006 teaching: Invalid newer workspace policy disables automatic workspace retention safely, without mutating the valid project-navigation preference.
    TEST_CASE("Malformed workspace preference disables automatic session policy without altering navigation") {
        NavigationFixture f;f.write(yaml(f.first));
        const auto navigation=f.bytes(),invalid=std::string("format_version: 2\nremember_workspace: true\n");
        const auto file=f.paths.preferences_directory/L"WorkspacePreferences.yaml";
        {std::ofstream out(file,std::ios::binary);out<<invalid;}
        Salix::ProjectManager manager(f.paths);
        CHECK_FALSE(manager.workspace_persistence_enabled());
        CHECK_FALSE(manager.workspace_persistence_available());
        CHECK_FALSE(manager.workspace_persistence_diagnostic().empty());
        CHECK_FALSE(manager.set_workspace_persistence(true));
        CHECK(manager.editor_project_browse_directory()==f.first.string());
        CHECK(f.bytes()==navigation);
        std::ifstream in(file,std::ios::binary);REQUIRE(in.is_open());
        const std::string preserved{std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
        CHECK(preserved==invalid);
    }

    // QA-006 teaching: Concurrent external workspace preference edit prevents a stale toggle while preserving exact bytes and the previous verified policy.
    TEST_CASE("Workspace preference external conflict preserves bytes and previously verified policy") {
        NavigationFixture f;Salix::ProjectManager manager(f.paths);
        REQUIRE(manager.set_workspace_persistence(false));
        const auto file=f.paths.preferences_directory/L"WorkspacePreferences.yaml";
        const std::string external="# external\nformat_version: 1\nremember_workspace: false\n";
        {std::ofstream out(file,std::ios::binary|std::ios::trunc);out<<external;}
        CHECK_FALSE(manager.set_workspace_persistence(true));
        CHECK_FALSE(manager.workspace_persistence_enabled());
        CHECK_FALSE(manager.workspace_persistence_available());
        std::ifstream in(file,std::ios::binary);REQUIRE(in.is_open());
        const std::string preserved{std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
        CHECK(preserved==external);CHECK_FALSE(fs::exists(f.file()));
        Salix::ProjectManager no_storage;
        CHECK(no_storage.workspace_persistence_enabled());
        CHECK_FALSE(no_storage.workspace_persistence_available());
        CHECK_FALSE(no_storage.set_workspace_persistence(false));
    }
}
