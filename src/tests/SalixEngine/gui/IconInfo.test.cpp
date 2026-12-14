// QA-006 teaching: IconInfo is a plain descriptor (opaque ImTextureID, owned path, ImGui draw size, UVs), not a texture owner.
// QA-006 teaching: Unusual dimensions, reversed/out-of-range UVs and traversal-looking paths are representable values only; real rendering and filesystem safety belong to consumers.
#include <doctest.h>
#include <Salix/gui/IconInfo.h>
#include <string>

TEST_SUITE("Salix::gui::IconInfoBatch1247") {
    // QA-006 teaching: Default constructed icons have no GPU texture and an empty path, so a missing registry entry can be represented safely.
    TEST_CASE("icon info defaults to no texture and empty path") {
        Salix::IconInfo icon;
        CHECK(icon.texture_id == static_cast<ImTextureID>(0));
        CHECK(icon.path.empty());
    }

    // QA-006 teaching: The default 16x16 draw size is UI presentation metadata and does not imply decoded texture dimensions.
    TEST_CASE("icon info defaults to sixteen pixel render size") {
        Salix::IconInfo icon;
        CHECK(icon.size.x == doctest::Approx(16.0f));
        CHECK(icon.size.y == doctest::Approx(16.0f));
    }

    // QA-006 teaching: Default UVs span the full normalized texture region, suitable for a non-atlased icon.
    TEST_CASE("icon info defaults to full texture UV range") {
        Salix::IconInfo icon;
        CHECK(icon.uv0.x == doctest::Approx(0.0f));
        CHECK(icon.uv0.y == doctest::Approx(0.0f));
        CHECK(icon.uv1.x == doctest::Approx(1.0f));
        CHECK(icon.uv1.y == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Setting texture ID/path must not overwrite independently stored size or UV fields.
    TEST_CASE("icon info texture assignment preserves all presentation fields") {
        Salix::IconInfo icon;
        icon.path = "icons/player.png";
        icon.texture_id = static_cast<ImTextureID>(42);
        CHECK(icon.texture_id == static_cast<ImTextureID>(42));
        CHECK(icon.path == "icons/player.png");
        CHECK(icon.size.x == doctest::Approx(16.0f));
        CHECK(icon.uv1.x == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Non-square sizes remain literal ImVec2 values; the descriptor must not force square icons.
    TEST_CASE("icon info accepts independent non-square render dimensions") {
        Salix::IconInfo icon;
        icon.size = ImVec2(32.0f, 18.0f);
        CHECK(icon.size.x == doctest::Approx(32.0f));
        CHECK(icon.size.y == doctest::Approx(18.0f));
        CHECK(icon.uv0.x == doctest::Approx(0.0f));
    }

    // QA-006 teaching: UV start/end coordinates support subregions such as sprite-sheet cells rather than only full-texture sampling.
    TEST_CASE("icon info sprite sheet UV coordinates preserve arbitrary subregion") {
        Salix::IconInfo icon;
        icon.uv0 = ImVec2(0.25f, 0.5f);
        icon.uv1 = ImVec2(0.75f, 0.875f);
        CHECK(icon.uv0.x == doctest::Approx(0.25f));
        CHECK(icon.uv0.y == doctest::Approx(0.5f));
        CHECK(icon.uv1.x == doctest::Approx(0.75f));
        CHECK(icon.uv1.y == doctest::Approx(0.875f));
    }

    // QA-006 teaching: Reversed UVs are intentionally permitted as descriptor data, enabling flips at the caller's discretion.
    TEST_CASE("icon info does not clamp reversed UV coordinates") {
        Salix::IconInfo icon;
        icon.uv0 = ImVec2(1.0f, 1.0f);
        icon.uv1 = ImVec2(0.0f, 0.0f);
        CHECK(icon.uv0.x == doctest::Approx(1.0f));
        CHECK(icon.uv1.x == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Copy construction must preserve the texture handle, owned path, dimensions and both UV corners as one snapshot.
    TEST_CASE("icon info copy construction preserves the complete descriptor") {
        Salix::IconInfo source;
        source.texture_id = static_cast<ImTextureID>(99);
        source.path = "icons/copied.png";
        source.size = ImVec2(24.0f, 30.0f);
        source.uv0 = ImVec2(0.1f, 0.2f);
        source.uv1 = ImVec2(0.8f, 0.9f);
        Salix::IconInfo copy(source);
        CHECK(copy.texture_id == source.texture_id);
        CHECK(copy.path == source.path);
        CHECK(copy.size.x == doctest::Approx(source.size.x));
        CHECK(copy.uv0.y == doctest::Approx(source.uv0.y));
        CHECK(copy.uv1.x == doctest::Approx(source.uv1.x));
    }

    // QA-006 teaching: Copying an IconInfo duplicates its string and value geometry, so edits to the copy cannot affect the original.
    TEST_CASE("icon info copied string and geometry state remain independent") {
        Salix::IconInfo source;
        source.path = "icons/original.png";
        source.size = ImVec2(16.0f, 16.0f);
        Salix::IconInfo copy = source;
        copy.path = "icons/copy.png";
        copy.size.x = 64.0f;
        CHECK(source.path == "icons/original.png");
        CHECK(source.size.x == doctest::Approx(16.0f));
        CHECK(copy.path == "icons/copy.png");
        CHECK(copy.size.x == doctest::Approx(64.0f));
    }

    // QA-006 teaching: A zero draw size is allowed here as data; the rendering backend decides how or whether to display it.
    TEST_CASE("icon info zero render size remains a representable descriptor state") {
        Salix::IconInfo icon;
        icon.size = ImVec2(0.0f, 0.0f);
        icon.texture_id = static_cast<ImTextureID>(7);
        CHECK(icon.size.x == doctest::Approx(0.0f));
        CHECK(icon.size.y == doctest::Approx(0.0f));
        CHECK(icon.texture_id == static_cast<ImTextureID>(7));
    }
}


TEST_SUITE("Salix::gui::IconInfoBatch2047") {
    // QA-006 teaching: Copy assignment replaces all descriptor fields, not only the texture pointer and path.
    TEST_CASE("copy assignment transfers every descriptor field") {
        Salix::IconInfo source; source.texture_id = static_cast<ImTextureID>(123); source.path = "icons/source.png";
        source.size = ImVec2(21.0f, 34.0f); source.uv0 = ImVec2(0.2f, 0.3f); source.uv1 = ImVec2(0.7f, 0.9f);
        Salix::IconInfo destination; destination = source;
        CHECK(destination.texture_id == source.texture_id); CHECK(destination.path == source.path);
        CHECK(destination.size.x == doctest::Approx(21.0f)); CHECK(destination.size.y == doctest::Approx(34.0f));
        CHECK(destination.uv0.x == doctest::Approx(0.2f)); CHECK(destination.uv1.y == doctest::Approx(0.9f));
    }
    // QA-006 teaching: Self-assignment is a no-op for all owned and scalar fields, preserving a valid descriptor.
    TEST_CASE("self assignment preserves complete icon descriptor") {
        Salix::IconInfo icon; icon.texture_id = static_cast<ImTextureID>(17); icon.path = "icons/self.png"; icon.size = ImVec2(3.0f, 4.0f);
        icon = icon; CHECK(icon.texture_id == static_cast<ImTextureID>(17)); CHECK(icon.path == "icons/self.png");
        CHECK(icon.size.x == doctest::Approx(3.0f)); CHECK(icon.size.y == doctest::Approx(4.0f));
    }
    // QA-006 teaching: std::string paths can retain embedded NUL bytes; this is not approval for handing them to native filename APIs.
    TEST_CASE("icon path preserves embedded null bytes as owned string data") {
        Salix::IconInfo icon; icon.path = std::string("icon\0sheet.png", 14); CHECK(icon.path.size() == 14); CHECK(icon.path[4] == '\0');
    }
    // QA-006 teaching: UTF-8 text must be preserved byte-for-byte while texture identity is unaffected.
    TEST_CASE("icon path preserves UTF8 bytes without changing texture identity") {
        Salix::IconInfo icon; icon.texture_id = static_cast<ImTextureID>(88); icon.path = u8"icons/世界/icon.png";
        CHECK(icon.path == u8"icons/世界/icon.png"); CHECK(icon.texture_id == static_cast<ImTextureID>(88));
    }
    // QA-006 teaching: Negative draw dimensions are kept in metadata rather than silently clamped to zero.
    TEST_CASE("negative render dimensions remain representable without clamping") {
        Salix::IconInfo icon; icon.size = ImVec2(-16.0f, -32.0f);
        CHECK(icon.size.x == doctest::Approx(-16.0f)); CHECK(icon.size.y == doctest::Approx(-32.0f));
    }
    // QA-006 teaching: UV coordinates outside [0,1] can be stored, leaving clamp/repeat policy to the renderer and sampler.
    TEST_CASE("UV coordinates outside normalized range remain representable") {
        Salix::IconInfo icon; icon.uv0 = ImVec2(-0.5f, 1.5f); icon.uv1 = ImVec2(2.0f, -1.0f);
        CHECK(icon.uv0.x == doctest::Approx(-0.5f)); CHECK(icon.uv0.y == doctest::Approx(1.5f));
        CHECK(icon.uv1.x == doctest::Approx(2.0f)); CHECK(icon.uv1.y == doctest::Approx(-1.0f));
    }
    // QA-006 teaching: Changing the lower UV corner does not automatically move the upper corner.
    TEST_CASE("mutating lower UV bound does not implicitly alter upper bound") {
        Salix::IconInfo icon; icon.uv0 = ImVec2(0.4f, 0.6f);
        CHECK(icon.uv1.x == doctest::Approx(1.0f)); CHECK(icon.uv1.y == doctest::Approx(1.0f));
    }
    // QA-006 teaching: Editing path, size or UV must not alter opaque texture identity or imply ownership transfer.
    TEST_CASE("texture identity survives independent path size and UV edits") {
        Salix::IconInfo icon; icon.texture_id = static_cast<ImTextureID>(999); icon.path = "changed.png";
        icon.size = ImVec2(100.0f, 50.0f); icon.uv0 = ImVec2(0.1f, 0.2f); icon.uv1 = ImVec2(0.3f, 0.4f);
        CHECK(icon.texture_id == static_cast<ImTextureID>(999));
    }
    // QA-006 teaching: Later mutations to a source cannot change values already copy-assigned into another descriptor.
    TEST_CASE("later source mutations do not affect an already copy assigned descriptor") {
        Salix::IconInfo source; source.path = "before.png"; source.size = ImVec2(10.0f, 20.0f);
        Salix::IconInfo destination; destination = source; source.path = "after.png"; source.size.x = 99.0f;
        CHECK(destination.path == "before.png"); CHECK(destination.size.x == doctest::Approx(10.0f)); CHECK(destination.size.y == doctest::Approx(20.0f));
    }
    // QA-006 teaching: Zero texture handle and custom presentation metadata can coexist, distinguishing unbound resource from shape.
    TEST_CASE("zero texture handle may coexist with nondefault presentation metadata") {
        Salix::IconInfo icon; icon.texture_id = static_cast<ImTextureID>(0); icon.path = "metadata-only.png";
        icon.size = ImVec2(48.0f, 24.0f); icon.uv0 = ImVec2(0.25f, 0.25f);
        CHECK(icon.texture_id == static_cast<ImTextureID>(0)); CHECK(icon.path == "metadata-only.png");
        CHECK(icon.size.x == doctest::Approx(48.0f)); CHECK(icon.uv0.x == doctest::Approx(0.25f));
    }
}

TEST_SUITE("Salix::gui::IconInfoBatch6547") {
    // QA-006 teaching: Changing width alone must preserve height and untouched UV defaults.
    TEST_CASE("batch6547 changing width leaves height and UV defaults untouched") {
        Salix::IconInfo icon;
        icon.size.x = 65.0f;
        CHECK(icon.size.x == doctest::Approx(65.0f));
        CHECK(icon.size.y == doctest::Approx(16.0f));
        CHECK(icon.uv0.x == doctest::Approx(0.0f));
        CHECK(icon.uv1.x == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Changing height alone must preserve width and UV defaults.
    TEST_CASE("batch6547 changing height leaves width and UV defaults untouched") {
        Salix::IconInfo icon;
        icon.size.y = 47.0f;
        CHECK(icon.size.x == doctest::Approx(16.0f));
        CHECK(icon.size.y == doctest::Approx(47.0f));
        CHECK(icon.uv0.y == doctest::Approx(0.0f));
        CHECK(icon.uv1.y == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Changing lower UV components must not rewrite upper components.
    TEST_CASE("batch6547 lower UV mutation never alters upper UV") {
        Salix::IconInfo icon;
        icon.uv0 = ImVec2(0.65f, 0.47f);
        CHECK(icon.uv1.x == doctest::Approx(1.0f));
        CHECK(icon.uv1.y == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Changing upper UV components must not rewrite lower components.
    TEST_CASE("batch6547 upper UV mutation never alters lower UV") {
        Salix::IconInfo icon;
        icon.uv1 = ImVec2(0.65f, 0.47f);
        CHECK(icon.uv0.x == doctest::Approx(0.0f));
        CHECK(icon.uv0.y == doctest::Approx(0.0f));
    }

    // QA-006 teaching: Spaces, punctuation and parent-traversal text are copied literally, not resolved or validated here.
    TEST_CASE("batch6547 path preserves spaces punctuation and traversal text") {
        Salix::IconInfo icon;
        icon.path = "../My Icons/Icon #6547.png";
        CHECK(icon.path == "../My Icons/Icon #6547.png");
    }

    // QA-006 teaching: Updating the opaque texture handle must leave textual path, geometry and UVs unchanged.
    TEST_CASE("batch6547 texture handle mutation leaves path geometry and UV untouched") {
        Salix::IconInfo icon;
        icon.path = "icon6547.png";
        icon.size = ImVec2(65.0f, 47.0f);
        icon.texture_id = static_cast<ImTextureID>(6547);
        CHECK(icon.path == "icon6547.png");
        CHECK(icon.size.x == doctest::Approx(65.0f));
        CHECK(icon.size.y == doctest::Approx(47.0f));
        CHECK(icon.uv0.x == doctest::Approx(0.0f));
        CHECK(icon.uv1.x == doctest::Approx(1.0f));
    }

    // QA-006 teaching: Copy construction must produce separately owned string storage so renaming the copy cannot rename the source.
    TEST_CASE("batch6547 copy construction owns independent path storage") {
        Salix::IconInfo source;
        source.path = "Source6547.png";
        Salix::IconInfo copy(source);
        copy.path = "Copy6547.png";
        CHECK(source.path == "Source6547.png");
        CHECK(copy.path == "Copy6547.png");
    }

    // QA-006 teaching: Copy assignment must produce separate geometry values so changing destination cannot deform source.
    TEST_CASE("batch6547 copy assignment owns independent geometry storage") {
        Salix::IconInfo source;
        source.size = ImVec2(65.0f, 47.0f);
        Salix::IconInfo destination;
        destination = source;
        destination.size.x = 99.0f;
        CHECK(source.size.x == doctest::Approx(65.0f));
        CHECK(destination.size.x == doctest::Approx(99.0f));
        CHECK(destination.size.y == doctest::Approx(47.0f));
    }

    // QA-006 teaching: Assigning a descriptor to itself must leave texture ID, path and UV data intact.
    TEST_CASE("batch6547 self assignment preserves texture path and UV descriptor") {
        Salix::IconInfo icon;
        icon.texture_id = static_cast<ImTextureID>(6547);
        icon.path = "Self6547.png";
        icon.uv0 = ImVec2(0.1f, 0.2f);
        icon.uv1 = ImVec2(0.8f, 0.9f);
        icon = icon;
        CHECK(icon.texture_id == static_cast<ImTextureID>(6547));
        CHECK(icon.path == "Self6547.png");
        CHECK(icon.uv0.x == doctest::Approx(0.1f));
        CHECK(icon.uv1.y == doctest::Approx(0.9f));
    }

    // QA-006 teaching: A descriptor may retain a nonempty path with zero size and zero handle, useful for later resource acquisition.
    TEST_CASE("batch6547 zero size and zero texture may coexist with nonempty path") {
        Salix::IconInfo icon;
        icon.texture_id = static_cast<ImTextureID>(0);
        icon.path = "Metadata6547.png";
        icon.size = ImVec2(0.0f, 0.0f);
        CHECK(icon.texture_id == static_cast<ImTextureID>(0));
        CHECK(icon.path == "Metadata6547.png");
        CHECK(icon.size.x == doctest::Approx(0.0f));
        CHECK(icon.size.y == doctest::Approx(0.0f));
    }
}
