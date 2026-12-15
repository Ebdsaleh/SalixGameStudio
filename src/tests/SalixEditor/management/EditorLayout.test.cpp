// QA-006 fixture: PersonalLayoutFixture allocates an isolated temporary Documents/Local directory pair and cleans it with RAII.
// EditorLayout/PersonalLayout is real Windows filesystem persistence (not a mock): binary bytes, legacy migration and external modification conflicts are asserted.
// The safe default is read-only discovery; only an explicit save may publish preferences, and preexisting corrupt or locked files must never be overwritten.
#include <doctest.h>
#include <Editor/management/EditorLayout.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/UserStoragePaths.h>
#include <atomic>
#include <chrono>
#include <fstream>
#include <iterator>
#include <Windows.h>

namespace {
    namespace fs=std::filesystem;
    using namespace Salix;
    using namespace Salix::editor_layout;
    struct PersonalLayoutFixture {
        fs::path root,legacy,current;
        UserStoragePaths paths;
        PersonalLayoutFixture() {
            static std::atomic<unsigned> serial{0};
            const auto temp=fs::temp_directory_path();
            for(int i=0;i<32;++i) {
                auto candidate=temp/("Salix Personal Layout "+std::to_string(
                    std::chrono::steady_clock::now().time_since_epoch().count())+"-"+std::to_string(++serial));
                if(fs::create_directory(candidate)) {root=std::move(candidate);break;}
            }
            REQUIRE_FALSE(root.empty());
            REQUIRE(fs::create_directory(root/L"Documents"));
            paths=derive_user_storage_paths(root/L"Documents",root/L"Local");
            legacy=paths.cache_directory.parent_path()/L"EditorLayout.v1";
            current=paths.preferences_directory/L"EditorLayout.v1";
        }
        ~PersonalLayoutFixture(){if(!root.empty()){std::error_code ec;fs::remove_all(root,ec);}}
        static std::string bytes(const fs::path& path) {
            std::ifstream in(path,std::ios::binary);REQUIRE(in.is_open());
            return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
        }
        static void put(const fs::path& path,const std::string& bytes) {
            fs::create_directories(path.parent_path());
            std::ofstream out(path,std::ios::binary);out<<bytes;out.close();REQUIRE(out.good());
        }
        static Layout layout(bool visible=true) {
            Layout l;l.nodes={{}};l.central_leaf=0;l.panels[0].visible=visible;return l;
        }
        static std::string legacy_bytes() {
            std::string data="SALIX_EDITOR_LAYOUT_V1\r\n1 0\r\nL 0\r\n";
            for(int i=0;i<7;++i) data+="-1 0 0.1 0.1 0.4 0.4 0 -1\r\n";
            return data;
        }
    };
}
TEST_SUITE("CRI078b2_PersonalLayout") {
    using namespace Salix;
    using namespace Salix::editor_layout;
    // QA-006 teaching: configure() must be read-only: even failed restore with no prior layout must not create Preferences or Cache directories.
    TEST_CASE("Configure is read-only and missing layout does not create preferences") {
        PersonalLayoutFixture f;ProjectManager projects(f.paths);PersonalLayout store;
        store.configure(f.paths);
        CHECK(store.path()==f.current);CHECK_FALSE(fs::exists(f.paths.preferences_directory));
        Layout l;std::string detail;
        CHECK_FALSE(store.restore(projects,l,detail));
        CHECK_FALSE(fs::exists(f.paths.preferences_directory));
        CHECK_FALSE(fs::exists(f.paths.cache_directory));
    }
    // QA-006 teaching: A valid legacy layout is migrated by copying exact validated bytes; the old source remains unchanged, later explicit saves affect only the new file.
    TEST_CASE("Legacy migration copies exact validated bytes and leaves legacy unchanged") {
        PersonalLayoutFixture f;const auto bytes=f.legacy_bytes();f.put(f.legacy,bytes);
        ProjectManager projects(f.paths);PersonalLayout store;store.configure(f.paths);
        CHECK_FALSE(fs::exists(f.current));
        Layout l;std::string detail;REQUIRE(store.restore(projects,l,detail));
        CHECK(detail.find("Migrated")!=std::string::npos);CHECK_FALSE(l.panels[0].visible);
        CHECK(f.bytes(f.current)==bytes);CHECK(f.bytes(f.legacy)==bytes);
        CHECK_FALSE(fs::exists(f.paths.cache_directory));
        REQUIRE(store.save(projects,f.layout(),detail));
        CHECK(f.bytes(f.current)!=bytes);CHECK(f.bytes(f.legacy)==bytes);
        PersonalLayout fresh;fresh.configure(f.paths);
        REQUIRE(fresh.restore(projects,l,detail));CHECK(l.panels[0].visible);
    }
    // QA-006 teaching: When current Documents layout already exists, it wins over the legacy cache file and restore/save must not mutate legacy bytes.
    TEST_CASE("Existing Documents layout wins without touching legacy") {
        PersonalLayoutFixture f;f.put(f.legacy,f.legacy_bytes());
        ProjectManager projects(f.paths);PersonalLayout store;store.configure(f.paths);
        std::string detail;REQUIRE(store.save(projects,f.layout(),detail));const auto before=f.bytes(f.current);
        PersonalLayout fresh;fresh.configure(f.paths);Layout l;
        REQUIRE(fresh.restore(projects,l,detail));CHECK(l.panels[0].visible);
        CHECK(f.bytes(f.current)==before);CHECK(f.bytes(f.legacy)==f.legacy_bytes());
    }
    // QA-006 teaching: A malformed current Documents layout is a hard conflict: reject both migration and replacement rather than overwrite evidence.
    TEST_CASE("Corrupt Documents file blocks migration and saving") {
        PersonalLayoutFixture f;f.put(f.legacy,f.legacy_bytes());f.put(f.current,"SALIX_EDITOR_LAYOUT_V2\n");
        ProjectManager projects(f.paths);PersonalLayout store;store.configure(f.paths);Layout l;std::string detail;
        CHECK_FALSE(store.restore(projects,l,detail));CHECK_FALSE(store.save(projects,f.layout(),detail));
        CHECK(f.bytes(f.current)=="SALIX_EDITOR_LAYOUT_V2\n");CHECK(f.bytes(f.legacy)==f.legacy_bytes());
    }
    // QA-006 teaching: Invalid legacy bytes are not migrated, but a later deliberate save may publish a fresh valid current layout without modifying the bad legacy.
    TEST_CASE("Malformed legacy is not migrated; explicit save can establish a fresh default") {
        PersonalLayoutFixture f;f.put(f.legacy,"invalid");
        ProjectManager projects(f.paths);PersonalLayout store;store.configure(f.paths);Layout l;std::string detail;
        CHECK_FALSE(store.restore(projects,l,detail));CHECK_FALSE(fs::exists(f.current));
        REQUIRE(store.save(projects,f.layout(),detail));CHECK(f.bytes(f.legacy)=="invalid");
        CHECK(fs::is_regular_file(f.current));
    }
    // QA-006 teaching: Two managers holding different baseline observations must reject stale writes after external create, edit or delete, protecting user preferences.
    TEST_CASE("External file creation modification and deletion are not overwritten") {
        PersonalLayoutFixture f;ProjectManager projects(f.paths);PersonalLayout first,stale;
        first.configure(f.paths);stale.configure(f.paths);std::string detail;
        REQUIRE(first.save(projects,f.layout(),detail));const auto before=f.bytes(f.current);
        CHECK_FALSE(stale.save(projects,f.layout(false),detail));CHECK(f.bytes(f.current)==before);
        PersonalLayout changed;changed.configure(f.paths);f.put(f.current,f.legacy_bytes());
        CHECK_FALSE(changed.save(projects,f.layout(),detail));CHECK(f.bytes(f.current)==f.legacy_bytes());
        PersonalLayout deleted;deleted.configure(f.paths);REQUIRE(fs::remove(f.current));
        CHECK_FALSE(deleted.save(projects,f.layout(),detail));CHECK_FALSE(fs::exists(f.current));
    }
    // QA-006 teaching: If Preferences root is unavailable, restore can read a valid legacy layout but must remain read-only and avoid creating another storage location.
    TEST_CASE("Unavailable Preferences uses valid legacy read-only without creating another location") {
        PersonalLayoutFixture f;f.put(f.legacy,f.legacy_bytes());
        f.paths.preferences_directory.clear();ProjectManager projects(f.paths);PersonalLayout store;
        store.configure(f.paths);Layout l;std::string detail;
        REQUIRE(store.restore(projects,l,detail));CHECK_FALSE(l.panels[0].visible);
        CHECK(detail.find("read-only")!=std::string::npos);
        CHECK_FALSE(store.save(projects,f.layout(),detail));CHECK_FALSE(fs::exists(f.current));
        CHECK(f.bytes(f.legacy)==f.legacy_bytes());
    }
    // QA-006 teaching: An absent Documents root must not be recreated by restore; repeated reads use legacy source without repeated writes.
    TEST_CASE("Missing Documents root preserves readable legacy without repeated writes") {
        PersonalLayoutFixture f;f.put(f.legacy,f.legacy_bytes());
        REQUIRE(fs::remove(f.root/L"Documents"));
        ProjectManager projects(f.paths);PersonalLayout store;store.configure(f.paths);
        Layout l;std::string detail;
        REQUIRE(store.restore(projects,l,detail));CHECK_FALSE(l.panels[0].visible);
        CHECK(detail.find("read-only")!=std::string::npos);
        REQUIRE(store.restore(projects,l,detail));CHECK_FALSE(l.panels[0].visible);
        CHECK_FALSE(store.save(projects,f.layout(),detail));
        CHECK_FALSE(fs::exists(f.root/L"Documents"));CHECK(f.bytes(f.legacy)==f.legacy_bytes());
    }
    // QA-006 teaching: A Windows read-sharing handle prevents replacement; save failure preserves existing bytes and must not leave temporary sibling files.
    TEST_CASE("Locked personal default is retained on failed save") {
        PersonalLayoutFixture f;ProjectManager projects(f.paths);PersonalLayout store;store.configure(f.paths);std::string detail;
        REQUIRE(store.save(projects,f.layout(),detail));const auto before=f.bytes(f.current);
        {
            const HANDLE h=CreateFileW(f.current.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            REQUIRE(h!=INVALID_HANDLE_VALUE);
            struct Close {HANDLE h;~Close(){CloseHandle(h);}} close{h};
            CHECK_FALSE(store.save(projects,f.layout(false),detail));
        }
        CHECK(f.bytes(f.current)==before);
        for(const auto& entry:fs::directory_iterator(f.paths.preferences_directory)) CHECK(entry.path()==f.current);
    }
    // QA-006 teaching: Default ProjectManager with no resolved personal-storage paths cannot read or write an implicit editor layout location.
    TEST_CASE("Default manager has no personal layout filesystem access") {
        ProjectManager projects;PersonalLayout store;store.configure(projects.user_storage_paths());Layout l;std::string detail;
        CHECK(store.path().empty());CHECK_FALSE(store.restore(projects,l,detail));CHECK_FALSE(store.save(projects,PersonalLayoutFixture::layout(),detail));
    }
}
