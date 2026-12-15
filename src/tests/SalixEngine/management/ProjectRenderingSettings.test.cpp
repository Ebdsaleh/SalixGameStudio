// QA-006: This is a deliberate ProjectConfig/ProjectManager/Project integration suite, not merely a header value test.
// TempRoot077 owns isolated temporary project files and restores cwd/g_project_root_path on destruction. The checked-in template is read-only input.
// Rendering intent must fail closed when explicitly malformed; Legacy is allowed only when versioned settings are genuinely absent.
#include <doctest.h>
#include <Salix/management/ProjectConfig.h>
#include <Salix/management/ProjectManager.h>
#include <Salix/management/Project.h>
#include <Salix/management/RealmManager.h>
#include <Salix/ecs/Realm.h>
#include <Salix/core/InitContext.h>
#include <cereal/archives/binary.hpp>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <atomic>
#include <limits>

namespace {
    using namespace Salix;
    namespace fs=std::filesystem;
    const std::string required_fields=R"("project_data":{"project_path":"Root","project_file":"Example.salixproj","project_name":"Example","realms":[],"starting_realm":""},"build_settings":{"engine_version":"0.1.0","game_dll_name":"Example.dll"})";
    const std::string valid_settings=R"({"version":1,"intent":"Planar2D","logical_width":640,"logical_height":480,"pixels_per_unit":80,"presentation":"Fit"})";
    std::string descriptor(const std::string& settings="") {
        return "{\"value0\":{"+required_fields+
            (settings.empty()?"":",\"rendering_settings\":"+settings)+"}}";
    }
    void read_config(const std::string& json,ProjectConfig& config) {
        std::istringstream in(json);
        cereal::JSONInputArchive archive(in);
        archive(config);
    }
    std::string changed(std::string text,const std::string& before,const std::string& after) {
        const auto p=text.find(before);
        REQUIRE(p!=std::string::npos);
        text.replace(p,before.size(),after);
        return text;
    }
    struct TempRoot077 {
        fs::path old_cwd=fs::current_path();
        fs::path old_root=g_project_root_path;
        fs::path path;
        TempRoot077() {
            static std::atomic<unsigned> seq{0};
            do { path=fs::temp_directory_path()/("Salix_CRI077a_"+std::to_string(++seq)); }
            while (!fs::create_directory(path));
        }
        ~TempRoot077() {
            std::error_code ec;
            fs::current_path(old_cwd,ec);
            g_project_root_path=old_root;
            fs::remove_all(path,ec);
        }
        fs::path write(const std::string& name,const std::string& text) {
            auto file=path/name;
            std::ofstream out(file);
            out<<text;
            out.close();
            REQUIRE(out.good());
            return file;
        }
    };
    fs::path repo_root077() {
        auto p=fs::current_path();
        while (!p.empty()) {
            if (fs::is_regular_file(p/"src/Salix/resources/templates/default/project.json"))
                return p;
            auto parent=p.parent_path();
            if(parent==p) break;
            p=parent;
        }
        return {};
    }
}
TEST_SUITE("CRI077a") {
    using namespace Salix;
    // QA-006 teaching: Legacy descriptors with no rendering block must reset stale destination rendering fields to canonical Legacy defaults.
    TEST_CASE("old JSON descriptor resets stale settings to Legacy") {
        ProjectConfig cfg;
        cfg.rendering_settings.intent=ProjectRenderingIntent::Planar2D;
        cfg.rendering_settings.logical_width=800;
        read_config(descriptor(),cfg);
        CHECK(cfg.rendering_settings.is_legacy_default());
        CHECK(cfg.project_data.project_name=="Example");
    }

    // QA-006 teaching: All three explicit rendering intents roundtrip versioned JSON with logical dimensions, density and presentation metadata.
    TEST_CASE("versioned settings roundtrip all three explicit intents") {
        for(auto mode : {ProjectRenderingIntent::Legacy,ProjectRenderingIntent::Planar2D,
                         ProjectRenderingIntent::Spatial}) {
            ProjectConfig original;
            original.rendering_settings.intent=mode;
            original.rendering_settings.logical_width=640;
            original.rendering_settings.logical_height=480;
            original.rendering_settings.pixels_per_unit=80;
            std::stringstream stream;
            { cereal::JSONOutputArchive out(stream); out(original); }
            CHECK(stream.str().find("\"rendering_settings\"")!=std::string::npos);
            ProjectConfig restored;
            read_config(stream.str(),restored);
            CHECK(restored.rendering_settings.intent==mode);
            CHECK(restored.rendering_settings.version==1);
            CHECK(restored.rendering_settings.logical_width==640);
            CHECK(restored.rendering_settings.logical_height==480);
            CHECK(restored.rendering_settings.pixels_per_unit==80);
            CHECK(restored.rendering_settings.presentation=="Fit");
        }
    }

    // QA-006 teaching: A present but malformed rendering block must throw rather than silently downgrade to Legacy drawing.
    TEST_CASE("present malformed settings never degrade to Legacy") {
        for(const auto& block : std::vector<std::string>{
            "null","true","[]","[1]","{}",
            changed(valid_settings,"\"version\":1","\"version\":2"),
            changed(valid_settings,"\"Planar2D\"","\"Unknown\""),
            changed(valid_settings,"\"logical_width\":640","\"logical_width\":0"),
            changed(valid_settings,"\"logical_height\":480","\"logical_height\":-1"),
            changed(valid_settings,"\"pixels_per_unit\":80","\"pixels_per_unit\":0"),
            changed(valid_settings,"\"pixels_per_unit\":80","\"pixels_per_unit\":\"80\""),
            changed(valid_settings,"\"Fit\"","\"Stretch\""),
            changed(valid_settings,",\"presentation\":\"Fit\"","")}) {
            ProjectConfig cfg;
            CHECK_THROWS_AS(read_config(descriptor(block),cfg),cereal::Exception);
        }
    }

    // QA-006 teaching: Reader recognizes rendering_settings regardless of JSON property order relative to required project fields.
    TEST_CASE("rendering block can precede the required project fields") {
        ProjectConfig cfg;
        read_config("{\"value0\":{\"rendering_settings\":"+valid_settings+","+required_fields+"}}",cfg);
        CHECK(cfg.rendering_settings.intent==ProjectRenderingIntent::Planar2D);
        CHECK(cfg.rendering_settings.logical_width==640);
    }

    // QA-006 teaching: Old binary two-field archives retain compatibility and force Legacy; explicit modern rendering settings cannot be serialized as old binary layout.
    TEST_CASE("binary compatibility retains old layout and refuses explicit settings") {
        ProjectConfig source;
        source.project_data.project_name="Old binary";
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream);
          out(source.project_data,source.build_settings); }
        ProjectConfig restored;
        restored.rendering_settings.intent=ProjectRenderingIntent::Spatial;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.project_data.project_name=="Old binary");
        CHECK(restored.rendering_settings.is_legacy_default());
        source.rendering_settings.intent=ProjectRenderingIntent::Planar2D;
        std::stringstream invalid;
        cereal::BinaryOutputArchive out(invalid);
        CHECK_THROWS_AS(out(source),cereal::Exception);
    }

    // QA-006 teaching: Project::set_rendering_settings validates nonfinite density and preserves the last accepted values on rejection.
    TEST_CASE("Project validates settings without changing previous values on failure") {
        Project p;
        CHECK(p.get_rendering_settings().is_legacy_default());
        ProjectRenderingSettings s;
        s.intent=ProjectRenderingIntent::Planar2D;
        s.logical_width=800;
        REQUIRE(p.set_rendering_settings(s));
        s.pixels_per_unit=std::numeric_limits<float>::infinity();
        CHECK_FALSE(p.set_rendering_settings(s));
        CHECK(p.get_rendering_settings().logical_width==800);
        CHECK(p.get_rendering_settings().pixels_per_unit==100);
    }

    // QA-006 teaching: Both ProjectManager loader APIs reject malformed replacement without shutting down or replacing the currently active project/RealmManager.
    TEST_CASE("both project loaders retain settings and reject invalid replacement before shutdown") {
        TempRoot077 root;
        auto good=root.write("good.salixproj",descriptor(valid_settings));
        auto bad=root.write("bad.salixproj",descriptor("{}"));
        auto legacy=root.write("legacy.salixproj",descriptor());
        ProjectManager manager;
        REQUIRE(manager.load_project(good.string()));
        auto* active=manager.get_active_project();
        REQUIRE(active);
        auto* realms=active->get_realm_manager();
        REQUIRE(realms);
        CHECK(active->get_rendering_settings().intent==ProjectRenderingIntent::Planar2D);
        CHECK(active->get_rendering_settings().logical_width==640);
        CHECK_FALSE(manager.load_project(bad.string()));
        CHECK(manager.load_project_from_file(bad.string())==nullptr);
        CHECK(manager.get_active_project()==active);
        CHECK(active->get_realm_manager()==realms);
        REQUIRE(manager.load_project_from_file(legacy.string()));
        CHECK(manager.get_active_project()->get_rendering_settings().is_legacy_default());
        REQUIRE(manager.load_project_from_file(good.string()));
        CHECK(manager.get_active_project()->get_rendering_settings().pixels_per_unit==80);
        manager.shutdown();
    }

    // QA-006 teaching: Create/load actual isolated template projects for Planar2D and Spatial; preserve starter assets/Realm and reject invalid requested settings without partial directory creation.
    TEST_CASE("checked-in template creates a loadable default Realm and explicit project choices") {
        const auto repo=repo_root077();
        REQUIRE_FALSE(repo.empty());
        TempRoot077 temp;
        fs::current_path(repo);
        ProjectManager manager;
        ProjectRenderingSettings spatial;
        spatial.intent=ProjectRenderingIntent::Spatial;
        for(auto mode : {ProjectRenderingIntent::Planar2D,ProjectRenderingIntent::Spatial}) {
            const std::string name=mode==ProjectRenderingIntent::Planar2D?"Planar077":"Spatial077";
            if(mode==ProjectRenderingIntent::Planar2D)
                REQUIRE(manager.create_new_external_project(temp.path.string(),name));
            else
                REQUIRE(manager.create_new_external_project(temp.path.string(),name,spatial));
            const auto root=temp.path/name;
            const auto descriptor_path=root/(name+".salixproj");
            REQUIRE(fs::is_regular_file(descriptor_path));
            REQUIRE(fs::is_regular_file(root/"Assets/Images/test.png"));
            auto* p=manager.load_project_from_file(descriptor_path.string());
            REQUIRE(p);
            CHECK(p->get_rendering_settings().intent==mode);
            CHECK(p->get_rendering_settings().logical_width==1280);
            CHECK(p->get_starting_realm()=="Default");
            CHECK(p->get_realm_paths().at("Default")=="Assets/Realms/Default.realm");
            InitContext context{};
            auto realm=Realm::load_from_file((root/"Assets/Realms/Default.realm").string(),context);
            REQUIRE(realm);
            CHECK(realm->get_name()=="Default");
            CHECK(realm->get_entities().empty());
            manager.shutdown();
        }
        spatial.version=9;
        CHECK_FALSE(manager.create_new_external_project(temp.path.string(),"Invalid077",spatial));
        CHECK_FALSE(fs::exists(temp.path/"Invalid077"));
    }
}
