// QA-006: SimpleGuid wraps an unsigned 64-bit ID. Zero is the invalid sentinel; generate() reads/increments a process-wide counter starting at one, while from_value() and invalid() create value wrappers WITHOUT consuming or reserving generator IDs.
// update_next_id(highest_known_id) advances the counter only when needed so loaded/persisted IDs are not regenerated. The test-only reset_counter_for_testing intentionally mutates global state; these tests rely on explicit reset and must not be mistaken for concurrency/thread-safety or overflow verification.
// Copies, ordered sets and std::hash operate on numeric ID equality/unsigned ordering; Cereal JSON/Binary persist the uint64_t ID without linking to any Entity or incrementing the generator. High-bit IDs must not be truncated or compared as signed ints.
// =================================================================================
// Filename:    src/Tests/SalixEngine/core/SimpleGuid.test.cpp
// Description: Contains unit tests for the SimpleGuid functions.
// ================================================================================= 
#include <doctest.h>
#include <Salix/core/SimpleGuid.h> // The class we are testing
#include <cereal/archives/json.hpp> // For the JSON archive
#include <sstream>                  // For std::stringstream

TEST_SUITE("Salix::core::SimpleGuid") {
    // QA-006 teaching: Explicit vs generated ID construction — Explicit construction stores the requested uint64_t exactly rather than invoking the generator.
    TEST_CASE("constructors") {
        Salix::SimpleGuid guid_1;
        
        CHECK(guid_1.get_value() == 0);
        SUBCASE("from_value") {
            Salix::SimpleGuid guid_2 = Salix::SimpleGuid::from_value(2);
            CHECK(guid_2.is_valid());
            CHECK_FALSE(guid_2 == Salix::SimpleGuid::invalid());
        }
    }
    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("update_next_id correctly manages the counter") {
        
        SUBCASE("fast-forwards the counter when the new ID is higher") {
            Salix::SimpleGuid::reset_counter_for_testing(); // Reset state
            Salix::SimpleGuid::generate(); // Next is 2

            Salix::SimpleGuid::update_next_id(100);

            CHECK(Salix::SimpleGuid::generate().get_value() == 101);
        }

        SUBCASE("ignores a lower ID value") {
            Salix::SimpleGuid::reset_counter_for_testing(); // Reset state
            Salix::SimpleGuid::generate(); // Next is 2
            Salix::SimpleGuid::generate(); // Next is 3
            Salix::SimpleGuid::generate(); // Next is 4

            Salix::SimpleGuid::update_next_id(2);

            CHECK(Salix::SimpleGuid::generate().get_value() == 4);
        }
    }
    // QA-006 teaching: Process-wide sequential generation — generate() returns a fresh nonzero ID and increments the shared next_id_counter; ordered calls must be distinct and increasing.
    TEST_CASE("generation and uniqueness") {
        Salix::SimpleGuid guid_1 = Salix::SimpleGuid::generate();
        Salix::SimpleGuid guid_2 = Salix::SimpleGuid::generate();

        CHECK(guid_1.is_valid() == true);
        CHECK(guid_2.is_valid() == true);
        CHECK_FALSE(guid_1 == guid_2);
        CHECK(guid_1 != guid_2);
        CHECK(guid_1 < guid_2);
    }
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("'invalid()' equals zero") {
        Salix::SimpleGuid invalid_guid = Salix::SimpleGuid::invalid();
        CHECK(invalid_guid.get_value() == 0);
        CHECK_FALSE(invalid_guid.is_valid());
    }
    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("can be serialized and deserialized correctly") {
        // This test ensures Cereal can save and load the GUID's state.
        Salix::SimpleGuid::reset_counter_for_testing();

        // ARRANGE
        Salix::SimpleGuid original_guid = Salix::SimpleGuid::from_value(1234);
        std::stringstream ss;  // memory buffer

        // ACT (Serialization)
        { 
            cereal::JSONOutputArchive output_archive(ss);
            output_archive(original_guid);
        }   // Archive goes out of scope here, flushing data to the stringstream

        // ACT (Deserialization)
        Salix::SimpleGuid deserialized_guid;
        {
            cereal::JSONInputArchive input_archive(ss);
            input_archive(deserialized_guid);
        }

        // ASSERT
        CHECK(original_guid.get_value() == deserialized_guid.get_value());
    }
};

// Additional cases preserved from the separate regression suite.
// Regression checks for persistent GUID identity, collision prevention and archives.
#include <doctest.h>
#include <Salix/core/SimpleGuid.h>
#include <cereal/archives/json.hpp>
#include <cereal/archives/binary.hpp>
#include <cstdint>
#include <set>
#include <unordered_set>
#include <sstream>

TEST_SUITE("Salix::core::SimpleGuidRegression") {
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("guid default and invalid factories produce the same sentinel") {
        const Salix::SimpleGuid initial{};
        const auto invalid = Salix::SimpleGuid::invalid();
        CHECK_FALSE(initial.is_valid());
        CHECK_FALSE(invalid.is_valid());
        CHECK(initial == invalid);
        CHECK(initial.get_value() == 0ULL);
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("guid from_value zero remains invalid and roundtrips exactly") {
        const auto id = Salix::SimpleGuid::from_value(0ULL);
        CHECK_FALSE(id.is_valid());
        CHECK(id.get_value() == 0ULL);
        CHECK(id == Salix::SimpleGuid::invalid());
    }

    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("guid from_value preserves high 64-bit identifier bits") {
        const std::uint64_t raw = (std::uint64_t{1} << 55) + 123ULL;
        const auto id = Salix::SimpleGuid::from_value(raw);
        CHECK(id.is_valid());
        CHECK(id.get_value() == raw);
    }

    // QA-006 teaching: Process-wide sequential generation — generate() returns a fresh nonzero ID and increments the shared next_id_counter; ordered calls must be distinct and increasing.
    TEST_CASE("guid generated identifiers are unique and strictly increasing") {
        const auto a = Salix::SimpleGuid::generate();
        const auto b = Salix::SimpleGuid::generate();
        const auto c = Salix::SimpleGuid::generate();
        CHECK(a.is_valid());
        CHECK(a < b);
        CHECK(b < c);
        CHECK(a != c);
    }

    // QA-006 teaching: SimpleGuid value invariant — The wrapper carries one unsigned 64-bit identity; comparisons and validity should depend on numeric value only, not object ownership.
    TEST_CASE("guid value equality is reflexive symmetric and differs by ID") {
        const auto a = Salix::SimpleGuid::from_value(17);
        const auto b = Salix::SimpleGuid::from_value(17);
        const auto c = Salix::SimpleGuid::from_value(18);
        CHECK(a == a);
        CHECK(a == b);
        CHECK(b == a);
        CHECK(a != c);
        CHECK_FALSE(a != b);
    }

    // QA-006 teaching: Unsigned ordering and equality — Less-than is strict/transitive over numeric IDs; equal identifiers are not ordered before one another.
    TEST_CASE("guid strict ordering is transitive for stable entity containers") {
        const auto low = Salix::SimpleGuid::from_value(2);
        const auto middle = Salix::SimpleGuid::from_value(10);
        const auto high = Salix::SimpleGuid::from_value(50);
        CHECK(low < middle);
        CHECK(middle < high);
        CHECK(low < high);
        CHECK_FALSE(high < low);
        CHECK_FALSE(low < low);
    }

    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("guid ordered set distinguishes IDs and deduplicates same values") {
        std::set<Salix::SimpleGuid> ids;
        ids.insert(Salix::SimpleGuid::from_value(9));
        ids.insert(Salix::SimpleGuid::from_value(2));
        ids.insert(Salix::SimpleGuid::from_value(9));
        REQUIRE(ids.size() == 2);
        CHECK(ids.begin()->get_value() == 2ULL);
        CHECK(ids.rbegin()->get_value() == 9ULL);
    }

    // QA-006 teaching: Value-consistent std::hash — Unordered containers identify keys by raw uint64_t equality and std::hash<uint64_t>, so copies deduplicate and invalid/valid values stay separate.
    TEST_CASE("guid unordered lookup uses hash consistent with value equality") {
        std::unordered_set<Salix::SimpleGuid> ids;
        ids.insert(Salix::SimpleGuid::from_value(456));
        ids.insert(Salix::SimpleGuid::from_value(456));
        ids.insert(Salix::SimpleGuid::from_value(999));
        CHECK(ids.size() == 2);
        CHECK(ids.count(Salix::SimpleGuid::from_value(456)) == 1);
        CHECK(ids.count(Salix::SimpleGuid::from_value(457)) == 0);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("guid updating next ID from a loaded high watermark prevents collisions") {
        const auto old = Salix::SimpleGuid::generate();
        const std::uint64_t high = old.get_value() + 10000ULL;
        Salix::SimpleGuid::update_next_id(high);
        const auto generated = Salix::SimpleGuid::generate();
        CHECK(generated.get_value() == high + 1ULL);
        CHECK(generated != old);
    }

    // QA-006 teaching: Cereal uint64 identity — Loading an ID through Cereal is a value operation and must not secretly advance process-wide next_id_counter.
    TEST_CASE("guid stale watermark never rewinds generation and both archive formats preserve identity") {
        const auto first = Salix::SimpleGuid::generate();
        Salix::SimpleGuid::update_next_id(first.get_value());
        const auto second = Salix::SimpleGuid::generate();
        CHECK(first < second);
        std::stringstream json;
        { cereal::JSONOutputArchive out(json); out(second); }
        Salix::SimpleGuid from_json;
        { cereal::JSONInputArchive in(json); in(from_json); }
        CHECK(from_json == second);
        std::stringstream binary;
        { cereal::BinaryOutputArchive out(binary); out(second); }
        Salix::SimpleGuid from_binary;
        { cereal::BinaryInputArchive in(binary); in(from_binary); }
        CHECK(from_binary == second);
    }
}

// Persistent identity collections and 64-bit archive bounds.
#include <algorithm>
#include <limits>
#include <unordered_map>
#include <vector>
#include <cereal/types/vector.hpp>
TEST_SUITE("Salix::core::SimpleGuidExtended") {
    // QA-006 teaching: SimpleGuid value invariant — The wrapper carries one unsigned 64-bit identity; comparisons and validity should depend on numeric value only, not object ownership.
    TEST_CASE("guid extended high-bit UUID values remain distinct from their low 32-bit parts") {
        const auto high = Salix::SimpleGuid::from_value((uint64_t{1} << 48) | 12345ULL);
        const auto low = Salix::SimpleGuid::from_value(12345ULL);
        CHECK(high.is_valid());
        CHECK(high != low);
        CHECK(high.get_value() == ((uint64_t{1} << 48) | 12345ULL));
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("guid extended maximum unsigned ID is valid without creating or advancing a new ID") {
        const auto max_guid = Salix::SimpleGuid::from_value(std::numeric_limits<uint64_t>::max());
        CHECK(max_guid.is_valid());
        CHECK(max_guid.get_value() == std::numeric_limits<uint64_t>::max());
        CHECK(Salix::SimpleGuid::invalid() < max_guid);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("guid extended invalid zero sorts below every valid identifier") {
        const auto none = Salix::SimpleGuid::invalid();
        const auto lowest = Salix::SimpleGuid::from_value(1ULL);
        const auto largest = Salix::SimpleGuid::from_value(9000ULL);
        CHECK(none < lowest);
        CHECK(lowest < largest);
        CHECK_FALSE(lowest < none);
    }

    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("guid extended copy construction retains original identity without linking storage") {
        const auto original = Salix::SimpleGuid::from_value(404ULL);
        Salix::SimpleGuid copy(original);
        CHECK(copy == original);
        copy = Salix::SimpleGuid::from_value(405ULL);
        CHECK(copy != original);
        CHECK(original.get_value() == 404ULL);
    }

    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("guid extended sorting unsorted identities yields numeric stable ascending order") {
        std::vector<Salix::SimpleGuid> items{
            Salix::SimpleGuid::from_value(99ULL),
            Salix::SimpleGuid::invalid(),
            Salix::SimpleGuid::from_value(7ULL),
            Salix::SimpleGuid::from_value(14ULL)};
        std::sort(items.begin(), items.end());
        REQUIRE(items.size() == 4);
        CHECK(items[0].get_value() == 0ULL);
        CHECK(items[1].get_value() == 7ULL);
        CHECK(items[2].get_value() == 14ULL);
        CHECK(items[3].get_value() == 99ULL);
    }

    // QA-006 teaching: Value-consistent std::hash — Unordered containers identify keys by raw uint64_t equality and std::hash<uint64_t>, so copies deduplicate and invalid/valid values stay separate.
    TEST_CASE("guid extended unordered map retrieves payload by copied identity value") {
        std::unordered_map<Salix::SimpleGuid, std::string> names;
        const auto id = Salix::SimpleGuid::from_value(999U);
        names.emplace(id, "player");
        const auto duplicate = Salix::SimpleGuid::from_value(999U);
        CHECK(names.at(duplicate) == "player");
        CHECK(names.count(Salix::SimpleGuid::from_value(1000U)) == 0);
    }

    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("guid extended JSON archive roundtrip preserves an ID beyond signed 32-bit range") {
        auto original = Salix::SimpleGuid::from_value((uint64_t{1} << 33) + 17ULL);
        std::stringstream json;
        { cereal::JSONOutputArchive out(json); out(original); }
        Salix::SimpleGuid loaded;
        { cereal::JSONInputArchive in(json); in(loaded); }
        CHECK(loaded == original);
        CHECK(loaded.get_value() == ((uint64_t{1} << 33) + 17ULL));
    }

    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("guid extended binary archive roundtrip preserves maximum unsigned 64-bit value") {
        auto original = Salix::SimpleGuid::from_value(std::numeric_limits<uint64_t>::max());
        std::stringstream bytes;
        { cereal::BinaryOutputArchive out(bytes); out(original); }
        Salix::SimpleGuid loaded;
        { cereal::BinaryInputArchive in(bytes); in(loaded); }
        CHECK(loaded == original);
    }

    // QA-006 teaching: Cereal uint64 identity — Archive stream ordering preserves distinct ID positions (including repeated values) and must not sort or deduplicate them.
    TEST_CASE("guid extended vector of IDs survives binary persistence in original order") {
        std::vector<Salix::SimpleGuid> source{
            Salix::SimpleGuid::from_value(7), Salix::SimpleGuid::invalid(),
            Salix::SimpleGuid::from_value((uint64_t{1} << 42) + 1ULL)};
        std::stringstream bytes;
        { cereal::BinaryOutputArchive out(bytes); out(source); }
        std::vector<Salix::SimpleGuid> loaded;
        { cereal::BinaryInputArchive in(bytes); in(loaded); }
        REQUIRE(loaded.size() == source.size());
        for (std::size_t i = 0; i < source.size(); ++i) CHECK(loaded[i] == source[i]);
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("guid extended vector of IDs survives JSON persistence including invalid sentinels") {
        std::vector<Salix::SimpleGuid> source{
            Salix::SimpleGuid::invalid(), Salix::SimpleGuid::from_value(125),
            Salix::SimpleGuid::from_value(500)};
        std::stringstream json;
        { cereal::JSONOutputArchive out(json); out(source); }
        std::vector<Salix::SimpleGuid> loaded;
        { cereal::JSONInputArchive in(json); in(loaded); }
        REQUIRE(loaded.size() == source.size());
        for (std::size_t i = 0; i < source.size(); ++i) CHECK(loaded[i] == source[i]);
    }
}

// Typed value and archive boundary tests added without touching runtime assets.
TEST_SUITE("Salix::Batch747::GuidBatch747") {
    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("guid invalid identity roundtrips independently via JSON and binary") {
        auto src=Salix::SimpleGuid::invalid();std::stringstream json,bin;{cereal::JSONOutputArchive out(json);out(src);}{cereal::BinaryOutputArchive out(bin);out(src);}Salix::SimpleGuid a,b;{cereal::JSONInputArchive in(json);in(a);}{cereal::BinaryInputArchive in(bin);in(b);}CHECK_FALSE(a.is_valid());CHECK_FALSE(b.is_valid());CHECK(a==b);
    }

    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("guid value constructor preserves a bit exactly at bit sixty three") {
        const auto v=Salix::SimpleGuid::from_value(uint64_t{1}<<63);CHECK(v.is_valid());CHECK(v.get_value()==(uint64_t{1}<<63));
    }

    // QA-006 teaching: Unsigned ordering and equality — operator< compares uint64_t IDs, including values crossing 2^63; signed reinterpretation must not reverse ordering.
    TEST_CASE("guid nonadjacent high bits preserve strict ordering without signed comparisons") {
        const auto a=Salix::SimpleGuid::from_value(uint64_t{1}<<40),b=Salix::SimpleGuid::from_value(uint64_t{1}<<60);CHECK(a<b);CHECK_FALSE(b<a);CHECK(a!=b);
    }

    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("guid two independently decoded identical values compare equal and hash the same") {
        const auto a=Salix::SimpleGuid::from_value((uint64_t{1}<<52)+23ULL),b=Salix::SimpleGuid::from_value((uint64_t{1}<<52)+23ULL);CHECK(a==b);CHECK(std::hash<Salix::SimpleGuid>{}(a)==std::hash<Salix::SimpleGuid>{}(b));
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("guid invalid key is distinct from a valid key in unordered maps") {
        std::unordered_map<Salix::SimpleGuid,int> counts;counts[Salix::SimpleGuid::invalid()]=4;counts[Salix::SimpleGuid::from_value(1ULL)]=7;REQUIRE(counts.size()==2);CHECK(counts.at(Salix::SimpleGuid::invalid())==4);CHECK(counts.at(Salix::SimpleGuid::from_value(1ULL))==7);
    }

    // QA-006 teaching: Unsigned ordering and equality — operator< compares uint64_t IDs, including values crossing 2^63; signed reinterpretation must not reverse ordering.
    TEST_CASE("guid ordered collection sorts values straddling the signed 64 bit boundary") {
        std::vector<Salix::SimpleGuid> values{Salix::SimpleGuid::from_value(uint64_t{1}<<63),Salix::SimpleGuid::from_value(3ULL),Salix::SimpleGuid::from_value((uint64_t{1}<<63)-1ULL)};std::sort(values.begin(),values.end());CHECK(values[0].get_value()==3ULL);CHECK(values[1].get_value()==((uint64_t{1}<<63)-1ULL));CHECK(values[2].get_value()==(uint64_t{1}<<63));
    }

    // QA-006 teaching: Cereal uint64 identity — Archive stream ordering preserves distinct ID positions (including repeated values) and must not sort or deduplicate them.
    TEST_CASE("guid JSON sequence preserves repeated keys without merging identities") {
        std::vector<Salix::SimpleGuid> originals{Salix::SimpleGuid::from_value(100ULL),Salix::SimpleGuid::from_value(100ULL),Salix::SimpleGuid::from_value(200ULL)};std::stringstream ss;{cereal::JSONOutputArchive out(ss);out(originals);}std::vector<Salix::SimpleGuid> result;{cereal::JSONInputArchive in(ss);in(result);}REQUIRE(result.size()==3);CHECK(result[0]==result[1]);CHECK(result[1]!=result[2]);
    }

    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("guid binary sequence retains zero and high bit IDs in separate positions") {
        std::vector<Salix::SimpleGuid> originals{Salix::SimpleGuid::invalid(),Salix::SimpleGuid::from_value(uint64_t{1}<<63),Salix::SimpleGuid::invalid()};std::stringstream ss;{cereal::BinaryOutputArchive out(ss);out(originals);}std::vector<Salix::SimpleGuid> decoded;{cereal::BinaryInputArchive in(ss);in(decoded);}REQUIRE(decoded.size()==3);CHECK(decoded[0]==decoded[2]);CHECK(decoded[1].is_valid());
    }

    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("guid copy assignment cannot change a previously retained original identity") {
        const auto source=Salix::SimpleGuid::from_value(54321ULL);auto copy=source;copy=Salix::SimpleGuid::invalid();CHECK(source.is_valid());CHECK(source.get_value()==54321ULL);CHECK_FALSE(copy.is_valid());
    }

    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("guid binary serialization bytes are stable for a fixed loaded identity") {
        auto id=Salix::SimpleGuid::from_value((uint64_t{1}<<43)+99ULL);std::stringstream a,b;{cereal::BinaryOutputArchive out(a);out(id);}{cereal::BinaryOutputArchive out(b);out(id);}CHECK(a.str()==b.str());
    }
}

TEST_SUITE("Salix::core::SimpleGuidClosure1747") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch1747 simple guid reset makes first two generated identifiers one and two") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch1747 simple guid updating with zero after reset does not skip first identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(0);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch1747 simple guid stale high watermark never rewinds an advanced counter") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
        Salix::SimpleGuid::update_next_id(1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — When highest_known_id equals the next generator value, next issued ID must skip past it exactly once.
    TEST_CASE("batch1747 simple guid watermark equal to next identifier advances past it") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch1747 simple guid high watermark advances generation to exactly following value") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(5000ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5001ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5002ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch1747 simple guid from value does not advance generation counter") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto loaded = Salix::SimpleGuid::from_value(9000ULL);
        CHECK(loaded.get_value() == 9000ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch1747 simple guid invalid factory does not advance generation counter") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK_FALSE(Salix::SimpleGuid::invalid().is_valid());
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Value-consistent std::hash — std::hash<SimpleGuid> delegates to std::hash<uint64_t> of the raw ID; equal values must hash equal regardless of how constructed.
    TEST_CASE("batch1747 simple guid copied identity produces the same standard hash") {
        const auto original = Salix::SimpleGuid::from_value(0x123456789ABCDEF0ULL);
        const auto copy = original;
        const std::hash<Salix::SimpleGuid> hasher;
        CHECK(copy == original);
        CHECK(hasher(copy) == hasher(original));
    }

    // QA-006 teaching: Value-consistent std::hash — Unordered containers identify keys by raw uint64_t equality and std::hash<uint64_t>, so copies deduplicate and invalid/valid values stay separate.
    TEST_CASE("batch1747 simple guid unordered set deduplicates copied identities by value") {
        const auto a = Salix::SimpleGuid::from_value(77ULL);
        const auto b = Salix::SimpleGuid::from_value(77ULL);
        const auto c = Salix::SimpleGuid::from_value(78ULL);
        std::unordered_set<Salix::SimpleGuid> values{a, b, c};
        CHECK(values.size() == 2);
        CHECK(values.count(a) == 1);
        CHECK(values.count(c) == 1);
    }

    // QA-006 teaching: Unsigned ordering and equality — operator< compares uint64_t IDs, including values crossing 2^63; signed reinterpretation must not reverse ordering.
    TEST_CASE("batch1747 simple guid ordered set uses unsigned identifier ordering") {
        std::set<Salix::SimpleGuid> values{
            Salix::SimpleGuid::from_value(100ULL),
            Salix::SimpleGuid::from_value(2ULL),
            Salix::SimpleGuid::from_value(50ULL)
        };
        REQUIRE(values.size() == 3);
        auto it = values.begin();
        CHECK(it++->get_value() == 2ULL);
        CHECK(it++->get_value() == 50ULL);
        CHECK(it->get_value() == 100ULL);
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch2147") {
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch2147 default and explicit zero GUIDs are both invalid and equal") {
        const Salix::SimpleGuid a;
        const auto b = Salix::SimpleGuid::from_value(0);
        CHECK_FALSE(a.is_valid());
        CHECK_FALSE(b.is_valid());
        CHECK(a == b);
    }
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch2147 nonzero explicit GUID retains its complete unsigned value") {
        const auto guid = Salix::SimpleGuid::from_value(0x123456789abcdef0ULL);
        CHECK(guid.is_valid());
        CHECK(guid.get_value() == 0x123456789abcdef0ULL);
    }
    // QA-006 teaching: SimpleGuid value invariant — The wrapper carries one unsigned 64-bit identity; comparisons and validity should depend on numeric value only, not object ownership.
    TEST_CASE("batch2147 equality and inequality are strict complements") {
        const auto a = Salix::SimpleGuid::from_value(77);
        const auto b = Salix::SimpleGuid::from_value(77);
        const auto c = Salix::SimpleGuid::from_value(78);
        CHECK(a == b);
        CHECK_FALSE(a != b);
        CHECK(a != c);
        CHECK_FALSE(a == c);
    }
    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("batch2147 ordering follows raw numeric identifier order") {
        CHECK(Salix::SimpleGuid::from_value(1) < Salix::SimpleGuid::from_value(2));
        CHECK_FALSE(Salix::SimpleGuid::from_value(2) < Salix::SimpleGuid::from_value(1));
        CHECK_FALSE(Salix::SimpleGuid::from_value(2) < Salix::SimpleGuid::from_value(2));
    }
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch2147 invalid factory matches default constructed invalid identity") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const Salix::SimpleGuid fresh;
        CHECK(invalid == fresh);
        CHECK(invalid.get_value() == 0);
    }
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch2147 reset makes the next generated identifier one again") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto first = Salix::SimpleGuid::generate();
        CHECK(first.get_value() == 1);
        CHECK(first.is_valid());
    }
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch2147 generation increments identifiers monotonically after reset") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto a = Salix::SimpleGuid::generate();
        const auto b = Salix::SimpleGuid::generate();
        const auto c = Salix::SimpleGuid::generate();
        CHECK(a.get_value() == 1);
        CHECK(b.get_value() == 2);
        CHECK(c.get_value() == 3);
    }
    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch2147 update next id advances generation beyond a higher known identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(500);
        CHECK(Salix::SimpleGuid::generate().get_value() == 501);
    }
    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch2147 update next id never moves an already advanced counter backwards") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(100);
        CHECK(Salix::SimpleGuid::generate().get_value() == 101);
        Salix::SimpleGuid::update_next_id(10);
        CHECK(Salix::SimpleGuid::generate().get_value() == 102);
    }
    // QA-006 teaching: Value-consistent std::hash — std::hash<SimpleGuid> delegates to std::hash<uint64_t> of the raw ID; equal values must hash equal regardless of how constructed.
    TEST_CASE("batch2147 standard hash agrees for equal GUID values") {
        const auto a = Salix::SimpleGuid::from_value(9999);
        const auto b = Salix::SimpleGuid::from_value(9999);
        CHECK(std::hash<Salix::SimpleGuid>{}(a) == std::hash<Salix::SimpleGuid>{}(b));
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch2647") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch2647 reset restores deterministic first generated identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value()==1ULL);
    }
    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch2647 explicit from value never advances generation counter") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto explicit_id=Salix::SimpleGuid::from_value(9000ULL);
        CHECK(explicit_id.get_value()==9000ULL);
        CHECK(Salix::SimpleGuid::generate().get_value()==1ULL);
    }
    // QA-006 teaching: Monotonic generator watermark — When highest_known_id equals the next generator value, next issued ID must skip past it exactly once.
    TEST_CASE("batch2647 update at current counter advances exactly one past supplied watermark") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value()==2ULL);
    }
    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch2647 stale zero watermark never changes fresh generation sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(0ULL);
        CHECK(Salix::SimpleGuid::generate().get_value()==1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value()==2ULL);
    }
    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("batch2647 equality remains value based across independently constructed identifiers") {
        const auto a=Salix::SimpleGuid::from_value(2647001ULL);
        const auto b=Salix::SimpleGuid::from_value(2647001ULL);
        CHECK(a==b); CHECK_FALSE(a!=b);
    }
    // QA-006 teaching: Unsigned ordering and equality — operator< compares uint64_t IDs, including values crossing 2^63; signed reinterpretation must not reverse ordering.
    TEST_CASE("batch2647 strict ordering handles adjacent high values without signed interpretation") {
        const std::uint64_t high=(std::uint64_t{1}<<63);
        const auto a=Salix::SimpleGuid::from_value(high);
        const auto b=Salix::SimpleGuid::from_value(high+1ULL);
        CHECK(a<b); CHECK_FALSE(b<a);
    }
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch2647 invalid sentinel remains strictly below generated valid identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto invalid=Salix::SimpleGuid::invalid();
        const auto valid=Salix::SimpleGuid::generate();
        CHECK(invalid<valid); CHECK_FALSE(valid<invalid);
    }
    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("batch2647 JSON roundtrip preserves a high-bit identifier exactly") {
        const auto original=Salix::SimpleGuid::from_value((std::uint64_t{1}<<60)+2647ULL);
        std::stringstream stream; { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::SimpleGuid restored; { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored==original); CHECK(restored.get_value()==original.get_value());
    }
    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("batch2647 binary roundtrip preserves zero invalid sentinel") {
        const auto original=Salix::SimpleGuid::invalid();
        std::stringstream stream; { cereal::BinaryOutputArchive out(stream); out(original); }
        Salix::SimpleGuid restored=Salix::SimpleGuid::from_value(99ULL);
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored==original); CHECK_FALSE(restored.is_valid());
    }
    // QA-006 teaching: Value-consistent std::hash — std::hash<SimpleGuid> delegates to std::hash<uint64_t> of the raw ID; equal values must hash equal regardless of how constructed.
    TEST_CASE("batch2647 hash remains stable across copied identifier values") {
        const auto a=Salix::SimpleGuid::from_value(0xABCDEF1234567890ULL);
        const auto b=a;
        CHECK(std::hash<Salix::SimpleGuid>{}(a)==std::hash<Salix::SimpleGuid>{}(b));
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch2747") {
    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch2747 explicit one identifier is valid without touching generator state") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto explicit_one=Salix::SimpleGuid::from_value(1);
        CHECK(explicit_one.is_valid());
        CHECK(Salix::SimpleGuid::generate().get_value()==1);
    }
    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("batch2747 two generated identifiers compare in creation order") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto first=Salix::SimpleGuid::generate();
        const auto second=Salix::SimpleGuid::generate();
        CHECK(first<second);
        CHECK_FALSE(second<first);
    }
    // QA-006 teaching: Monotonic generator watermark — When highest_known_id equals the next generator value, next issued ID must skip past it exactly once.
    TEST_CASE("batch2747 updating watermark after one generated identifier skips forward") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value()==1);
        Salix::SimpleGuid::update_next_id(10);
        CHECK(Salix::SimpleGuid::generate().get_value()==11);
    }
    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch2747 stale watermark equal to last issued id does not rewind") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value()==1);
        CHECK(Salix::SimpleGuid::generate().get_value()==2);
        Salix::SimpleGuid::update_next_id(2);
        CHECK(Salix::SimpleGuid::generate().get_value()==3);
    }
    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("batch2747 maximum explicit identifier remains valid") {
        const auto id=Salix::SimpleGuid::from_value(std::numeric_limits<std::uint64_t>::max());
        CHECK(id.is_valid());
        CHECK(id.get_value()==std::numeric_limits<std::uint64_t>::max());
    }
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch2747 copied invalid identifier remains invalid and equal") {
        const auto a=Salix::SimpleGuid::invalid();
        const auto b=a;
        CHECK_FALSE(b.is_valid());
        CHECK(a==b);
    }
    // QA-006 teaching: Explicit vs generated ID construction — Explicit construction stores the requested uint64_t exactly rather than invoking the generator.
    TEST_CASE("batch2747 adjacent explicit identifiers are unequal") {
        const auto a=Salix::SimpleGuid::from_value(2747000ULL);
        const auto b=Salix::SimpleGuid::from_value(2747001ULL);
        CHECK(a!=b);
        CHECK_FALSE(a==b);
    }
    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("batch2747 JSON roundtrip preserves ordinary generated identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto original=Salix::SimpleGuid::generate();
        std::stringstream ss; { cereal::JSONOutputArchive out(ss); out(original); }
        Salix::SimpleGuid restored; { cereal::JSONInputArchive in(ss); in(restored); }
        CHECK(restored==original);
    }
    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("batch2747 binary roundtrip preserves ordinary generated identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto original=Salix::SimpleGuid::generate();
        std::stringstream ss; { cereal::BinaryOutputArchive out(ss); out(original); }
        Salix::SimpleGuid restored; { cereal::BinaryInputArchive in(ss); in(restored); }
        CHECK(restored==original);
    }
    // QA-006 teaching: Value-consistent std::hash — std::hash<SimpleGuid> delegates to std::hash<uint64_t> of the raw ID; equal values must hash equal regardless of how constructed.
    TEST_CASE("batch2747 hash is stable for independently constructed equal identifiers") {
        const auto a=Salix::SimpleGuid::from_value(1001);
        const auto b=Salix::SimpleGuid::from_value(1001);
        CHECK(a==b);
        CHECK(std::hash<Salix::SimpleGuid>{}(a)==std::hash<Salix::SimpleGuid>{}(b));
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch3147") {
    // QA-006 teaching: Monotonic generator watermark — Applying the invalid zero watermark cannot skip the first valid generated ID after a reset.
    TEST_CASE("batch3147 explicit zero remains invalid without advancing generator state") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto zero = Salix::SimpleGuid::from_value(0);
        CHECK_FALSE(zero.is_valid());
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch3147 explicit large value does not reserve generator range") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto explicit_id = Salix::SimpleGuid::from_value(3147000ULL);
        CHECK(explicit_id.get_value() == 3147000ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch3147 applying the same watermark twice advances only once") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(50);
        Salix::SimpleGuid::update_next_id(50);
        CHECK(Salix::SimpleGuid::generate().get_value() == 51);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch3147 stale watermark after high watermark never rewinds generator") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(1000);
        Salix::SimpleGuid::update_next_id(10);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1001);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch3147 default explicit zero and invalid factory share one sentinel identity") {
        const Salix::SimpleGuid default_id;
        const auto explicit_zero = Salix::SimpleGuid::from_value(0);
        const auto invalid = Salix::SimpleGuid::invalid();
        CHECK(default_id == explicit_zero);
        CHECK(explicit_zero == invalid);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch3147 invalid sentinel sorts below any ordinary explicit identifier") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const auto ordinary = Salix::SimpleGuid::from_value(3147);
        CHECK(invalid < ordinary);
        CHECK_FALSE(ordinary < invalid);
    }

    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("batch3147 copy assignment replaces complete identifier value") {
        Salix::SimpleGuid target = Salix::SimpleGuid::from_value(1);
        const auto source = Salix::SimpleGuid::from_value(987654321ULL);
        target = source;
        CHECK(target == source);
        CHECK(target.get_value() == 987654321ULL);
    }

    // QA-006 teaching: Value-consistent std::hash — All representations of invalid zero hash to std::hash<uint64_t>(0); construction form cannot influence hash identity.
    TEST_CASE("batch3147 hash agrees for every representation of invalid sentinel") {
        const Salix::SimpleGuid a;
        const auto b = Salix::SimpleGuid::invalid();
        const auto c = Salix::SimpleGuid::from_value(0);
        CHECK(std::hash<Salix::SimpleGuid>{}(a) == std::hash<Salix::SimpleGuid>{}(b));
        CHECK(std::hash<Salix::SimpleGuid>{}(b) == std::hash<Salix::SimpleGuid>{}(c));
    }

    // QA-006 teaching: Unsigned ordering and equality — Less-than is strict/transitive over numeric IDs; equal identifiers are not ordered before one another.
    TEST_CASE("batch3147 generated identifiers remain strictly ordered across four allocations") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto a = Salix::SimpleGuid::generate();
        const auto b = Salix::SimpleGuid::generate();
        const auto c = Salix::SimpleGuid::generate();
        const auto d = Salix::SimpleGuid::generate();
        CHECK(a < b);
        CHECK(b < c);
        CHECK(c < d);
    }

    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("batch3147 JSON roundtrip preserves representative nontrivial identifier") {
        const auto original = Salix::SimpleGuid::from_value(3147003147ULL);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::SimpleGuid restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
        CHECK(restored.is_valid());
    }
}
TEST_SUITE("Salix::core::SimpleGuidBatch3547") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding. The counter reset here is test-only and must not be used as a live production migration rule.
    TEST_CASE("batch3547 zero watermark on reset generator leaves first issued id at one") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(0);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch3547 watermark below already issued range never rewinds sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3);
        Salix::SimpleGuid::update_next_id(1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 4);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch3547 watermark exactly at next id advances beyond that value") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding. The counter reset here is test-only and must not be used as a live production migration rule.
    TEST_CASE("batch3547 reset counter overrides an earlier high watermark for test isolation") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(5000);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5001);
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("batch3547 explicit maximum minus one identifier remains valid and ordered below maximum") {
        const auto a = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)() - 1);
        const auto b = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)());
        CHECK(a.is_valid());
        CHECK(b.is_valid());
        CHECK(a < b);
    }

    // QA-006 teaching: Value-consistent std::hash — std::hash<SimpleGuid> delegates to std::hash<uint64_t> of the raw ID; equal values must hash equal regardless of how constructed.
    TEST_CASE("batch3547 hash delegates to the wrapped uint64 value") {
        const auto guid = Salix::SimpleGuid::from_value(3547000ULL);
        CHECK(std::hash<Salix::SimpleGuid>{}(guid) ==
              std::hash<std::uint64_t>{}(3547000ULL));
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("batch3547 JSON roundtrip preserves invalid sentinel identity") {
        const auto original = Salix::SimpleGuid::invalid();
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::SimpleGuid restored = Salix::SimpleGuid::from_value(99);
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == Salix::SimpleGuid::invalid());
        CHECK_FALSE(restored.is_valid());
    }

    // QA-006 teaching: Cereal uint64 identity — Loading an ID through Cereal is a value operation and must not secretly advance process-wide next_id_counter.
    TEST_CASE("batch3547 JSON roundtrip does not advance generator counter") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto original = Salix::SimpleGuid::from_value(35473547ULL);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::SimpleGuid restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("batch3547 independently constructed equal ids remain mutually nonordered") {
        const auto a = Salix::SimpleGuid::from_value(77);
        const auto b = Salix::SimpleGuid::from_value(77);
        CHECK(a == b);
        CHECK_FALSE(a < b);
        CHECK_FALSE(b < a);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch3547 invalid sentinel remains unequal to every generated identifier after reset") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto invalid = Salix::SimpleGuid::invalid();
        for (int i = 0; i < 4; ++i) {
            const auto generated = Salix::SimpleGuid::generate();
            CHECK(generated != invalid);
            CHECK(generated.is_valid());
        }
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch3947") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch3947 reset generator emits the first five identifiers consecutively") {
        Salix::SimpleGuid::reset_counter_for_testing();
        for (std::uint64_t expected = 1; expected <= 5; ++expected) {
            CHECK(Salix::SimpleGuid::generate().get_value() == expected);
        }
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch3947 watermark ahead of issued identifiers resumes strictly above watermark") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2);
        Salix::SimpleGuid::update_next_id(10);
        CHECK(Salix::SimpleGuid::generate().get_value() == 11);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch3947 stale watermark after forward jump cannot rewind next identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(100);
        CHECK(Salix::SimpleGuid::generate().get_value() == 101);
        Salix::SimpleGuid::update_next_id(50);
        CHECK(Salix::SimpleGuid::generate().get_value() == 102);
    }

    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch3947 explicit and invalid factories never consume generator identifiers") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto explicit_id = Salix::SimpleGuid::from_value(3947);
        const auto invalid = Salix::SimpleGuid::invalid();
        CHECK(explicit_id.get_value() == 3947);
        CHECK_FALSE(invalid.is_valid());
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("batch3947 two largest explicit identifiers preserve unsigned ordering") {
        const auto below_max = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)() - 1);
        const auto max_value = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)());
        CHECK(below_max < max_value);
        CHECK(below_max != max_value);
    }

    // QA-006 teaching: Unsigned ordering and equality — Less-than is strict/transitive over numeric IDs; equal identifiers are not ordered before one another.
    TEST_CASE("batch3947 equality remains transitive across independently constructed identifiers") {
        const auto a = Salix::SimpleGuid::from_value(39473947ULL);
        const auto b = Salix::SimpleGuid::from_value(39473947ULL);
        const auto c = Salix::SimpleGuid::from_value(39473947ULL);
        CHECK(a == b);
        CHECK(b == c);
        CHECK(a == c);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Explicit construction stores the requested uint64_t exactly rather than invoking the generator.
    TEST_CASE("batch3947 inequality and strict ordering agree for adjacent explicit identifiers") {
        const auto lower = Salix::SimpleGuid::from_value(7000);
        const auto upper = Salix::SimpleGuid::from_value(7001);
        CHECK(lower != upper);
        CHECK(lower < upper);
        CHECK_FALSE(upper < lower);
    }

    // QA-006 teaching: Cereal uint64 identity — Archive stream ordering preserves distinct ID positions (including repeated values) and must not sort or deduplicate them.
    TEST_CASE("batch3947 JSON archive preserves two independent identifiers in sequence") {
        const auto first = Salix::SimpleGuid::from_value(111);
        const auto second = Salix::SimpleGuid::from_value(222);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(first, second); }
        Salix::SimpleGuid restored_first, restored_second;
        { cereal::JSONInputArchive in(stream); in(restored_first, restored_second); }
        CHECK(restored_first == first);
        CHECK(restored_second == second);
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("batch3947 binary archive preserves invalid and valid identifiers together") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const auto valid = Salix::SimpleGuid::from_value(3947001ULL);
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(invalid, valid); }
        Salix::SimpleGuid restored_invalid = Salix::SimpleGuid::from_value(9);
        Salix::SimpleGuid restored_valid;
        { cereal::BinaryInputArchive in(stream); in(restored_invalid, restored_valid); }
        CHECK(restored_invalid == invalid);
        CHECK(restored_valid == valid);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch3947 test reset restores deterministic first identifier after prior allocations") {
        Salix::SimpleGuid::reset_counter_for_testing();
        (void)Salix::SimpleGuid::generate();
        (void)Salix::SimpleGuid::generate();
        (void)Salix::SimpleGuid::generate();
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch4247") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch4247 reset generator emits first three identifiers consecutively") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch4247 forward watermark resumes strictly above supplied value") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(42);
        CHECK(Salix::SimpleGuid::generate().get_value() == 43);
        CHECK(Salix::SimpleGuid::generate().get_value() == 44);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch4247 stale watermark never rewinds an advanced sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(100);
        CHECK(Salix::SimpleGuid::generate().get_value() == 101);
        Salix::SimpleGuid::update_next_id(10);
        CHECK(Salix::SimpleGuid::generate().get_value() == 102);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch4247 explicit zero factory equals invalid sentinel") {
        const auto zero = Salix::SimpleGuid::from_value(0);
        CHECK(zero == Salix::SimpleGuid::invalid());
        CHECK_FALSE(zero.is_valid());
    }

    // QA-006 teaching: Value-consistent std::hash — All representations of invalid zero hash to std::hash<uint64_t>(0); construction form cannot influence hash identity.
    TEST_CASE("batch4247 equal explicit identifiers produce equal hashes") {
        const auto a = Salix::SimpleGuid::from_value(4247001ULL);
        const auto b = Salix::SimpleGuid::from_value(4247001ULL);
        CHECK(a == b);
        CHECK(std::hash<Salix::SimpleGuid>{}(a) == std::hash<Salix::SimpleGuid>{}(b));
    }

    // QA-006 teaching: Explicit vs generated ID construction — Explicit construction stores the requested uint64_t exactly rather than invoking the generator.
    TEST_CASE("batch4247 explicit identifiers preserve strict transitive ordering") {
        const auto a = Salix::SimpleGuid::from_value(7);
        const auto b = Salix::SimpleGuid::from_value(8);
        const auto c = Salix::SimpleGuid::from_value(9);
        CHECK(a < b);
        CHECK(b < c);
        CHECK(a < c);
    }

    // QA-006 teaching: Cereal uint64 identity — Archive stream ordering preserves distinct ID positions (including repeated values) and must not sort or deduplicate them.
    TEST_CASE("batch4247 JSON archive preserves ordered identifier pair") {
        const auto first = Salix::SimpleGuid::from_value(4247);
        const auto second = Salix::SimpleGuid::from_value(7424);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(first, second); }
        Salix::SimpleGuid restored_first, restored_second;
        { cereal::JSONInputArchive in(stream); in(restored_first, restored_second); }
        CHECK(restored_first == first);
        CHECK(restored_second == second);
    }

    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("batch4247 binary archive preserves invalid and maximum identifiers together") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const auto maximum = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)());
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(invalid, maximum); }
        Salix::SimpleGuid restored_invalid = Salix::SimpleGuid::from_value(1);
        Salix::SimpleGuid restored_maximum;
        { cereal::BinaryInputArchive in(stream); in(restored_invalid, restored_maximum); }
        CHECK(restored_invalid == invalid);
        CHECK(restored_maximum == maximum);
    }

    // QA-006 teaching: Process-wide sequential generation — generate() returns a fresh nonzero ID and increments the shared next_id_counter; ordered calls must be distinct and increasing.
    TEST_CASE("batch4247 factories do not consume generator sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        (void)Salix::SimpleGuid::invalid();
        (void)Salix::SimpleGuid::from_value(999999);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding. The counter reset here is test-only and must not be used as a live production migration rule.
    TEST_CASE("batch4247 reset restores deterministic sequence after high watermark") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(4247000);
        CHECK(Salix::SimpleGuid::generate().get_value() == 4247001);
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch4647") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding. The counter reset here is test-only and must not be used as a live production migration rule.
    TEST_CASE("batch4647 zero watermark leaves reset generator at first valid identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(0);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding. The counter reset here is test-only and must not be used as a live production migration rule.
    TEST_CASE("batch4647 watermark equal to reset next identifier advances past that known value") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2);
    }

    // QA-006 teaching: Monotonic generator watermark — When highest_known_id equals the next generator value, next issued ID must skip past it exactly once.
    TEST_CASE("batch4647 watermark equal to current next identifier is skipped exactly once") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
        Salix::SimpleGuid::update_next_id(2);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3);
    }

    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch4647 explicit maximum identifier factory never consumes generator sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto maximum = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)());
        CHECK(maximum.is_valid());
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch4647 invalid sentinel orders strictly before first explicit valid identifier") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const auto first = Salix::SimpleGuid::from_value(1);
        CHECK(invalid < first);
        CHECK_FALSE(first < invalid);
        CHECK(invalid != first);
    }

    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("batch4647 copy assignment replaces complete identifier value independently") {
        Salix::SimpleGuid source = Salix::SimpleGuid::from_value(4647001ULL);
        Salix::SimpleGuid copy = Salix::SimpleGuid::from_value(7);
        copy = source;
        source = Salix::SimpleGuid::from_value(99);
        CHECK(copy.get_value() == 4647001ULL);
        CHECK(source.get_value() == 99ULL);
    }

    // QA-006 teaching: Value-consistent std::hash — All representations of invalid zero hash to std::hash<uint64_t>(0); construction form cannot influence hash identity.
    TEST_CASE("batch4647 invalid sentinel hash equals independently constructed zero identifier hash") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const auto zero = Salix::SimpleGuid::from_value(0);
        CHECK(invalid == zero);
        CHECK(std::hash<Salix::SimpleGuid>{}(invalid) == std::hash<Salix::SimpleGuid>{}(zero));
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("batch4647 JSON archive preserves invalid and two valid identifiers in sequence") {
        const auto a = Salix::SimpleGuid::invalid();
        const auto b = Salix::SimpleGuid::from_value(4647);
        const auto c = Salix::SimpleGuid::from_value(7464);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(a, b, c); }
        Salix::SimpleGuid ra, rb, rc;
        { cereal::JSONInputArchive in(stream); in(ra, rb, rc); }
        CHECK(ra == a);
        CHECK(rb == b);
        CHECK(rc == c);
    }

    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("batch4647 binary archive preserves maximum and adjacent identifier exactly") {
        const auto below = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)() - 1);
        const auto maximum = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)());
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(below, maximum); }
        Salix::SimpleGuid restored_below, restored_maximum;
        { cereal::BinaryInputArchive in(stream); in(restored_below, restored_maximum); }
        CHECK(restored_below == below);
        CHECK(restored_maximum == maximum);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding. The counter reset here is test-only and must not be used as a live production migration rule.
    TEST_CASE("batch4647 high watermark reset fully restores deterministic low sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(4647000ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 4647001ULL);
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch5047") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch5047 reset generator produces three consecutive valid identifiers") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch5047 higher watermark advances generator and later lower watermark is ignored") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(5047);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5048);
        Salix::SimpleGuid::update_next_id(7);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5049);
    }

    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch5047 explicit factories never consume reset generator sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto a = Salix::SimpleGuid::from_value(5047);
        const auto b = Salix::SimpleGuid::from_value(7054);
        CHECK(a.get_value() == 5047);
        CHECK(b.get_value() == 7054);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch5047 invalid factory matches explicit zero value and both are invalid") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const auto zero = Salix::SimpleGuid::from_value(0);
        CHECK(invalid == zero);
        CHECK_FALSE(invalid.is_valid());
        CHECK_FALSE(zero.is_valid());
    }

    // QA-006 teaching: Explicit vs generated ID construction — Explicit construction stores the requested uint64_t exactly rather than invoking the generator.
    TEST_CASE("batch5047 ordering is strict across ascending explicit identifiers") {
        const auto a = Salix::SimpleGuid::from_value(1);
        const auto b = Salix::SimpleGuid::from_value(5047);
        const auto c = Salix::SimpleGuid::from_value(7054);
        CHECK(a < b);
        CHECK(b < c);
        CHECK(a < c);
        CHECK_FALSE(c < a);
    }

    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("batch5047 equal identifiers are neither less than one another nor unequal") {
        const auto a = Salix::SimpleGuid::from_value(5047);
        const auto b = Salix::SimpleGuid::from_value(5047);
        CHECK(a == b);
        CHECK_FALSE(a != b);
        CHECK_FALSE(a < b);
        CHECK_FALSE(b < a);
    }

    // QA-006 teaching: Value-consistent std::hash — std::hash<SimpleGuid> delegates to std::hash<uint64_t> of the raw ID; equal values must hash equal regardless of how constructed.
    TEST_CASE("batch5047 equal identifiers produce equal standard hashes") {
        const auto a = Salix::SimpleGuid::from_value(5047);
        const auto b = Salix::SimpleGuid::from_value(5047);
        CHECK(std::hash<Salix::SimpleGuid>{}(a) == std::hash<Salix::SimpleGuid>{}(b));
    }

    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("batch5047 copy construction preserves value after source reassignment") {
        Salix::SimpleGuid source = Salix::SimpleGuid::from_value(5047);
        const Salix::SimpleGuid copy(source);
        source = Salix::SimpleGuid::from_value(7054);
        CHECK(copy.get_value() == 5047);
        CHECK(source.get_value() == 7054);
    }

    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("batch5047 JSON archive roundtrip preserves generated and explicit identifiers") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto generated = Salix::SimpleGuid::generate();
        const auto explicit_guid = Salix::SimpleGuid::from_value(5047);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(generated, explicit_guid); }
        Salix::SimpleGuid restored_generated;
        Salix::SimpleGuid restored_explicit;
        { cereal::JSONInputArchive in(stream); in(restored_generated, restored_explicit); }
        CHECK(restored_generated == generated);
        CHECK(restored_explicit == explicit_guid);
    }

    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("batch5047 largest explicit identifier remains valid and greater than ordinary values") {
        const auto maximum = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)());
        const auto ordinary = Salix::SimpleGuid::from_value(5047);
        CHECK(maximum.is_valid());
        CHECK(ordinary < maximum);
        CHECK_FALSE(maximum < ordinary);
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch5447") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch5447 reset counter restarts deterministic generation at one") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch5447 invalid and from value zero are equivalent") {
        const auto a = Salix::SimpleGuid::invalid();
        const auto b = Salix::SimpleGuid::from_value(0);
        CHECK(a == b);
        CHECK_FALSE(a.is_valid());
        CHECK_FALSE(b.is_valid());
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch5447 from value never advances generation counter") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto explicit_id = Salix::SimpleGuid::from_value(5447);
        REQUIRE(explicit_id.get_value() == 5447);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1);
    }

    // QA-006 teaching: Monotonic generator watermark — When highest_known_id equals the next generator value, next issued ID must skip past it exactly once.
    TEST_CASE("batch5447 update next id equal to current counter advances by one") {
        Salix::SimpleGuid::reset_counter_for_testing();
        REQUIRE(Salix::SimpleGuid::generate().get_value() == 1);
        Salix::SimpleGuid::update_next_id(2);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch5447 update next id never rewinds after a higher value") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(5447);
        REQUIRE(Salix::SimpleGuid::generate().get_value() == 5448);
        Salix::SimpleGuid::update_next_id(10);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5449);
    }

    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("batch5447 comparison ordering follows underlying integer value") {
        const auto low = Salix::SimpleGuid::from_value(1);
        const auto mid = Salix::SimpleGuid::from_value(5447);
        const auto high = Salix::SimpleGuid::from_value(9000);
        CHECK(low < mid);
        CHECK(mid < high);
        CHECK_FALSE(high < mid);
    }

    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("batch5447 maximum explicit value remains valid") {
        const auto value = (std::numeric_limits<std::uint64_t>::max)();
        const auto guid = Salix::SimpleGuid::from_value(value);
        CHECK(guid.is_valid());
        CHECK(guid.get_value() == value);
    }

    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("batch5447 copy construction preserves value without aliasing future assignments") {
        auto original = Salix::SimpleGuid::from_value(5447);
        auto copy = original;
        original = Salix::SimpleGuid::from_value(7445);
        CHECK(copy.get_value() == 5447);
        CHECK(original.get_value() == 7445);
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("batch5447 JSON archive preserves invalid zero identifier") {
        const auto original = Salix::SimpleGuid::invalid();
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(original); }
        Salix::SimpleGuid restored = Salix::SimpleGuid::from_value(99);
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == original);
        CHECK_FALSE(restored.is_valid());
    }

    // QA-006 teaching: Cereal uint64 identity — The explicit Cereal archive stores raw uint64_t ID as value, not an Entity pointer or a process generator snapshot.
    TEST_CASE("batch5447 binary archive preserves ordinary explicit identifier") {
        const auto original = Salix::SimpleGuid::from_value(54475447ULL);
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(original); }
        Salix::SimpleGuid restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == original);
        CHECK(restored.get_value() == 54475447ULL);
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch5847") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch5847 reset sequence begins at one and advances consecutively") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3ULL);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch5847 explicit zero remains identical to invalid sentinel") {
        const auto zero = Salix::SimpleGuid::from_value(0);
        const auto invalid = Salix::SimpleGuid::invalid();
        CHECK(zero == invalid);
        CHECK_FALSE(zero.is_valid());
        CHECK_FALSE(invalid.is_valid());
    }

    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch5847 explicit factory never consumes generator sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto explicit_guid = Salix::SimpleGuid::from_value(5847);
        REQUIRE(explicit_guid.get_value() == 5847ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — update_next_id(highest) ensures the next generated ID is strictly above the known persisted watermark; no Entity creation occurs.
    TEST_CASE("batch5847 high watermark advances next generated identifier") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(5847);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5848ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch5847 lower watermark cannot rewind generator") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(5847);
        REQUIRE(Salix::SimpleGuid::generate().get_value() == 5848ULL);
        Salix::SimpleGuid::update_next_id(58);
        CHECK(Salix::SimpleGuid::generate().get_value() == 5849ULL);
    }

    // QA-006 teaching: Unsigned ordering and equality — operator< compares uint64_t IDs, including values crossing 2^63; signed reinterpretation must not reverse ordering.
    TEST_CASE("batch5847 comparison operators follow underlying unsigned value") {
        const auto low = Salix::SimpleGuid::from_value(58);
        const auto mid = Salix::SimpleGuid::from_value(5847);
        const auto high = Salix::SimpleGuid::from_value(7485);
        CHECK(low < mid);
        CHECK(mid < high);
        CHECK(low != high);
        CHECK_FALSE(high < low);
    }

    // QA-006 teaching: Value-consistent std::hash — All representations of invalid zero hash to std::hash<uint64_t>(0); construction form cannot influence hash identity.
    TEST_CASE("batch5847 equal explicit identifiers produce equal hashes") {
        const auto a = Salix::SimpleGuid::from_value(5847);
        const auto b = Salix::SimpleGuid::from_value(5847);
        CHECK(a == b);
        CHECK(std::hash<Salix::SimpleGuid>{}(a) == std::hash<Salix::SimpleGuid>{}(b));
    }

    // QA-006 teaching: Explicit vs generated ID construction — A nonzero high-bit ID (even uint64 maximum) is a valid explicit value; constructing it must not modify the global counter.
    TEST_CASE("batch5847 maximum explicit identifier remains valid") {
        const auto value = (std::numeric_limits<std::uint64_t>::max)();
        const auto guid = Salix::SimpleGuid::from_value(value);
        CHECK(guid.is_valid());
        CHECK(guid.get_value() == value);
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("batch5847 JSON roundtrip preserves invalid and ordinary identifiers") {
        const auto invalid = Salix::SimpleGuid::invalid();
        const auto ordinary = Salix::SimpleGuid::from_value(58475847ULL);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(invalid, ordinary); }
        Salix::SimpleGuid restored_invalid, restored_ordinary;
        { cereal::JSONInputArchive in(stream); in(restored_invalid, restored_ordinary); }
        CHECK(restored_invalid == invalid);
        CHECK(restored_ordinary == ordinary);
    }

    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("batch5847 binary roundtrip preserves maximum adjacent identifier") {
        const auto value = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)() - 1ULL);
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(value); }
        Salix::SimpleGuid restored;
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == value);
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch6247") {
    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch6247 default invalid construction never consumes generator sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid invalid;
        REQUIRE_FALSE(invalid.is_valid());
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch6247 invalid factory never consumes generator sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto invalid = Salix::SimpleGuid::invalid();
        REQUIRE(invalid.get_value() == 0ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — Applying the invalid zero watermark cannot skip the first valid generated ID after a reset.
    TEST_CASE("batch6247 zero watermark leaves fresh generator at one") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(0);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — When highest_known_id equals the next generator value, next issued ID must skip past it exactly once.
    TEST_CASE("batch6247 watermark one advances fresh generator to two") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch6247 lower watermark after generation leaves next consecutive value") {
        Salix::SimpleGuid::reset_counter_for_testing();
        REQUIRE(Salix::SimpleGuid::generate().get_value() == 1ULL);
        Salix::SimpleGuid::update_next_id(1);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Explicit construction stores the requested uint64_t exactly rather than invoking the generator.
    TEST_CASE("batch6247 equal explicit identifiers are never ordered before each other") {
        const auto a = Salix::SimpleGuid::from_value(6247);
        const auto b = Salix::SimpleGuid::from_value(6247);
        CHECK(a == b);
        CHECK_FALSE(a < b);
        CHECK_FALSE(b < a);
    }

    // QA-006 teaching: Value-consistent std::hash — std::hash<SimpleGuid> delegates to std::hash<uint64_t> of the raw ID; equal values must hash equal regardless of how constructed.
    TEST_CASE("batch6247 hash specialization delegates exact underlying identifier value") {
        const auto guid = Salix::SimpleGuid::from_value(62476247ULL);
        CHECK(std::hash<Salix::SimpleGuid>{}(guid) ==
              std::hash<std::uint64_t>{}(62476247ULL));
    }

    // QA-006 teaching: Independent value copying — Copying or assigning SimpleGuid copies only its uint64_t value; later assignment to the source cannot modify the retained copy.
    TEST_CASE("batch6247 copy assignment replaces value without touching generator") {
        Salix::SimpleGuid::reset_counter_for_testing();
        auto target = Salix::SimpleGuid::from_value(1);
        target = Salix::SimpleGuid::from_value(6247);
        CHECK(target.get_value() == 6247ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Cereal uint64 identity — Archive stream ordering preserves distinct ID positions (including repeated values) and must not sort or deduplicate them.
    TEST_CASE("batch6247 JSON archive preserves ordered pair of valid identifiers") {
        const auto first = Salix::SimpleGuid::from_value(62);
        const auto second = Salix::SimpleGuid::from_value(47);
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(first, second); }
        Salix::SimpleGuid restored_first, restored_second;
        { cereal::JSONInputArchive in(stream); in(restored_first, restored_second); }
        CHECK(restored_first == first);
        CHECK(restored_second == second);
    }

    // QA-006 teaching: Cereal uint64 identity — The invalid zero sentinel must roundtrip as zero, not become a generated valid GUID or an empty/missing field.
    TEST_CASE("batch6247 binary archive preserves invalid sentinel exactly") {
        const auto invalid = Salix::SimpleGuid::invalid();
        std::stringstream stream;
        { cereal::BinaryOutputArchive out(stream); out(invalid); }
        Salix::SimpleGuid restored = Salix::SimpleGuid::from_value(6247);
        { cereal::BinaryInputArchive in(stream); in(restored); }
        CHECK(restored == invalid);
        CHECK_FALSE(restored.is_valid());
    }
}

TEST_SUITE("Salix::core::SimpleGuidBatch6847") {
    // QA-006 teaching: Test-only global generator reset — The SALIX_TESTS_ENABLED reset_counter_for_testing fixture sets global next_id_counter back to one, enabling deterministic generation tests but not production reseeding.
    TEST_CASE("batch6847 reset produces deterministic first three generated identifiers") {
        Salix::SimpleGuid::reset_counter_for_testing();
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 3ULL);
    }

    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch6847 explicit from value never consumes generator sequence") {
        Salix::SimpleGuid::reset_counter_for_testing();
        const auto explicit_guid = Salix::SimpleGuid::from_value(6847ULL);
        CHECK(explicit_guid.get_value() == 6847ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 1ULL);
    }

    // QA-006 teaching: Explicit vs generated ID construction — from_value and invalid wrap the supplied raw value without consuming next_id_counter or reserving future generated identifiers.
    TEST_CASE("batch6847 invalid factory never consumes generator sequence after prior generation") {
        Salix::SimpleGuid::reset_counter_for_testing();
        REQUIRE(Salix::SimpleGuid::generate().get_value() == 1ULL);
        const auto invalid = Salix::SimpleGuid::invalid();
        CHECK_FALSE(invalid.is_valid());
        CHECK(Salix::SimpleGuid::generate().get_value() == 2ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — When highest_known_id equals the next generator value, next issued ID must skip past it exactly once.
    TEST_CASE("batch6847 high watermark advances next identifier to watermark plus one") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(6847ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 6848ULL);
    }

    // QA-006 teaching: Monotonic generator watermark — A loaded watermark less than the current next ID cannot move the process counter backward or cause duplicate generation.
    TEST_CASE("batch6847 lower watermark cannot move sequence backwards") {
        Salix::SimpleGuid::reset_counter_for_testing();
        Salix::SimpleGuid::update_next_id(6847ULL);
        REQUIRE(Salix::SimpleGuid::generate().get_value() == 6848ULL);
        Salix::SimpleGuid::update_next_id(10ULL);
        CHECK(Salix::SimpleGuid::generate().get_value() == 6849ULL);
    }

    // QA-006 teaching: Explicit vs generated ID construction — Default SimpleGuid, invalid() and from_value(0) are the same invalid zero identity and distinct from all nonzero IDs.
    TEST_CASE("batch6847 explicit zero compares equal to invalid factory") {
        const auto zero = Salix::SimpleGuid::from_value(0ULL);
        const auto invalid = Salix::SimpleGuid::invalid();
        CHECK(zero == invalid);
        CHECK_FALSE(zero.is_valid());
    }

    // QA-006 teaching: Unsigned ordering and equality — operator< compares uint64_t IDs, including values crossing 2^63; signed reinterpretation must not reverse ordering.
    TEST_CASE("batch6847 ordering follows underlying unsigned identifier") {
        const auto lower = Salix::SimpleGuid::from_value(68ULL);
        const auto higher = Salix::SimpleGuid::from_value(47ULL + 100ULL);
        CHECK(lower < higher);
        CHECK_FALSE(higher < lower);
    }

    // QA-006 teaching: Unsigned ordering and equality — Equality, inequality and ordering are determined only by wrapped numeric value, not creation order or object address.
    TEST_CASE("batch6847 unequal identifiers produce distinct values and comparison state") {
        const auto first = Salix::SimpleGuid::from_value(6847ULL);
        const auto second = Salix::SimpleGuid::from_value(6848ULL);
        CHECK(first != second);
        CHECK_FALSE(first == second);
    }

    // QA-006 teaching: Value-consistent std::hash — All representations of invalid zero hash to std::hash<uint64_t>(0); construction form cannot influence hash identity.
    TEST_CASE("batch6847 hash value matches underlying uint64 hash for invalid sentinel") {
        const auto invalid = Salix::SimpleGuid::invalid();
        CHECK(std::hash<Salix::SimpleGuid>{}(invalid) == std::hash<std::uint64_t>{}(0ULL));
    }

    // QA-006 teaching: Cereal uint64 identity — The archived ID is an unsigned 64-bit value; Cereal must preserve high bits exactly instead of narrowing through int or signed 32-bit.
    TEST_CASE("batch6847 JSON roundtrip preserves maximum unsigned identifier") {
        const auto source = Salix::SimpleGuid::from_value((std::numeric_limits<std::uint64_t>::max)());
        std::stringstream stream;
        { cereal::JSONOutputArchive out(stream); out(source); }
        Salix::SimpleGuid restored;
        { cereal::JSONInputArchive in(stream); in(restored); }
        CHECK(restored == source);
        CHECK(restored.is_valid());
    }
}
