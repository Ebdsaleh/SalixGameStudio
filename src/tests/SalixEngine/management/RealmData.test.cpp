// QA-006: RealmData and ReferencedAsset are plain persistent manifest/value structures, not live Realm activation or actual asset loading.
// Cereal JSON/binary tests serialize into memory streams; file paths are raw bytes and do not prove sandboxing, canonicalization or filesystem existence.
#include <doctest.h>
#include <Salix/management/RealmData.h>
#include <cereal/archives/json.hpp>
#include <cereal/archives/binary.hpp>
#include <limits>
#include <sstream>
#include <string>

namespace {
Salix::ReferencedAsset batch1047_asset(const std::string& path) {
    Salix::ReferencedAsset asset;
    asset.path = path;
    return asset;
}
}

TEST_SUITE("Salix::management::RealmDataBatch1047") {
    // QA-006 teaching: A newly constructed ReferencedAsset has no assumed path; callers must supply an actual asset identity.
    TEST_CASE("referenced asset defaults to an empty portable path") {
        Salix::ReferencedAsset asset;
        CHECK(asset.path.empty());
    }

    // QA-006 teaching: JSON archive retains relative asset path text and spaces exactly, without path resolution.
    TEST_CASE("referenced asset JSON roundtrip preserves spaces and relative separators") {
        Salix::ReferencedAsset source;
        source.path = "Assets/My Textures/Hero Idle.png";
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ReferencedAsset restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.path == source.path);
    }

    // QA-006 teaching: Binary archive preserves UTF-8-compatible byte strings literally rather than recoding a disk filename.
    TEST_CASE("referenced asset binary roundtrip preserves UTF-8 path bytes") {
        Salix::ReferencedAsset source;
        source.path = "Assets/special-%23/hero.png";
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::ReferencedAsset restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.path == source.path);
    }

    // QA-006 teaching: Fresh RealmData has empty names/relative path/version, zero entities and no asset references.
    TEST_CASE("realm metadata defaults are empty with zero entities") {
        Salix::RealmData data;
        CHECK(data.realm_name.empty());
        CHECK(data.realm_file_path_relative.empty());
        CHECK(data.entity_count == 0);
        CHECK(data.engine_version.empty());
        CHECK(data.unique_referenced_assets.empty());
    }

    // QA-006 teaching: JSON roundtrip must retain all manifest metadata, entity count, engine version and ordered referenced paths.
    TEST_CASE("JSON roundtrip preserves complete realm manifest metadata") {
        Salix::RealmData source;
        source.realm_name = "Dungeon";
        source.realm_file_path_relative = "Assets/Scenes/Dungeon.realm";
        source.entity_count = 42;
        source.engine_version = "0.1.0-Alpha";
        source.unique_referenced_assets = {batch1047_asset("Assets/Textures/wall.png"), batch1047_asset("Assets/Audio/theme.ogg")};
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.realm_name == source.realm_name);
        CHECK(restored.realm_file_path_relative == source.realm_file_path_relative);
        CHECK(restored.entity_count == 42);
        CHECK(restored.engine_version == "0.1.0-Alpha");
        REQUIRE(restored.unique_referenced_assets.size() == 2);
        CHECK(restored.unique_referenced_assets[0].path == "Assets/Textures/wall.png");
        CHECK(restored.unique_referenced_assets[1].path == "Assets/Audio/theme.ogg");
    }

    // QA-006 teaching: Asset manifest retains deliberate duplicates and insertion order; this value class does not deduplicate.
    TEST_CASE("asset manifest preserves ordering and deliberate duplicate references") {
        Salix::RealmData source;
        source.unique_referenced_assets = {batch1047_asset("A.png"), batch1047_asset("B.png"), batch1047_asset("A.png")};
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        REQUIRE(restored.unique_referenced_assets.size() == 3);
        CHECK(restored.unique_referenced_assets[0].path == "A.png");
        CHECK(restored.unique_referenced_assets[1].path == "B.png");
        CHECK(restored.unique_referenced_assets[2].path == "A.png");
    }

    // QA-006 teaching: Binary persistence supports a large valid size_t entity count without narrowing to a smaller counter.
    TEST_CASE("binary persistence supports a large representable entity count") {
        Salix::RealmData source;
        source.entity_count = (std::numeric_limits<std::size_t>::max)() / 2;
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.entity_count == source.entity_count);
    }

    // QA-006 teaching: Decoding an empty asset list must replace stale destination references rather than merge them.
    TEST_CASE("empty asset list remains empty after JSON roundtrip") {
        Salix::RealmData source;
        source.realm_name = "Empty";
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        restored.unique_referenced_assets.push_back(batch1047_asset("stale.asset"));
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.realm_name == "Empty");
        CHECK(restored.unique_referenced_assets.empty());
    }

    // QA-006 teaching: Copying RealmData owns a separate vector of referenced asset values; later edits must be isolated.
    TEST_CASE("copying realm metadata keeps asset vectors independent") {
        Salix::RealmData original;
        original.realm_name = "Original";
        original.unique_referenced_assets.push_back(batch1047_asset("one.asset"));
        Salix::RealmData copy = original;
        copy.realm_name = "Copy";
        copy.unique_referenced_assets[0].path = "changed.asset";
        copy.unique_referenced_assets.push_back(batch1047_asset("two.asset"));
        CHECK(original.realm_name == "Original");
        REQUIRE(original.unique_referenced_assets.size() == 1);
        CHECK(original.unique_referenced_assets[0].path == "one.asset");
        CHECK(copy.unique_referenced_assets.size() == 2);
    }

    // QA-006 teaching: Binary deserialization replaces all pre-populated destination manifest fields with the archived state.
    TEST_CASE("binary deserialization replaces stale destination manifest values") {
        Salix::RealmData source;
        source.realm_name = "Fresh";
        source.realm_file_path_relative = "Fresh.realm";
        source.entity_count = 3;
        source.engine_version = "FreshEngine";
        source.unique_referenced_assets = {batch1047_asset("fresh.asset")};
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }

        Salix::RealmData destination;
        destination.realm_name = "Stale";
        destination.entity_count = 999;
        destination.unique_referenced_assets = {batch1047_asset("stale.asset"), batch1047_asset("old.asset")};
        { cereal::BinaryInputArchive in(stream); in(destination); }

        CHECK(destination.realm_name == "Fresh");
        CHECK(destination.realm_file_path_relative == "Fresh.realm");
        CHECK(destination.entity_count == 3);
        CHECK(destination.engine_version == "FreshEngine");
        REQUIRE(destination.unique_referenced_assets.size() == 1);
        CHECK(destination.unique_referenced_assets[0].path == "fresh.asset");
    }
}


TEST_SUITE("Salix::management::RealmDataBatch2047") {
    // QA-006 teaching: Copied ReferencedAsset path storage must be independent from subsequent source mutation.
    TEST_CASE("referenced asset copy owns independent path storage") {
        Salix::ReferencedAsset source = batch1047_asset("Assets/Textures/original.png");
        Salix::ReferencedAsset copy = source;
        copy.path = "Assets/Textures/copy.png";
        CHECK(source.path == "Assets/Textures/original.png");
        CHECK(copy.path == "Assets/Textures/copy.png");
    }

    // QA-006 teaching: Two new RealmData values do not share mutable strings or asset vectors.
    TEST_CASE("fresh realm data instances do not share manifest strings or asset vectors") {
        Salix::RealmData first;
        Salix::RealmData second;
        first.realm_name = "First";
        first.unique_referenced_assets.push_back(batch1047_asset("first.asset"));
        CHECK(second.realm_name.empty());
        CHECK(second.unique_referenced_assets.empty());
    }

    // QA-006 teaching: An explicitly empty asset path remains empty through JSON, even if a loader would later reject it.
    TEST_CASE("empty referenced asset path survives JSON persistence exactly") {
        Salix::ReferencedAsset source;
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::ReferencedAsset restored = batch1047_asset("stale.asset");
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.path.empty());
    }

    // QA-006 teaching: Maximum representable entity count roundtrips through binary archive without wrapping.
    TEST_CASE("binary persistence preserves maximum representable entity count") {
        Salix::RealmData source;
        source.entity_count = (std::numeric_limits<std::size_t>::max)();
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.entity_count == source.entity_count);
    }

    // QA-006 teaching: JSON manifest can carry both duplicate and empty asset-path entries in their original order.
    TEST_CASE("JSON manifest preserves duplicate and empty asset paths in original order") {
        Salix::RealmData source;
        source.unique_referenced_assets = {
            batch1047_asset("same.asset"), batch1047_asset(""), batch1047_asset("same.asset")
        };
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        REQUIRE(restored.unique_referenced_assets.size() == 3);
        CHECK(restored.unique_referenced_assets[0].path == "same.asset");
        CHECK(restored.unique_referenced_assets[1].path.empty());
        CHECK(restored.unique_referenced_assets[2].path == "same.asset");
    }

    // QA-006 teaching: Binary path values with punctuation and traversal-looking text remain literal data, not authorized file access.
    TEST_CASE("binary manifest preserves spaces punctuation and relative traversal text verbatim") {
        Salix::RealmData source;
        source.realm_file_path_relative = "../Scenes/My Realm #1.realm";
        source.unique_referenced_assets = {batch1047_asset("../Textures/My Hero #1.png")};
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.realm_file_path_relative == "../Scenes/My Realm #1.realm");
        REQUIRE(restored.unique_referenced_assets.size() == 1);
        CHECK(restored.unique_referenced_assets[0].path == "../Textures/My Hero #1.png");
    }

    // QA-006 teaching: Copy assignment deeply copies the complete asset vector rather than aliasing source entries.
    TEST_CASE("realm data copy assignment deep copies referenced asset vector") {
        Salix::RealmData source;
        source.realm_name = "Source";
        source.unique_referenced_assets = {batch1047_asset("one.asset"), batch1047_asset("two.asset")};
        Salix::RealmData destination;
        destination = source;
        source.unique_referenced_assets[0].path = "changed.asset";
        source.unique_referenced_assets.clear();
        CHECK(destination.realm_name == "Source");
        REQUIRE(destination.unique_referenced_assets.size() == 2);
        CHECK(destination.unique_referenced_assets[0].path == "one.asset");
        CHECK(destination.unique_referenced_assets[1].path == "two.asset");
    }

    // QA-006 teaching: Binary zero entity count replaces an older nonzero value in an existing destination.
    TEST_CASE("zero entity count from binary input replaces stale nonzero destination count") {
        Salix::RealmData source;
        source.entity_count = 0;
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RealmData destination;
        destination.entity_count = 9999;
        { cereal::BinaryInputArchive in(stream); in(destination); }
        CHECK(destination.entity_count == 0);
    }

    // QA-006 teaching: Engine version, Realm display name and relative file path are independent metadata fields.
    TEST_CASE("engine version realm name and file path remain independently mutable") {
        Salix::RealmData data;
        data.realm_name = "Realm A";
        data.realm_file_path_relative = "A.realm";
        data.engine_version = "Engine A";
        data.engine_version = "Engine B";
        CHECK(data.realm_name == "Realm A");
        CHECK(data.realm_file_path_relative == "A.realm");
        CHECK(data.engine_version == "Engine B");
    }

    // QA-006 teaching: Binary roundtrip still retains populated asset entries when other Realm metadata is empty.
    TEST_CASE("binary roundtrip preserves populated assets with otherwise empty realm metadata") {
        Salix::RealmData source;
        source.unique_referenced_assets = {batch1047_asset("only.asset")};
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.realm_name.empty());
        CHECK(restored.realm_file_path_relative.empty());
        CHECK(restored.engine_version.empty());
        CHECK(restored.entity_count == 0);
        REQUIRE(restored.unique_referenced_assets.size() == 1);
        CHECK(restored.unique_referenced_assets[0].path == "only.asset");
    }
}

TEST_SUITE("Salix::management::RealmDataBatch6447") {
    // QA-006 teaching: Parent path segments are stored literally by ReferencedAsset, not normalized by this structure.
    TEST_CASE("batch6447 referenced asset preserves parent traversal text verbatim") {
        const auto asset = batch1047_asset("../Assets/Texture6447.png");
        CHECK(asset.path == "../Assets/Texture6447.png");
    }

    // QA-006 teaching: After copying an asset path, editing source path must not change copy.
    TEST_CASE("batch6447 referenced asset copy remains independent after source mutation") {
        auto source = batch1047_asset("Source6447.asset");
        auto copy = source;
        source.path = "Changed6447.asset";
        CHECK(copy.path == "Source6447.asset");
    }

    // QA-006 teaching: All fresh manifest fields begin empty or zero, with no synthetic defaults.
    TEST_CASE("batch6447 fresh realm metadata fields begin empty with zero entity count") {
        const Salix::RealmData data;
        CHECK(data.realm_name.empty());
        CHECK(data.realm_file_path_relative.empty());
        CHECK(data.engine_version.empty());
        CHECK(data.entity_count == 0);
        CHECK(data.unique_referenced_assets.empty());
    }

    // QA-006 teaching: Editing one RealmData metadata field cannot silently overwrite the others.
    TEST_CASE("batch6447 realm metadata fields remain independently mutable") {
        Salix::RealmData data;
        data.realm_name = "Realm6447";
        data.realm_file_path_relative = "Realms/Realm6447.realm";
        data.engine_version = "Engine6447";
        data.entity_count = 64;
        CHECK(data.realm_name == "Realm6447");
        CHECK(data.realm_file_path_relative == "Realms/Realm6447.realm");
        CHECK(data.engine_version == "Engine6447");
        CHECK(data.entity_count == 64);
    }

    // QA-006 teaching: Vector insertion order and repeated paths remain visible in the authored manifest.
    TEST_CASE("batch6447 asset vector preserves duplicate paths and insertion order") {
        Salix::RealmData data;
        data.unique_referenced_assets = {
            batch1047_asset("same6447.asset"),
            batch1047_asset("other6447.asset"),
            batch1047_asset("same6447.asset")
        };
        REQUIRE(data.unique_referenced_assets.size() == 3);
        CHECK(data.unique_referenced_assets[0].path == "same6447.asset");
        CHECK(data.unique_referenced_assets[1].path == "other6447.asset");
        CHECK(data.unique_referenced_assets[2].path == "same6447.asset");
    }

    // QA-006 teaching: Clearing asset references must not change independently stored entity count.
    TEST_CASE("batch6447 clearing assets does not change entity count") {
        Salix::RealmData data;
        data.entity_count = 6447;
        data.unique_referenced_assets = {batch1047_asset("one.asset")};
        data.unique_referenced_assets.clear();
        CHECK(data.unique_referenced_assets.empty());
        CHECK(data.entity_count == 6447);
    }

    // QA-006 teaching: Signed-looking textual paths in JSON remain strings rather than numbers or traversal operations.
    TEST_CASE("batch6447 JSON roundtrip preserves signed-looking text paths verbatim") {
        Salix::RealmData source;
        source.realm_file_path_relative = "-6447/Realm.realm";
        source.unique_referenced_assets = {batch1047_asset("-6447/Asset.png")};
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored.realm_file_path_relative == "-6447/Realm.realm");
        REQUIRE(restored.unique_referenced_assets.size() == 1);
        CHECK(restored.unique_referenced_assets[0].path == "-6447/Asset.png");
    }

    // QA-006 teaching: Binary roundtrip preserves zero count alongside populated names and paths.
    TEST_CASE("batch6447 binary roundtrip preserves zero entity count with populated metadata") {
        Salix::RealmData source;
        source.realm_name = "Zero6447";
        source.entity_count = 0;
        source.engine_version = "Engine6447";
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(source); }
        Salix::RealmData restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored.realm_name == "Zero6447");
        CHECK(restored.entity_count == 0);
        CHECK(restored.engine_version == "Engine6447");
    }

    // QA-006 teaching: Assigning a source asset list must replace, not append to, a destination's existing entries.
    TEST_CASE("batch6447 assignment replaces populated asset vector with source ordering") {
        Salix::RealmData source;
        source.unique_referenced_assets = {
            batch1047_asset("A6447.asset"),
            batch1047_asset("B6447.asset")
        };
        Salix::RealmData destination;
        destination.unique_referenced_assets = {batch1047_asset("Old.asset")};
        destination = source;
        REQUIRE(destination.unique_referenced_assets.size() == 2);
        CHECK(destination.unique_referenced_assets[0].path == "A6447.asset");
        CHECK(destination.unique_referenced_assets[1].path == "B6447.asset");
    }

    // QA-006 teaching: Changing one copied referenced asset cannot mutate the original list's value storage.
    TEST_CASE("batch6447 copied realm asset storage remains independent after copy mutation") {
        Salix::RealmData source;
        source.unique_referenced_assets = {batch1047_asset("Source6447.asset")};
        Salix::RealmData copy = source;
        copy.unique_referenced_assets[0].path = "Copy6447.asset";
        CHECK(source.unique_referenced_assets[0].path == "Source6447.asset");
        CHECK(copy.unique_referenced_assets[0].path == "Copy6447.asset");
    }
}
