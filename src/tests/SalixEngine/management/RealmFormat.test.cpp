// QA-006 educational contract: RealmFormat defines native authored YAML and compact binary runtime codec formats, not ordinary project descriptors.
// Tests distinguish file suffix intent from content sniffing, require explicit envelopes/GUIDs and enforce depth, size and malformed-data rejection.
// File-reading fixtures use small controlled files; they must not overwrite a user's Realm or treat malformed bytes as an empty Realm.
#include <fstream>
#include <doctest.h>
#include <Salix/management/RealmFormat.h>
#include <string>

namespace {
    using namespace Salix;
    const std::string guid = "12345678-90ab-4cde-8123-456789abcdef";
    const char* empty_realm = "RealmFileVersion: 1.0\nSettings: {name: Empty}\nEntities: []\n";
    std::string native_bytes(const std::string& header, const std::string& realm =
        "  RealmFileVersion: 1.0\n  Settings: {name: Empty}\n  Entities: []\n") {
        return "SalixRealm:\n" + header + "Realm:\n" + realm;
    }
    const std::string valid_header =
        "  format_version: 1\n  document_guid: " + guid + "\n";
}

TEST_SUITE("CRI078c1_RealmFormat") {
    // QA-006 teaching: Realm filename extension matching is ASCII-case-insensitive intent detection, not a substitute for validating file contents.
    TEST_CASE("Realm suffix intent is ASCII case insensitive and not content detection") {
        CHECK(realm_file_kind("Ghost.realm") == RealmFileKind::NativeBinary);
        CHECK(realm_file_kind("Ghost.RLM") == RealmFileKind::NativeBinary);
        CHECK(realm_file_kind("Ghost.realmy") == RealmFileKind::NativeYaml);
        CHECK(realm_file_kind("Ghost.RLMY") == RealmFileKind::NativeYaml);
        CHECK(realm_file_kind("Ghost.YAML") == RealmFileKind::InterchangeYaml);
        CHECK(realm_file_kind("Ghost.yml") == RealmFileKind::InterchangeYaml);
        CHECK(realm_file_kind("Ghost.realm.json") == RealmFileKind::Unknown);
        CHECK(realm_file_kind("Ghost.salixproj") == RealmFileKind::Unknown);
        CHECK(realm_file_kind("Ghost") == RealmFileKind::Unknown);
        CHECK(realm_file_kind(std::filesystem::u8path(u8"\u6811/Ghost.REALMY")) ==
            RealmFileKind::NativeYaml);
    }

    // QA-006 teaching: Native YAML codec preserves document GUID, Realm identity, authored entity order and raw nested component properties.
    TEST_CASE("Native YAML roundtrip preserves identity and ordered authored raw properties") {
        const auto authored = YAML::Load(R"(RealmFileVersion: 1.0
Settings: {name: Ghost}
Entities:
  - id: 12
    parent: 11
    name: Child
    visible: false
    elements:
      UnknownElement:
        id: 22
        visible: false
        data:
          first: !salix-example "001"
          second: [null, "true", -0.5]
  - id: 11
    name: Parent
)");
        std::string error = "old error";
        const auto before = YAML::Dump(authored);
        const auto encoded = encode_native_realm_yaml(authored, guid, error);
        REQUIRE(encoded.has_value());
        CHECK(error.empty());
        CHECK(YAML::Dump(authored) == before);
        CHECK(encoded->back() == '\n');
        auto result = decode_native_realm_yaml(*encoded, error);
        REQUIRE(result.has_value());
        CHECK(error.empty());
        CHECK(result->document_guid == guid);
        const auto& document = result->authored;
        const auto entities = document["Entities"];
        REQUIRE(entities.size() == 2);
        CHECK(entities[0]["id"].as<int>() == 12);
        CHECK(entities[0]["parent"].as<int>() == 11);
        CHECK_FALSE(entities[0]["visible"].as<bool>());
        CHECK(entities[1]["id"].as<int>() == 11);
        const auto element = entities[0]["elements"]["UnknownElement"];
        CHECK(element["id"].as<int>() == 22);
        CHECK_FALSE(element["visible"].as<bool>());
        const auto data = element["data"];
        REQUIRE(data.size() == 2);
        CHECK(data.begin()->first.Scalar() == "first");
        CHECK(data["first"].Scalar() == "001");
        CHECK(data["first"].Tag() == "!salix-example");
        CHECK(data["second"][0].IsNull());
        CHECK(data["second"][1].Scalar() == "true");
        CHECK(data["second"][2].Scalar() == "-0.5");
        CHECK_FALSE(document["SalixRealm"].IsDefined());
        const auto again = encode_native_realm_yaml(document, guid, error);
        REQUIRE(again.has_value());
        CHECK(*again == *encoded);
    }

    // QA-006 teaching: An empty native Realm remains valid and must clear stale parse-error output from earlier failed calls.
    TEST_CASE("Native YAML supports an empty Realm and clears stale diagnostics") {
        std::string error = "stale";
        const auto bytes = encode_native_realm_yaml(YAML::Load(empty_realm), guid, error);
        REQUIRE(bytes.has_value());
        CHECK(error.empty());
        error = "stale";
        const auto decoded = decode_native_realm_yaml(*bytes, error);
        REQUIRE(decoded.has_value());
        CHECK(error.empty());
        CHECK(decoded->document_guid == guid);
        CHECK(decoded->authored["Settings"]["name"].Scalar() == "Empty");
        CHECK(decoded->authored["Entities"].IsSequence());
        CHECK(decoded->authored["Entities"].size() == 0);
    }

    // QA-006 teaching: Missing/malformed or nil document GUID must be rejected on both encode and decode paths.
    TEST_CASE("Both native codec directions reject malformed and nil document identities") {
        const auto authored = YAML::Load(empty_realm);
        for (const auto* invalid : {"", "123", "00000000-0000-0000-0000-000000000000",
            "12345678-90AB-4cde-8123-456789abcdef", "12345678990ab-4cde-8123-456789abcdef",
            "12345678-90ab-4cde-8123-456789abcdeg"}) {
            std::string error;
            CHECK_FALSE(encode_native_realm_yaml(authored, invalid, error).has_value());
            CHECK_FALSE(error.empty());
            const auto bytes = native_bytes(std::string("  format_version: 1\n  document_guid: \"") +
                invalid + "\"\n");
            CHECK_FALSE(decode_native_realm_yaml(bytes, error).has_value());
            CHECK_FALSE(error.empty());
        }
    }

    // QA-006 teaching: Reader rejects legacy interchange and ambiguous YAML envelopes rather than guessing which node represents Realm.
    TEST_CASE("Native reader rejects legacy interchange, malformed and ambiguous envelopes") {
        std::string error;
        const std::string valid = native_bytes(valid_header);
        REQUIRE(decode_native_realm_yaml(valid, error).has_value());
        for (const auto& bytes : {std::string(empty_realm), std::string("not: [valid"),
            native_bytes("  format_version: 2\n  document_guid: " + guid + "\n"),
            native_bytes("  format_version: 1\n"),
            native_bytes(valid_header + "  unexpected: true\n"),
            native_bytes(valid_header + "  format_version: 1\n"),
            native_bytes("  format_version: !custom 1\n  document_guid: " + guid + "\n"),
            valid + "extra: true\n", valid + "---\n" + valid,
            native_bytes(valid_header, "  RealmFileVersion: 2\n  Settings: {name: Test}\n  Entities: []\n"),
            native_bytes(valid_header, "  RealmFileVersion: 1\n  Settings: {name: Test}\n  Entities: {}\n")}) {
            CHECK_FALSE(decode_native_realm_yaml(bytes, error).has_value());
            CHECK_FALSE(error.empty());
        }
        CHECK(decode_native_realm_yaml(valid, error).has_value());
        CHECK(error.empty());
    }

    // QA-006 teaching: Alias cycles, undefined YAML references and excessive tree nesting are invalid even if YAML parser accepts syntax.
    TEST_CASE("Native codec rejects ambiguous, undefined and excessively deep raw property trees") {
        std::string error;
        const auto duplicate = "  RealmFileVersion: 1\n  Settings: {name: Test}\n"
            "  Entities: [{data: {value: 1, value: 2}}]\n";
        CHECK_FALSE(decode_native_realm_yaml(native_bytes(valid_header, duplicate), error).has_value());
        CHECK_FALSE(error.empty());
        const auto duplicate_payload = YAML::Load(
            "RealmFileVersion: 1\nSettings: {name: Test}\nEntities: [{data: {value: 1, value: 2}}]\n");
        CHECK_FALSE(encode_native_realm_yaml(duplicate_payload, guid, error).has_value());
        CHECK_FALSE(error.empty());
        auto authored = YAML::Load(empty_realm);
        YAML::Node nested(YAML::NodeType::Sequence);
        nested.push_back(1);
        for (unsigned i = 0; i < 66; ++i) {
            YAML::Node parent(YAML::NodeType::Sequence);
            parent.push_back(nested);
            nested.reset(parent);
        }
        authored["Entities"].push_back(nested);
        CHECK_FALSE(encode_native_realm_yaml(authored, guid, error).has_value());
        CHECK_FALSE(error.empty());
        CHECK_FALSE(decode_native_realm_yaml(native_bytes(valid_header,
            "  RealmFileVersion: 1\n  Settings: {name: Test}\n  Entities: [&loop [*loop]]\n"),
            error).has_value());
        CHECK_FALSE(error.empty());
        CHECK_FALSE(encode_native_realm_yaml(YAML::Node(YAML::NodeType::Undefined),
            guid, error).has_value());
        CHECK_FALSE(error.empty());
    }

    // QA-006 teaching: Encoded size and scalar budgets must be enforced before writing or publishing a document.
    TEST_CASE("Native codec rejects oversized bytes and scalar data before publication") {
        std::string error;
        CHECK_FALSE(decode_native_realm_yaml("", error).has_value());
        CHECK_FALSE(error.empty());
        const std::string oversized(16u * 1024u * 1024u + 1u, 'x');
        CHECK_FALSE(decode_native_realm_yaml(oversized, error).has_value());
        CHECK_FALSE(error.empty());
        auto authored = YAML::Load(empty_realm);
        authored["Settings"]["name"] = oversized;
        CHECK_FALSE(encode_native_realm_yaml(authored, guid, error).has_value());
        CHECK_FALSE(error.empty());
        CHECK(encode_native_realm_yaml(YAML::Load(empty_realm), guid, error).has_value());
        CHECK(error.empty());
    }
}

TEST_SUITE("CRI078c2_RealmFormat") {
    // QA-006 teaching: Generated persistent document GUIDs are unique and accepted by the strict native codec.
    TEST_CASE("Generated persistent native GUIDs are distinct and accepted by the codec") {
        std::string error="stale";
        const auto first=create_realm_document_guid(error);
        REQUIRE(first.has_value());
        CHECK(error.empty());
        const auto second=create_realm_document_guid(error);
        REQUIRE(second.has_value());
        CHECK(*first!=*second);
        const auto bytes=encode_native_realm_yaml(YAML::Load(empty_realm),*first,error);
        REQUIRE(bytes.has_value());
        const auto decoded=decode_native_realm_yaml(*bytes,error);
        REQUIRE(decoded.has_value());
        CHECK(decoded->document_guid==*first);
        CHECK(error.empty());
    }

    // QA-006 teaching: Reading a native source should expose original bytes exactly; bad/oversized paths are rejected without silent conversion.
    TEST_CASE("Native source reads retain exact bytes and reject invalid or oversized files") {
        namespace fs=std::filesystem;
        std::string error;
        const auto identity=create_realm_document_guid(error);
        REQUIRE(identity.has_value());
        const auto root=fs::temp_directory_path()/("Salix_CRI078c2_"+*identity);
        REQUIRE(fs::create_directory(root));
        struct Cleanup { fs::path p; ~Cleanup(){std::error_code ec;fs::remove_all(p,ec);} } cleanup{root};
        const auto file=root/"Realm.realmy";
        const std::string raw="line one\r\nline two\r\n";
        {std::ofstream out(file,std::ios::binary);out<<raw;out.close();REQUIRE(out.good());}
        const auto bytes=read_native_realm_bytes(file,error);
        REQUIRE(bytes.has_value());
        CHECK(*bytes==raw);
        CHECK(error.empty());
        CHECK_FALSE(read_native_realm_bytes(root/"missing.realmy",error).has_value());
        CHECK_FALSE(error.empty());
        CHECK_FALSE(read_native_realm_bytes(root,error).has_value());
        {std::ofstream out(file,std::ios::binary|std::ios::trunc);out.close();REQUIRE(out.good());}
        CHECK_FALSE(read_native_realm_bytes(file,error).has_value());
        {std::ofstream out(file,std::ios::binary|std::ios::trunc);
         out<<std::string(16u*1024u*1024u+1u,'x');out.close();REQUIRE(out.good());}
        CHECK_FALSE(read_native_realm_bytes(file,error).has_value());
        CHECK(error.find("byte limit")!=std::string::npos);
    }
}

TEST_SUITE("CRI078c3_RealmFormat") {
    // QA-006 teaching: Runtime binary V1 must preserve ordered raw values, tagged/null properties and GUID, not merely reserialize to YAML text.
    TEST_CASE("Binary V1 preserves ordered raw data, tags, nulls and GUID without YAML text storage") {
        const auto payload=YAML::Load(R"(RealmFileVersion: 1.0
Settings: {name: Test}
Entities:
  - id: 12
    parent: 11
    values: [null, "001", !example true, {a: -0.5, b: yes}]
  - id: 11
)");
        std::string error;
        auto bytes=encode_native_realm_binary(payload,guid,error);
        INFO(error);REQUIRE(bytes.has_value());
        CHECK(has_native_realm_binary_magic(*bytes));
        CHECK(bytes->substr(0,12)==std::string("SLXREALM\x01\x00\x00\x00",12));
        CHECK(bytes->substr(12,36)==guid);
        CHECK(bytes->find('\0')!=std::string::npos);
        auto decoded=decode_native_realm_binary(*bytes,error);
        REQUIRE(decoded.has_value());CHECK(decoded->document_guid==guid);
        const auto entries=decoded->authored["Entities"];
        REQUIRE(entries.size()==2);CHECK(entries[0]["parent"].Scalar()=="11");
        const auto v=entries[0]["values"];
        REQUIRE(v.size()==4);CHECK(v[0].IsNull());CHECK(v[1].Scalar()=="001");
        CHECK(v[2].Tag()=="!example");CHECK(v[2].Scalar()=="true");
        CHECK(v[3].begin()->first.Scalar()=="a");
        CHECK(encode_native_realm_binary(decoded->authored,guid,error)==bytes);
        const auto yaml=encode_native_realm_yaml(decoded->authored,guid,error);
        INFO(error);REQUIRE(yaml.has_value());
        const auto from_yaml=decode_native_realm_yaml(*yaml,error);
        REQUIRE(from_yaml.has_value());
        CHECK(encode_native_realm_binary(from_yaml->authored,guid,error)==bytes);
    }
    // QA-006 teaching: Every truncated binary prefix, malformed header and trailing byte must fail strict binary parsing.
    TEST_CASE("Binary reader rejects every truncated prefix and malformed header or trailing byte") {
        std::string error;
        const auto good=encode_native_realm_binary(YAML::Load(empty_realm),guid,error);
        REQUIRE(good.has_value());
        for(std::size_t i=0;i<good->size();++i) {
            CHECK_FALSE(decode_native_realm_binary(good->substr(0,i),error).has_value());
            CHECK_FALSE(error.empty());
        }
        auto bad=*good;bad[8]=2;
        CHECK_FALSE(decode_native_realm_binary(bad,error).has_value());
        bad=*good;bad[12]='G';
        CHECK_FALSE(decode_native_realm_binary(bad,error).has_value());
        bad=*good;bad[48]=4;
        CHECK_FALSE(decode_native_realm_binary(bad,error).has_value());
        CHECK_FALSE(decode_native_realm_binary(*good+"x",error).has_value());
        CHECK_FALSE(decode_native_realm_binary(empty_realm,error).has_value());
        CHECK(decode_native_realm_binary(*good,error).has_value());CHECK(error.empty());
    }
    // QA-006 teaching: Binary encoder checks document GUID validity and tree/byte budgets before output to avoid partial publication.
    TEST_CASE("Binary encoding enforces GUID tree and byte budgets") {
        std::string error;
        const auto payload=YAML::Load(empty_realm);
        CHECK_FALSE(encode_native_realm_binary(payload,"bad",error).has_value());
        const auto duplicate=YAML::Load("RealmFileVersion: 1\nSettings: {name: Test}\nEntities: [{a: 1, a: 2}]\n");
        CHECK_FALSE(encode_native_realm_binary(duplicate,guid,error).has_value());
        auto large=YAML::Clone(payload);
        large["Settings"]["name"]=std::string(16u*1024u*1024u,'x');
        CHECK_FALSE(encode_native_realm_binary(large,guid,error).has_value());
        CHECK_FALSE(decode_native_realm_binary(std::string(16u*1024u*1024u+1,'x'),error).has_value());
        auto cyclic=YAML::Load("RealmFileVersion: 1\nSettings: {name: Test}\nEntities: [&loop [*loop]]\n");
        CHECK_FALSE(encode_native_realm_binary(cyclic,guid,error).has_value());
        CHECK(encode_native_realm_binary(payload,guid,error).has_value());
    }
}
