// QA-006 fixture scope: real isolated authored Realm and project descriptor files are staged under TempRealm; publication must retain GUID identity and prevent stale-byte clobbering.
// Native .realmy YAML and .realm binary are distinct from the exported runtime .json route. RenderProbe supplies renderer-facing conversion checks but no production filesystem is modified.
// These tests do not implement gameplay scripting or real authoring UI; the scenario checks safe boundaries of the existing AuthoredRealmBuilder publication APIs.
#include "../fixtures/HeadlessGuiFixtures.h"
#include <Editor/management/AuthoredRealmBuilder.h>
#include <Salix/management/RealmFormat.h>
#include <Salix/management/ProjectDescriptor.h>

TEST_SUITE("CRI078c2_AuthoredRealmBuilder") {
    using namespace EditorCri;
    // QA-006 teaching: An initial native YAML draft gets a persistent document GUID. A stale-byte or wrong-guid replacement must reject without changing published bytes; a matching staged update preserves the document identity, while a fresh destination receives a new GUID.
    TEST_CASE("Native draft and staged save preserve identity and refuse mismatched replacement") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path();
        fs::create_directories(root/"Assets/Realms");
        const auto dest=root/"Assets/Realms/Draft.realmy";
        const auto plain=root/"Assets/Realms/Plain.yaml";
        std::string bytes,error;
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        const auto authored=read_authored_realm_text(
            "RealmFileVersion: 1.0\nSettings: {name: Draft}\nEntities: [{id: 11, name: Root, elements: {Unknown: {id: 21, values: [1, {nested: yes}]}}}]\n");
        REQUIRE(authored.document.has_value());
        const auto& entities=authored.document->entities;
        const auto first=publish_workspace_realm_save(entities,"Draft",root.string(),dest.string(),
            std::nullopt,bytes,guid);
        INFO(first.error);REQUIRE(first.published);
        REQUIRE_FALSE(bytes.empty());
        const auto original=bytes;
        const auto wrong=publish_workspace_realm_save(entities,"Wrong",root.string(),dest.string(),
            original,bytes,"aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa");
        CHECK_FALSE(wrong.published);
        CHECK(bytes.empty());
        REQUIRE(read_native_realm_bytes(dest,error)==std::optional<std::string>(original));
        const auto second=publish_workspace_realm_save(entities,"Edited",root.string(),dest.string(),
            original,bytes,guid);
        INFO(second.error);REQUIRE(second.published);
        auto decoded=decode_native_realm_yaml(bytes,error);
        REQUIRE(decoded.has_value());
        CHECK(decoded->document_guid==guid);
        CHECK(decoded->authored["Settings"]["name"].Scalar()=="Edited");
        CHECK_FALSE(publish_authored_realm_draft(entities,"No clobber",root.string(),dest.string()).published);
        REQUIRE(read_native_realm_bytes(dest,error)==std::optional<std::string>(bytes));
        const auto other=root/"Assets/Realms/New.rlmy";
        REQUIRE(publish_authored_realm_draft(entities,"Other",root.string(),other.string()).published);
        const auto other_bytes=read_native_realm_bytes(other,error);REQUIRE(other_bytes.has_value());
        const auto other_doc=decode_native_realm_yaml(*other_bytes,error);REQUIRE(other_doc.has_value());
        CHECK(other_doc->document_guid!=guid);
        CHECK(publish_authored_realm_draft(entities,"Plain",root.string(),plain.string()).published);
        CHECK_FALSE(YAML::LoadFile(plain.string())["SalixRealm"].IsDefined());
    }

    // QA-006 teaching: Generating the authored starter and converting for runtime must leave native source and project descriptor bytes intact; reserved native suffix cannot be used as a runtime output path.
    TEST_CASE("Native authored starter exports only to the runtime route without changing source bytes") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path();
        const auto descriptor=root/"Starter.salixproj";
        std::string error;
        REQUIRE(create_authored_project(descriptor,error));
        ProjectConfig config;fs::path plain;
        REQUIRE(read_editor_project_selection(descriptor,config,plain,error));
        const auto native=root/"Assets/Realms/Main.realmy";
        const auto bytes=encode_native_realm_yaml(YAML::LoadFile(plain.string()),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out(native,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        RenderProbe renderer;
        const auto wrong=root/"Assets/Realms/Runtime.rlmy";
        const auto output=root/"Assets/Realms/Runtime.json";
        const auto rejected=publish_planar_realm_for_conversion(native.string(),root.string(),
            config.rendering_settings,renderer,wrong.string());
        CHECK_FALSE(rejected.published);
        CHECK(rejected.error.find("suffix is reserved")!=std::string::npos);
        CHECK_FALSE(fs::exists(wrong));
        const auto published=publish_planar_realm_for_conversion(native.string(),root.string(),
            config.rendering_settings,renderer,output.string());
        INFO(published.error);REQUIRE(published.published);
        CHECK(fs::is_regular_file(output));
        CHECK_FALSE(read_authored_realm_for_conversion(output.string()).document.has_value());
        REQUIRE(read_native_realm_bytes(native,error)==bytes);
    }
}

TEST_SUITE("CRI078c3_AuthoredRealmBuilder") {
    using namespace EditorCri;
    // QA-006 teaching: Native binary draft publication uses the binary envelope, preserving GUID and refusing mismatched replacement just like native YAML rather than attempting a transparent JSON conversion.
    TEST_CASE("Binary draft and staged save preserve identity and refuse mismatched replacement") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path();
        fs::create_directories(root/"Assets/Realms");
        const auto dest=root/"Assets/Realms/Draft.realm";
        const auto plain=root/"Assets/Realms/Plain.yaml";
        std::string bytes,error;
        const std::string guid="12345678-90ab-4cde-8123-456789abcdef";
        const auto authored=read_authored_realm_text(
            "RealmFileVersion: 1.0\nSettings: {name: Draft}\nEntities: [{id: 11, name: Root, elements: {Unknown: {id: 21, values: [1, {nested: yes}]}}}]\n");
        REQUIRE(authored.document.has_value());
        const auto& entities=authored.document->entities;
        const auto first=publish_workspace_realm_save(entities,"Draft",root.string(),dest.string(),
            std::nullopt,bytes,guid);
        INFO(first.error);REQUIRE(first.published);
        REQUIRE_FALSE(bytes.empty());
        const auto original=bytes;
        const auto wrong=publish_workspace_realm_save(entities,"Wrong",root.string(),dest.string(),
            original,bytes,"aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa");
        CHECK_FALSE(wrong.published);
        CHECK(bytes.empty());
        REQUIRE(read_native_realm_bytes(dest,error)==std::optional<std::string>(original));
        const auto second=publish_workspace_realm_save(entities,"Edited",root.string(),dest.string(),
            original,bytes,guid);
        INFO(second.error);REQUIRE(second.published);
        auto decoded=decode_native_realm_binary(bytes,error);
        REQUIRE(decoded.has_value());
        CHECK(decoded->document_guid==guid);
        CHECK(decoded->authored["Settings"]["name"].Scalar()=="Edited");
        CHECK_FALSE(publish_authored_realm_draft(entities,"No clobber",root.string(),dest.string()).published);
        REQUIRE(read_native_realm_bytes(dest,error)==std::optional<std::string>(bytes));
        const auto other=root/"Assets/Realms/New.rlm";
        REQUIRE(publish_authored_realm_draft(entities,"Other",root.string(),other.string()).published);
        const auto other_bytes=read_native_realm_bytes(other,error);REQUIRE(other_bytes.has_value());
        const auto other_doc=decode_native_realm_binary(*other_bytes,error);REQUIRE(other_doc.has_value());
        CHECK(other_doc->document_guid!=guid);
        CHECK(publish_authored_realm_draft(entities,"Plain",root.string(),plain.string()).published);
        CHECK_FALSE(YAML::LoadFile(plain.string())["SalixRealm"].IsDefined());
    }

    // QA-006 teaching: Publishing a binary authored starter to the explicit runtime route must produce only the requested runtime artifact and preserve original authored bytes.
    TEST_CASE("Binary authored starter exports only to the runtime route without changing source bytes") {
        namespace fs=std::filesystem;
        TempRealm temp;
        const auto root=fs::path(temp.path()).parent_path();
        const auto descriptor=root/"Starter.salixproj";
        std::string error;
        REQUIRE(create_authored_project(descriptor,error));
        ProjectConfig config;fs::path plain;
        REQUIRE(read_editor_project_selection(descriptor,config,plain,error));
        const auto native=root/"Assets/Realms/Main.realm";
        const auto bytes=encode_native_realm_binary(YAML::LoadFile(plain.string()),
            "12345678-90ab-4cde-8123-456789abcdef",error);
        REQUIRE(bytes.has_value());
        {std::ofstream out(native,std::ios::binary);out<<*bytes;out.close();REQUIRE(out.good());}
        RenderProbe renderer;
        const auto wrong=root/"Assets/Realms/Runtime.rlm";
        const auto output=root/"Assets/Realms/Runtime.json";
        const auto rejected=publish_planar_realm_for_conversion(native.string(),root.string(),
            config.rendering_settings,renderer,wrong.string());
        CHECK_FALSE(rejected.published);
        CHECK(rejected.error.find("suffix is reserved")!=std::string::npos);
        CHECK_FALSE(fs::exists(wrong));
        const auto published=publish_planar_realm_for_conversion(native.string(),root.string(),
            config.rendering_settings,renderer,output.string());
        INFO(published.error);REQUIRE(published.published);
        CHECK(fs::is_regular_file(output));
        CHECK_FALSE(read_authored_realm_for_conversion(output.string()).document.has_value());
        REQUIRE(read_native_realm_bytes(native,error)==bytes);
    }
}
