// QA-006: EngineInfo exposes an exported static compatibility token, currently 0.1.0-Alpha.
// QA-006: The repeated batch cases deliberately pin string shape, pointer/reference identity and copy isolation across the DLL interface.
// QA-006 boundary: These tests verify the declared compatibility value, not software-release readiness or semantic-version parsing of arbitrary inputs.
// =================================================================================
// Filename:    src/Tests/SalixEngine/core/EngineInfo.test.cpp
// Description: Contains unit tests for EngineInfo the functions.
// ================================================================================= 

#include <doctest.h>
#include <Salix/core/EngineInfo.h>
#include <string>
#include <algorithm>

TEST_SUITE("Salix::core::EngineInfo") {
    // QA-006 contract: The API's public version token must match the engine's published constant, not a caller-supplied fallback.
    TEST_CASE("get_engine_version returns correct version string") {
        // ARRANGE
        // The expected version string is defined in EngineInfo.cpp
        const std::string expected_version = "0.1.0-Alpha";

        // ACT
        const std::string actual_version = Salix::EngineInfo::get_engine_version();

        // ASSERT
        CHECK(actual_version == expected_version);
    }
}

// Additional stable contracts for the 847+ coverage batch.
TEST_SUITE("Salix::core::EngineInfoBatch847") {
    // QA-006 contract: Repeated accessor calls return the same static string reference, avoiding unnecessary copies across API boundaries.
    TEST_CASE("engine version accessor returns the same static string object on every call") {
        const auto& a=Salix::EngineInfo::get_engine_version(); const auto& b=Salix::EngineInfo::get_engine_version(); CHECK(&a==&b);
    }

    // QA-006 contract: Empty metadata would prevent useful version reporting; the exported token must contain text.
    TEST_CASE("engine version metadata is nonempty") {
        CHECK_FALSE(Salix::EngineInfo::get_engine_version().empty());
    }

    // QA-006 contract: The first semantic component must be numeric so users can identify a major version.
    TEST_CASE("engine version begins with a numeric major component") {
        const auto& v=Salix::EngineInfo::get_engine_version(); REQUIRE_FALSE(v.empty()); CHECK(v.front()>='0'); CHECK(v.front()<='9');
    }

    // QA-006 contract: Two dot separators indicate the three expected numeric core version components.
    TEST_CASE("engine version contains two numeric component separators") {
        const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(std::count(v.begin(),v.end(),'.')==2);
    }

    // QA-006 contract: A prerelease delimiter separates version core from the current Alpha label.
    TEST_CASE("engine version contains an explicit prerelease separator") {
        CHECK(Salix::EngineInfo::get_engine_version().find('-')!=std::string::npos);
    }

    // QA-006 contract: Whitespace in a compatibility token risks divergent comparison or parsing and must be absent.
    TEST_CASE("engine version has no whitespace characters") {
        const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.find(' ')==std::string::npos); CHECK(v.find('\t')==std::string::npos); CHECK(v.find('\n')==std::string::npos);
    }

    // QA-006 contract: The exact Alpha spelling is pinned for binary metadata/reporting compatibility.
    TEST_CASE("engine version preserves alpha prerelease spelling") {
        const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.find("Alpha")!=std::string::npos);
    }

    // QA-006 contract: An independently copied version string must not grant mutation access to exported static state.
    TEST_CASE("copying engine version text cannot mutate static metadata") {
        std::string copy=Salix::EngineInfo::get_engine_version(); copy[0]='9'; CHECK(Salix::EngineInfo::get_engine_version()=="0.1.0-Alpha"); CHECK(copy!="0.1.0-Alpha");
    }

    // QA-006 contract: Repeated reads cannot silently change the token's byte length during a process lifetime.
    TEST_CASE("engine version length remains stable across repeated access") {
        const auto size=Salix::EngineInfo::get_engine_version().size(); for(int i=0;i<8;++i) CHECK(Salix::EngineInfo::get_engine_version().size()==size);
    }

    // QA-006 contract: The major/minor/patch prefix remains the expected three-component value.
    TEST_CASE("engine version semantic components retain expected major minor and patch prefix") {
        const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.rfind("0.1.0",0)==0); CHECK(v.substr(0,5)=="0.1.0");
    }
}

TEST_SUITE("Salix::core::EngineInfoBatch3247") {
 // QA-006 contract: An exact token comparison guards accidental public metadata changes between checkpoints.
 TEST_CASE("batch3247 engine version remains exact public compatibility string") { CHECK(Salix::EngineInfo::get_engine_version()=="0.1.0-Alpha"); }
 // QA-006 contract: The semantic dots and prerelease dash must remain in their expected positions.
 TEST_CASE("batch3247 semantic version delimiters occupy expected positions") { const auto& v=Salix::EngineInfo::get_engine_version(); REQUIRE(v.size()>=6); CHECK(v[1]=='.'); CHECK(v[3]=='.'); CHECK(v[5]=='-'); }
 // QA-006 contract: Major version zero is a deliberate part of the current compatibility identifier.
 TEST_CASE("batch3247 major component is zero") { const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.substr(0,1)=="0"); }
 // QA-006 contract: Minor version one must remain unchanged when accessing the static token.
 TEST_CASE("batch3247 minor component is one") { const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.substr(2,1)=="1"); }
 // QA-006 contract: Patch version zero is part of the publicly reported semver core.
 TEST_CASE("batch3247 patch component is zero") { const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.substr(4,1)=="0"); }
 // QA-006 contract: The prerelease component must remain exactly Alpha, not silently lowercase or renamed.
 TEST_CASE("batch3247 prerelease component is exactly Alpha") { const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.substr(v.find('-')+1)=="Alpha"); }
 // QA-006 contract: Repeating the accessor must expose the same underlying C-string storage.
 TEST_CASE("batch3247 repeated accessor returns identical c string storage") { const auto& a=Salix::EngineInfo::get_engine_version(); const auto& b=Salix::EngineInfo::get_engine_version(); CHECK(a.c_str()==b.c_str()); }
 // QA-006 contract: Embedded NUL would truncate consumers using c_str; no such byte may occur within the token.
 TEST_CASE("batch3247 version metadata contains no embedded null characters") { const auto& v=Salix::EngineInfo::get_engine_version(); CHECK(v.find('\0')==std::string::npos); }
 // QA-006 contract: Changing a local mutable copy must never alter the exported immutable string.
 TEST_CASE("batch3247 mutable copy cannot alter static version reference") { std::string copy=Salix::EngineInfo::get_engine_version(); copy.replace(0,5,"9.9.9"); CHECK(copy=="9.9.9-Alpha"); CHECK(Salix::EngineInfo::get_engine_version()=="0.1.0-Alpha"); }
 // QA-006 contract: Both accessor observations must refer to the very same static object.
 TEST_CASE("batch3247 repeated access preserves exact reference address") { const std::string* p=&Salix::EngineInfo::get_engine_version(); for(int i=0;i<16;++i) CHECK(&Salix::EngineInfo::get_engine_version()==p); }
}

TEST_SUITE("Salix::core::EngineInfoBatch4047") {
    // QA-006 contract: The current token has a fixed complete byte count used by compatibility checks.
    TEST_CASE("batch4047 public version string has expected complete length") {
        CHECK(Salix::EngineInfo::get_engine_version().size() == 11);
    }

    // QA-006 contract: The first and final characters pin both numeric core and prerelease suffix.
    TEST_CASE("batch4047 public version begins at major digit and ends at prerelease suffix") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        REQUIRE_FALSE(version.empty());
        CHECK(version.front() == '0');
        CHECK(version.back() == 'a');
    }

    // QA-006 contract: Only one dash may split core and Alpha prerelease in this narrow public format.
    TEST_CASE("batch4047 public version contains exactly one prerelease separator") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(std::count(version.begin(), version.end(), '-') == 1);
    }

    // QA-006 contract: Alpha must start immediately after the single prerelease delimiter.
    TEST_CASE("batch4047 Alpha prerelease begins immediately after separator") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        const auto separator = version.find('-');
        REQUIRE(separator != std::string::npos);
        CHECK(version.substr(separator + 1) == "Alpha");
    }

    // QA-006 contract: The semantic core must remain exactly 0.1.0 before any suffix.
    TEST_CASE("batch4047 semantic core is exactly zero one zero") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        const auto separator = version.find('-');
        REQUIRE(separator != std::string::npos);
        CHECK(version.substr(0, separator) == "0.1.0");
    }

    // QA-006 contract: A version identifier must not accidentally contain a filesystem separator.
    TEST_CASE("batch4047 version token contains no path separators") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version.find('/') == std::string::npos);
        CHECK(version.find('\\') == std::string::npos);
    }

    // QA-006 contract: C-string data pointers from repeated reads must identify one stable exported allocation.
    TEST_CASE("batch4047 repeated data pointers share the static version storage") {
        const auto& first = Salix::EngineInfo::get_engine_version();
        const auto& second = Salix::EngineInfo::get_engine_version();
        CHECK(first.data() == second.data());
    }

    // QA-006 contract: Appending to a local copy must not affect static metadata.
    TEST_CASE("batch4047 appending to a copied version cannot change static metadata") {
        std::string copy = Salix::EngineInfo::get_engine_version();
        copy += "-local";
        CHECK(copy == "0.1.0-Alpha-local");
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: The core contains exactly three numeric components separated by dots.
    TEST_CASE("batch4047 version contains three numeric semantic components") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version[0] == '0');
        CHECK(version[2] == '1');
        CHECK(version[4] == '0');
    }

    // QA-006 contract: Repeated calls must return byte-identical token data even across many observations.
    TEST_CASE("batch4047 repeated accessor remains byte identical across many reads") {
        const std::string snapshot = Salix::EngineInfo::get_engine_version();
        for (int i = 0; i < 32; ++i) {
            CHECK(Salix::EngineInfo::get_engine_version() == snapshot);
        }
    }
}

TEST_SUITE("Salix::core::EngineInfoBatch4847") {
    // QA-006 contract: The accessor must return the exported version_id string object, not a separate value-equal copy.
    TEST_CASE("batch4847 accessor reference is exactly the exported version_id object") {
        CHECK(&Salix::EngineInfo::get_engine_version() == &Salix::EngineInfo::version_id);
    }

    // QA-006 contract: Character data returned by the accessor must alias the exported constant's C-string.
    TEST_CASE("batch4847 accessor data pointer is exactly exported version_id character storage") {
        CHECK(Salix::EngineInfo::get_engine_version().data() == Salix::EngineInfo::version_id.data());
    }

    // QA-006 contract: The semantic 0.1.0 core occupies five characters before the dash.
    TEST_CASE("batch4847 semantic core occupies exactly five characters before prerelease separator") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        const auto dash = version.find('-');
        REQUIRE(dash != std::string::npos);
        CHECK(dash == 5);
        CHECK(version.substr(0, dash).size() == 5);
    }

    // QA-006 contract: The current Alpha prerelease suffix consists of five alphabetic characters.
    TEST_CASE("batch4847 prerelease suffix occupies exactly five alphabetic characters") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        const auto dash = version.find('-');
        REQUIRE(dash != std::string::npos);
        CHECK(version.substr(dash + 1).size() == 5);
        CHECK(version.substr(dash + 1) == "Alpha");
    }

    // QA-006 contract: The compatibility token contains the three digits 0, 1 and 0, not an arbitrary numeric payload.
    TEST_CASE("batch4847 version contains exactly three numeric characters") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        const auto digits = std::count_if(version.begin(), version.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        CHECK(digits == 3);
    }

    // QA-006 contract: The uppercase A is the only uppercase ASCII letter in this exact version spelling.
    TEST_CASE("batch4847 version contains exactly one uppercase ASCII character") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        const auto uppercase = std::count_if(version.begin(), version.end(), [](char ch) { return ch >= 'A' && ch <= 'Z'; });
        CHECK(uppercase == 1);
    }

    // QA-006 contract: Unexpected slash, colon or URI separators would violate its role as a plain version token.
    TEST_CASE("batch4847 version contains no path or URI delimiter characters") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version.find('/') == std::string::npos);
        CHECK(version.find('\\') == std::string::npos);
        CHECK(version.find(':') == std::string::npos);
    }

    // QA-006 contract: Ordinary string comparison of the public token must reproduce the exact compatibility value.
    TEST_CASE("batch4847 exact compatibility token compares equal through std string compare") {
        CHECK(Salix::EngineInfo::get_engine_version().compare("0.1.0-Alpha") == 0);
    }

    // QA-006 contract: Appending to a temporary copy must not change the exported token's data pointer.
    TEST_CASE("batch4847 appending to a mutable copy leaves exported static data pointer unchanged") {
        const auto* before = Salix::EngineInfo::get_engine_version().data();
        std::string copy = Salix::EngineInfo::get_engine_version();
        copy += "+batch4847";
        CHECK(copy == "0.1.0-Alpha+batch4847");
        CHECK(Salix::EngineInfo::get_engine_version().data() == before);
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: Character-wise iteration must reconstruct the entire exact reported version.
    TEST_CASE("batch4847 forward iteration reconstructs exact public compatibility token") {
        std::string reconstructed;
        for (const char ch : Salix::EngineInfo::get_engine_version()) reconstructed.push_back(ch);
        CHECK(reconstructed == "0.1.0-Alpha");
    }
}

TEST_SUITE("Salix::core::EngineInfoBatch5247") {
    // QA-006 contract: The published version token must remain the expected compatibility string across batch boundaries.
    TEST_CASE("batch5247 compatibility token remains exact") {
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: All punctuation indices are fixed so consumers do not see an altered token shape.
    TEST_CASE("batch5247 compatibility token contains expected punctuation positions") {
        const auto& v = Salix::EngineInfo::get_engine_version();
        REQUIRE(v.size() == 11);
        CHECK(v[1] == '.');
        CHECK(v[3] == '.');
        CHECK(v[5] == '-');
    }

    // QA-006 contract: Removing the prerelease suffix must leave the exact 0.1.0 core.
    TEST_CASE("batch5247 semantic core compares exactly against zero one zero") {
        const auto& v = Salix::EngineInfo::get_engine_version();
        CHECK(v.compare(0, 5, "0.1.0") == 0);
    }

    // QA-006 contract: The suffix after dash must remain exactly Alpha.
    TEST_CASE("batch5247 prerelease suffix compares exactly against Alpha") {
        const auto& v = Salix::EngineInfo::get_engine_version();
        CHECK(v.compare(6, 5, "Alpha") == 0);
    }

    // QA-006 contract: ASCII whitespace would make the printed metadata ambiguous and must not appear.
    TEST_CASE("batch5247 version contains no ASCII whitespace") {
        const auto& v = Salix::EngineInfo::get_engine_version();
        CHECK(v.find_first_of(" \t\r\n") == std::string::npos);
    }

    // QA-006 contract: Path and URI delimiters do not belong in this simple semantic version string.
    TEST_CASE("batch5247 version contains no path or URI delimiters") {
        const auto& v = Salix::EngineInfo::get_engine_version();
        CHECK(v.find('/') == std::string::npos);
        CHECK(v.find('\\') == std::string::npos);
        CHECK(v.find(':') == std::string::npos);
    }

    // QA-006 contract: Exactly two dots and one dash must delimit the token's components.
    TEST_CASE("batch5247 version contains exactly two dots and one dash") {
        const auto& v = Salix::EngineInfo::get_engine_version();
        CHECK(std::count(v.begin(), v.end(), '.') == 2);
        CHECK(std::count(v.begin(), v.end(), '-') == 1);
    }

    // QA-006 contract: The current core contains exactly three numeric ASCII characters.
    TEST_CASE("batch5247 version contains exactly three numeric characters") {
        const auto& v = Salix::EngineInfo::get_engine_version();
        const auto digits = std::count_if(v.begin(), v.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        CHECK(digits == 3);
    }

    // QA-006 contract: Erasing a local copy must never erase the exported constant.
    TEST_CASE("batch5247 mutable erased copy never changes exported metadata") {
        std::string copy = Salix::EngineInfo::get_engine_version();
        copy.erase();
        CHECK(copy.empty());
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: The accessor must still refer to the same exported static string object.
    TEST_CASE("batch5247 accessor and exported version object remain the same static string") {
        CHECK(&Salix::EngineInfo::get_engine_version() == &Salix::EngineInfo::version_id);
        CHECK(Salix::EngineInfo::get_engine_version().c_str() == Salix::EngineInfo::version_id.c_str());
    }
}

TEST_SUITE("Salix::core::EngineInfoBatch5647") {
    // QA-006 contract: The complete current compatibility token remains an exact-match invariant.
    TEST_CASE("batch5647 compatibility token remains exact public value") {
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: The public token remains eleven bytes for the current ASCII spelling.
    TEST_CASE("batch5647 compatibility token length remains eleven bytes") {
        CHECK(Salix::EngineInfo::get_engine_version().size() == 11);
    }

    // QA-006 contract: Delimiters must remain on the boundaries between version components.
    TEST_CASE("batch5647 punctuation remains at semantic version boundaries") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        REQUIRE(version.size() == 11);
        CHECK(version[1] == '.');
        CHECK(version[3] == '.');
        CHECK(version[5] == '-');
    }

    // QA-006 contract: The current semantic core is exactly major 0, minor 1, patch 0.
    TEST_CASE("batch5647 semantic core remains zero one zero") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version.substr(0, 5) == "0.1.0");
    }

    // QA-006 contract: The suffix value must remain Alpha regardless of calling context.
    TEST_CASE("batch5647 prerelease suffix remains Alpha") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version.substr(6) == "Alpha");
    }

    // QA-006 contract: Reference identity must hold for accessor and exported version object.
    TEST_CASE("batch5647 accessor returns exported static version object by reference") {
        CHECK(&Salix::EngineInfo::get_engine_version() == &Salix::EngineInfo::version_id);
    }

    // QA-006 contract: Storage identity must hold across repeated reads, not just string value equality.
    TEST_CASE("batch5647 repeated access shares exact character storage") {
        const auto& first = Salix::EngineInfo::get_engine_version();
        const auto& second = Salix::EngineInfo::get_engine_version();
        CHECK(first.data() == second.data());
        CHECK(first.c_str() == second.c_str());
    }

    // QA-006 contract: Replacing a caller copy cannot mutate the exported shared token.
    TEST_CASE("batch5647 mutable replacement of copied token never affects static version") {
        std::string copy = Salix::EngineInfo::get_engine_version();
        copy.replace(0, 5, "9.9.9");
        CHECK(copy == "9.9.9-Alpha");
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: Whitespace, slash and URI separator exclusions keep the reported token unambiguous.
    TEST_CASE("batch5647 version contains no whitespace or path delimiter characters") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version.find_first_of(" \t\r\n/\\:") == std::string::npos);
    }

    // QA-006 contract: Digit and letter counts catch unexpected inserted or removed characters.
    TEST_CASE("batch5647 numeric and alphabetic character counts remain stable") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        const auto digits = std::count_if(version.begin(), version.end(), [](char ch) { return ch >= '0' && ch <= '9'; });
        const auto letters = std::count_if(version.begin(), version.end(), [](char ch) {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
        });
        CHECK(digits == 3);
        CHECK(letters == 5);
    }
}

TEST_SUITE("Salix::core::EngineInfoBatch6347") {
    // QA-006 contract: The leading major digit and trailing Alpha suffix delimit the expected complete version.
    TEST_CASE("batch6347 version begins with semantic major digit and ends with Alpha suffix") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        REQUIRE_FALSE(version.empty());
        CHECK(version.front() == '0');
        CHECK(version.back() == 'a');
    }

    // QA-006 contract: The three core digits must remain at their public semantic component positions.
    TEST_CASE("batch6347 semantic core digit positions remain zero one zero") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        REQUIRE(version.size() >= 5);
        CHECK(version[0] == '0');
        CHECK(version[2] == '1');
        CHECK(version[4] == '0');
    }

    // QA-006 contract: The dash must begin directly after the five-character semantic core.
    TEST_CASE("batch6347 prerelease marker begins immediately after semantic core") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version.find("-Alpha") == 5);
    }

    // QA-006 contract: Alpha begins at its expected first suffix byte after the dash.
    TEST_CASE("batch6347 Alpha token begins at byte six") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(version.find("Alpha") == 6);
    }

    // QA-006 contract: An embedded NUL must not truncate consumer-visible token text.
    TEST_CASE("batch6347 version contains no embedded null byte") {
        const auto& version = Salix::EngineInfo::get_engine_version();
        CHECK(std::find(version.begin(), version.end(), '\0') == version.end());
    }

    // QA-006 contract: All five suffix bytes must be alphabetic ASCII to preserve the current prerelease spelling.
    TEST_CASE("batch6347 every prerelease suffix character is alphabetic ASCII") {
        const auto suffix = Salix::EngineInfo::get_engine_version().substr(6);
        REQUIRE(suffix == "Alpha");
        CHECK(std::all_of(suffix.begin(), suffix.end(), [](char ch) {
            return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z');
        }));
    }

    // QA-006 contract: Appending to a local copy tests isolation from the underlying static value.
    TEST_CASE("batch6347 copied version may append text without mutating exported metadata") {
        std::string copy = Salix::EngineInfo::get_engine_version();
        copy += "-Local";
        CHECK(copy == "0.1.0-Alpha-Local");
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: Clearing the suffix in a local copy must not affect the static value.
    TEST_CASE("batch6347 copied version may clear suffix without mutating exported metadata") {
        std::string copy = Salix::EngineInfo::get_engine_version();
        copy.resize(5);
        CHECK(copy == "0.1.0");
        CHECK(Salix::EngineInfo::get_engine_version() == "0.1.0-Alpha");
    }

    // QA-006 contract: The reference address from repeated accessor calls must be identical.
    TEST_CASE("batch6347 accessor reference remains identical across repeated observations") {
        const auto& first = Salix::EngineInfo::get_engine_version();
        const auto& second = Salix::EngineInfo::get_engine_version();
        CHECK(&first == &second);
        CHECK(first.data() == second.data());
    }

    // QA-006 contract: The exported object and accessor must expose the same complete token for callers.
    TEST_CASE("batch6347 exported version object and accessor expose identical complete value") {
        CHECK(Salix::EngineInfo::version_id == Salix::EngineInfo::get_engine_version());
        CHECK(Salix::EngineInfo::version_id.size() == Salix::EngineInfo::get_engine_version().size());
    }
}
